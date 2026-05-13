#pragma once

#include <Arduino.h>
#include "Config.h"

class ServoBus;

// 8 x 12 binary display. Each cell is LEFT or RIGHT, mapped to a servo on the bus.
// Cell index N corresponds to servo ID (N + Config::firstServoId).
class DisplayMatrix {
public:
    struct DiagResult {
        bool    responsive[Config::cellCount];
        uint8_t responsiveCount;
        bool    completed;
    };

    explicit DisplayMatrix(ServoBus& bus);

    // Sync initial state (all-LEFT) out to the bus.
    void begin();

    // ---- Cell access ----
    CellState get(uint8_t index) const;
    void      set(uint8_t index, CellState state);

    CellState getXY(uint8_t x, uint8_t y) const;
    void      setXY(uint8_t x, uint8_t y, CellState state);

    static uint8_t indexFrom(uint8_t x, uint8_t y) {
        return static_cast<uint8_t>(y * Config::gridCols + x);
    }
    static void xyFrom(uint8_t index, uint8_t& x, uint8_t& y) {
        x = index % Config::gridCols;
        y = index / Config::gridCols;
    }

    // ---- Bulk ----
    void setAll(CellState state);
    void setFromArray(const CellState* states);  // length == Config::cellCount

    // Push any cells marked dirty out to the bus in a single sync_write.
    void flush();

    // ---- Reading ----
    const CellState* snapshot() const { return cells_; }

    // ---- Diagnostics ----
    // Pings every servo and records responsiveness.
    void runDiagnostics(DiagResult& out);

private:
    ServoBus& bus_;
    CellState cells_[Config::cellCount];
    bool      dirty_[Config::cellCount];

    uint16_t ticksFor(CellState s) const;
};
