#include "MatrixStore.h"

#include <ArduinoJson.h>
#include <LittleFS.h>

void MatrixStore::begin() {
    if (!loadFromDisk()) {
        Serial.println("[store] no saved matrices, seeding defaults");
    }
    ensureDefaults();
}

void MatrixStore::ensureDefaults() {
    if (!find("All Left")) {
        CellState all[Config::cellCount];
        for (auto& c : all) c = CellState::Left;
        save("All Left", all);
    }
    if (!find("All Right")) {
        CellState all[Config::cellCount];
        for (auto& c : all) c = CellState::Right;
        save("All Right", all);
    }
}

bool MatrixStore::save(const String& name, const CellState* cells) {
    // Replace if name exists.
    for (uint8_t i = 0; i < count_; ++i) {
        if (entries_[i].name == name) {
            memcpy(entries_[i].cells, cells, sizeof(entries_[i].cells));
            persistToDisk();
            return true;
        }
    }
    if (count_ >= kMaxSaved) return false;
    entries_[count_].name = name;
    memcpy(entries_[count_].cells, cells, sizeof(entries_[count_].cells));
    count_++;
    persistToDisk();
    return true;
}

bool MatrixStore::remove(const String& name) {
    for (uint8_t i = 0; i < count_; ++i) {
        if (entries_[i].name == name) {
            for (uint8_t j = i; j + 1 < count_; ++j) {
                entries_[j].name = entries_[j + 1].name;
                memcpy(entries_[j].cells, entries_[j + 1].cells, sizeof(entries_[j].cells));
            }
            count_--;
            persistToDisk();
            return true;
        }
    }
    return false;
}

const MatrixStore::Entry* MatrixStore::find(const String& name) const {
    for (uint8_t i = 0; i < count_; ++i) {
        if (entries_[i].name == name) return &entries_[i];
    }
    return nullptr;
}

const MatrixStore::Entry* MatrixStore::random() const {
    if (count_ == 0) return nullptr;
    return &entries_[esp_random() % count_];
}

String MatrixStore::encode(const CellState* cells) {
    String s;
    s.reserve(Config::cellCount);
    for (uint8_t i = 0; i < Config::cellCount; ++i) {
        s += (cells[i] == CellState::Right) ? '1' : '0';
    }
    return s;
}

bool MatrixStore::decode(const String& s, CellState* outCells) {
    if (s.length() != Config::cellCount) return false;
    for (uint8_t i = 0; i < Config::cellCount; ++i) {
        char c = s[i];
        if (c == '0') outCells[i] = CellState::Left;
        else if (c == '1') outCells[i] = CellState::Right;
        else return false;
    }
    return true;
}

bool MatrixStore::loadFromDisk() {
    if (!LittleFS.exists(kPath)) return false;
    File f = LittleFS.open(kPath, "r");
    if (!f) return false;

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, f);
    f.close();
    if (err) {
        Serial.printf("[store] JSON parse error: %s\n", err.c_str());
        return false;
    }

    count_ = 0;
    JsonArray arr = doc["matrices"].as<JsonArray>();
    for (JsonObject obj : arr) {
        if (count_ >= kMaxSaved) break;
        const char* name = obj["name"] | "";
        const char* cellsStr = obj["cells"] | "";
        CellState cells[Config::cellCount];
        if (!decode(cellsStr, cells)) continue;
        entries_[count_].name = name;
        memcpy(entries_[count_].cells, cells, sizeof(cells));
        count_++;
    }
    return true;
}

bool MatrixStore::persistToDisk() {
    JsonDocument doc;
    JsonArray arr = doc["matrices"].to<JsonArray>();
    for (uint8_t i = 0; i < count_; ++i) {
        JsonObject obj = arr.add<JsonObject>();
        obj["name"] = entries_[i].name;
        obj["cells"] = encode(entries_[i].cells);
    }
    File f = LittleFS.open(kPath, "w");
    if (!f) return false;
    serializeJson(doc, f);
    f.close();
    return true;
}
