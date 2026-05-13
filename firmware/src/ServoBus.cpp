#include "ServoBus.h"

#include <SCServo.h>

#include "Config.h"

namespace {
    // Feetech SCS family driver. SCS0009 lives here (versus SMS_STS for the SMS series).
    SCSCL sc;
}

void ServoBus::begin() {
    // Plain full-duplex UART to the URT-2 bridge; URT-2 handles bus direction.
    Serial1.begin(Config::baudRate, SERIAL_8N1, Config::uartRxPin, Config::uartTxPin);
    sc.pSerial = &Serial1;
    serial = &Serial1;  // kept for compatibility; no longer used directly
}

void ServoBus::syncWritePositions(const uint16_t* positions, uint8_t count) {
    uint8_t  ids[Config::cellCount];
    uint16_t pos[Config::cellCount];
    uint16_t times[Config::cellCount];
    uint16_t speeds[Config::cellCount];
    for (uint8_t i = 0; i < count; ++i) {
        ids[i]    = Config::firstServoId + i;
        pos[i]    = positions[i];
        times[i]  = 0;
        speeds[i] = g_settings.moveSpeed;
    }
    sc.SyncWritePos(ids, count, pos, times, speeds);
}

void ServoBus::syncWriteCells(const CellWrite* writes, uint8_t count) {
    if (count == 0) return;
    uint8_t  ids[Config::cellCount];
    uint16_t pos[Config::cellCount];
    uint16_t times[Config::cellCount];
    uint16_t speeds[Config::cellCount];
    for (uint8_t i = 0; i < count; ++i) {
        ids[i]    = writes[i].id;
        pos[i]    = writes[i].position;
        times[i]  = 0;
        speeds[i] = g_settings.moveSpeed;
    }
    sc.SyncWritePos(ids, count, pos, times, speeds);
}

void ServoBus::writePosition(uint8_t id, uint16_t position) {
    sc.WritePos(id, (int16_t)position, 0, g_settings.moveSpeed);
}

void ServoBus::setSpeedAll(uint16_t /*speed*/) {
    // No-op: every SyncWritePos call passes moveSpeed alongside the position,
    // so per-write goal speed is always applied. Kept for API stability.
}

bool ServoBus::ping(uint8_t id, uint32_t /*timeoutMs*/) {
    return sc.Ping(id) != -1;
}

bool ServoBus::readPosition(uint8_t id, uint16_t& outPos, uint32_t /*timeoutMs*/) {
    int p = sc.ReadPos(id);
    if (p < 0) return false;
    outPos = (uint16_t)p;
    return true;
}
