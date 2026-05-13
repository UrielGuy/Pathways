#include "DisplayMatrix.h"
#include "ServoBus.h"

DisplayMatrix::DisplayMatrix(ServoBus& bus) : bus_(bus) {
    for (uint8_t i = 0; i < Config::cellCount; ++i) {
        cells_[i] = CellState::Left;
        dirty_[i] = false;
    }
}

void DisplayMatrix::begin() {
    // Force-push every cell to the bus on startup so physical state matches the model.
    bus_.setSpeedAll(g_settings.moveSpeed);
    for (uint8_t i = 0; i < Config::cellCount; ++i) dirty_[i] = true;
    flush();
}

uint16_t DisplayMatrix::ticksFor(CellState s) const {
    return s == CellState::Left ? g_settings.leftTicks : g_settings.rightTicks;
}

CellState DisplayMatrix::get(uint8_t index) const {
    if (index >= Config::cellCount) return CellState::Left;
    return cells_[index];
}

void DisplayMatrix::set(uint8_t index, CellState state) {
    if (index >= Config::cellCount) return;
    if (cells_[index] == state && !dirty_[index]) return;
    cells_[index] = state;
    dirty_[index] = true;
}

CellState DisplayMatrix::getXY(uint8_t x, uint8_t y) const {
    return get(indexFrom(x, y));
}

void DisplayMatrix::setXY(uint8_t x, uint8_t y, CellState state) {
    set(indexFrom(x, y), state);
}

void DisplayMatrix::setAll(CellState state) {
    for (uint8_t i = 0; i < Config::cellCount; ++i) {
        if (cells_[i] != state) {
            cells_[i] = state;
            dirty_[i] = true;
        }
    }
}

void DisplayMatrix::setFromArray(const CellState* states) {
    for (uint8_t i = 0; i < Config::cellCount; ++i) {
        if (cells_[i] != states[i]) {
            cells_[i] = states[i];
            dirty_[i] = true;
        }
    }
}

void DisplayMatrix::flush() {
    ServoBus::CellWrite writes[Config::cellCount];
    uint8_t n = 0;
    for (uint8_t i = 0; i < Config::cellCount; ++i) {
        if (dirty_[i]) {
            writes[n].id = Config::firstServoId + i;
            writes[n].position = ticksFor(cells_[i]);
            n++;
            dirty_[i] = false;
        }
    }
    if (n > 0) bus_.syncWriteCells(writes, n);
}

void DisplayMatrix::runDiagnostics(DiagResult& out) {
    out.responsiveCount = 0;
    Serial.printf("[diag] pinging %u servos (IDs %u–%u)...\n",
                  Config::cellCount, Config::firstServoId,
                  Config::firstServoId + Config::cellCount - 1);

    for (uint8_t i = 0; i < Config::cellCount; ++i) {
        uint8_t id = Config::firstServoId + i;
        bool ok = bus_.ping(id, 15);
        out.responsive[i] = ok;
        if (ok) {
            out.responsiveCount++;
            uint16_t pos = 0;
            bool gotPos = bus_.readPosition(id, pos, 15);
            if (gotPos) {
                Serial.printf("[diag] ID %2u (cell %2u, x=%u y=%u): OK  pos=%u\n",
                              id, i, i % Config::gridCols, i / Config::gridCols, pos);
            } else {
                Serial.printf("[diag] ID %2u (cell %2u, x=%u y=%u): OK  pos=?\n",
                              id, i, i % Config::gridCols, i / Config::gridCols);
            }
        } else {
            Serial.printf("[diag] ID %2u (cell %2u, x=%u y=%u): MISSING\n",
                          id, i, i % Config::gridCols, i / Config::gridCols);
        }
    }

    Serial.printf("[diag] done — %u/%u responsive", out.responsiveCount, Config::cellCount);
    if (out.responsiveCount < Config::cellCount) {
        Serial.printf(", %u missing:", Config::cellCount - out.responsiveCount);
        for (uint8_t i = 0; i < Config::cellCount; ++i) {
            if (!out.responsive[i]) Serial.printf(" %u", Config::firstServoId + i);
        }
    }
    Serial.println();
    out.completed = true;
}
