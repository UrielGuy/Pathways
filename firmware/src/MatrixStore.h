#pragma once

#include <Arduino.h>
#include "Config.h"

// Named saved matrices, persisted to LittleFS as JSON.
// Cells encoded as a 96-char string of '0' (LEFT) and '1' (RIGHT).
class MatrixStore {
public:
    static constexpr uint8_t     kMaxSaved = 32;
    static constexpr const char* kPath     = "/matrices.json";

    struct Entry {
        String    name;
        CellState cells[Config::cellCount];
    };

    void begin();

    uint8_t      count() const { return count_; }
    const Entry& at(uint8_t i) const { return entries_[i]; }

    // Insert or replace by name. Returns false if storage is full.
    bool save(const String& name, const CellState* cells);

    // Remove by name. Returns false if not found.
    bool remove(const String& name);

    const Entry* find(const String& name) const;

    // Pick a random saved matrix, or nullptr if none exist.
    const Entry* random() const;

    // Serialize cells to a 96-char "0"/"1" string.
    static String encode(const CellState* cells);
    // Parse a "0"/"1" string into cells. Returns false on bad input.
    static bool decode(const String& s, CellState* outCells);

private:
    Entry   entries_[kMaxSaved];
    uint8_t count_ = 0;

    void ensureDefaults();
    bool loadFromDisk();
    bool persistToDisk();
};
