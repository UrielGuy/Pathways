#pragma once

#include <Arduino.h>

// SCS0009 protocol driver.
// Talks to a Feetech URT-2 bridge over plain full-duplex UART at 1 Mbps;
// the URT-2 handles half-duplex direction switching on the servo bus.
// SCS protocol byte order for 2-byte values is BIG-endian (high byte first).
class ServoBus {
public:
    struct CellWrite {
        uint8_t  id;
        uint16_t position;
    };

    void begin();

    // Bulk-write goal positions. positions[i] targets servo ID (i + firstServoId).
    void syncWritePositions(const uint16_t* positions, uint8_t count);

    // Bulk-write a subset of (id, position) pairs. Used for incremental
    // updates during transitions / random flips. Splits into chunks if
    // count exceeds the single-packet limit (~83 servos at 2 bytes each).
    void syncWriteCells(const CellWrite* writes, uint8_t count);

    // Single-servo write. Drains the status response.
    void writePosition(uint8_t id, uint16_t position);

    // Broadcast a goal-speed to every servo (0 = max).
    void setSpeedAll(uint16_t speed);

    // Returns true if servo responds to PING within timeoutMs.
    bool ping(uint8_t id, uint32_t timeoutMs = 20);

    // Read present position. Returns false on timeout / malformed reply.
    bool readPosition(uint8_t id, uint16_t& outPos, uint32_t timeoutMs = 20);

private:
    HardwareSerial* serial = nullptr;

    uint8_t checksum(const uint8_t* buf, size_t len) const;
    void    sendPacket(const uint8_t* buf, size_t len);
    bool    readPacket(uint8_t* buf, size_t maxLen, size_t& outLen, uint32_t timeoutMs);
    void    drainRx();
};
