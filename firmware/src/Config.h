#pragma once

#include <Arduino.h>
#include <mutex>

// Compile-time constants. Pins, hardware IDs, defaults.
// Runtime-mutable values live in Settings (below).
namespace Config {

    // ---- Display grid ----
    constexpr uint8_t gridCols = 8;
    constexpr uint8_t gridRows = 12;
    constexpr uint8_t cellCount = gridCols * gridRows;  // 96
    constexpr uint8_t firstServoId = 1;  // cell N → servo ID (N + firstServoId)

    // ---- UART (to Feetech URT-2 bridge) ----
    // URT-2 handles half-duplex direction internally, so the ESP32 sees a
    // plain full-duplex UART. 1 Mbps to match the SCS0009 default.
    constexpr uint32_t baudRate = 1000000;
    constexpr int8_t uartTxPin = 17;
    constexpr int8_t uartRxPin = 16;

    // ---- Servo positions (SCS0009 ticks, 0-1023 over ~300°) ----
    // Defaults map 30° → 102, 120° → 409. Override in Settings.
    constexpr uint16_t defaultLeftTicks = 102;
    constexpr uint16_t defaultRightTicks = 409;
    constexpr uint16_t defaultMoveSpeed = 0;  // 0 = max servo speed

    // ---- Animator defaults ----
    constexpr uint32_t defaultMinIntervalMs = 300;
    constexpr uint32_t defaultMaxIntervalMs = 1500;
    constexpr float    defaultFlipProbability = 0.80f;
    constexpr uint8_t  defaultMinFlips = 1;
    constexpr uint8_t  defaultMaxFlips = 3;
    constexpr uint32_t defaultTransitionDurationMs = 2000;

    // ---- WiFi AP ----
    constexpr const char* apSsid = "Pathways";
    constexpr const char* apPassword = "KittyMeow";

    // ---- Web ----
    constexpr uint16_t httpPort = 80;
    constexpr const char* wsPath = "/ws";

}  // namespace Config

// Runtime-mutable settings. Exposed and mutable via REST.
struct Settings {
    // Animator timing & probabilities
    uint32_t minIntervalMs       = Config::defaultMinIntervalMs;
    uint32_t maxIntervalMs       = Config::defaultMaxIntervalMs;
    float    flipProbability     = Config::defaultFlipProbability;
    uint8_t  minFlips            = Config::defaultMinFlips;
    uint8_t  maxFlips            = Config::defaultMaxFlips;
    uint32_t transitionDurationMs = Config::defaultTransitionDurationMs;

    // Servo angle calibration (global)
    uint16_t leftTicks  = Config::defaultLeftTicks;
    uint16_t rightTicks = Config::defaultRightTicks;
    uint16_t moveSpeed  = Config::defaultMoveSpeed;
};

extern Settings g_settings;

// Guards shared state between the AsyncTCP task and the main loop.
// Lock idiom: `auto lock = std::unique_lock(g_stateMutex);`
extern std::recursive_mutex g_stateMutex;

// Cell orientation. Each cell is binary: LEFT or RIGHT.
enum class CellState : uint8_t {
    Left  = 0,
    Right = 1,
};
