#pragma once

#include <Arduino.h>
#include "Config.h"
#include "Transitions.h"

class DisplayMatrix;
class MatrixStore;

// Drives the matrix in AUTO mode:
//   - Every random [minInterval, maxInterval]ms, roll an event.
//   - flipProbability:    flip 1-3 random cells.
//   - (1 - flipProbability): pick a random saved matrix and run a random transition.
// In MANUAL mode the animator stays idle; cells are mutated only by the web UI.
class Animator {
public:
    enum class Mode : uint8_t { Manual, Auto };

    struct Status {
        Mode    mode;
        bool    transitioning;
        const char* transitionName;
        int32_t nextEventInMs;
    };

    Animator(DisplayMatrix& matrix, MatrixStore& store);

    void begin();
    void tick();

    Mode mode() const { return mode_; }
    void setMode(Mode m);

    Status status() const;

private:
    DisplayMatrix& matrix_;
    MatrixStore&   store_;
    Mode           mode_ = Mode::Auto;

    // Idle scheduling
    uint32_t nextEventAt_ = 0;

    // Transition state
    bool                 transitionActive_   = false;
    uint32_t             transitionStart_    = 0;
    uint32_t             transitionDuration_ = 0;
    Transitions::Plan    plan_;
    CellState            transitionTarget_[Config::cellCount];
    uint8_t              transitionNext_     = 0;
    Transitions::Type    transitionType_     = Transitions::Type::SweepLR;

    void scheduleNextEvent();
    void triggerFlip();
    void triggerTransition();
    void advanceTransition();
};
