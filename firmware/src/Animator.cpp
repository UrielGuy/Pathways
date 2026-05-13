#include "Animator.h"

#include "DisplayMatrix.h"
#include "MatrixStore.h"

namespace {
    inline float randomUnit() {
        return (float)esp_random() / (float)UINT32_MAX;
    }
}

Animator::Animator(DisplayMatrix& matrix, MatrixStore& store)
    : matrix_(matrix), store_(store) {}

void Animator::begin() {
    scheduleNextEvent();
}

void Animator::setMode(Mode m) {
    if (mode_ == m) return;
    mode_ = m;
    if (m == Mode::Manual) {
        transitionActive_ = false;
    } else {
        if (!transitionActive_) scheduleNextEvent();
    }
}

Animator::Status Animator::status() const {
    Status s;
    s.mode          = mode_;
    s.transitioning = transitionActive_;
    s.transitionName = transitionActive_ ? Transitions::name(transitionType_) : "";
    s.nextEventInMs = transitionActive_
                          ? 0
                          : (int32_t)(nextEventAt_ - millis());
    return s;
}

void Animator::tick() {
    if (mode_ != Mode::Auto) return;

    auto lock = std::unique_lock<std::recursive_mutex>(g_stateMutex);

    if (transitionActive_) {
        advanceTransition();
        return;
    }

    if ((int32_t)(millis() - nextEventAt_) < 0) return;

    if (randomUnit() < g_settings.flipProbability) {
        triggerFlip();
        scheduleNextEvent();
    } else {
        triggerTransition();
        if (!transitionActive_) {
            // No saved matrix available; fall back to scheduling next event.
            scheduleNextEvent();
        }
    }
}

void Animator::scheduleNextEvent() {
    uint32_t lo = g_settings.minIntervalMs;
    uint32_t hi = g_settings.maxIntervalMs;
    if (hi < lo) hi = lo;
    uint32_t span = hi - lo;
    uint32_t delta = span == 0 ? 0 : esp_random() % (span + 1);
    nextEventAt_ = millis() + lo + delta;
}

void Animator::triggerFlip() {
    uint8_t lo = g_settings.minFlips;
    uint8_t hi = g_settings.maxFlips;
    if (hi < lo) hi = lo;
    if (hi == 0) return;
    uint8_t howMany = lo + (uint8_t)(esp_random() % (hi - lo + 1));
    if (howMany > Config::cellCount) howMany = Config::cellCount;

    uint8_t picked[Config::cellCount];
    uint8_t pickedN = 0;
    // Rejection sampling — howMany is small (<=3 by default).
    while (pickedN < howMany) {
        uint8_t c = (uint8_t)(esp_random() % Config::cellCount);
        bool dup = false;
        for (uint8_t i = 0; i < pickedN; ++i) {
            if (picked[i] == c) { dup = true; break; }
        }
        if (!dup) picked[pickedN++] = c;
    }
    for (uint8_t i = 0; i < pickedN; ++i) {
        CellState cur = matrix_.get(picked[i]);
        matrix_.set(picked[i], cur == CellState::Left ? CellState::Right : CellState::Left);
    }
    matrix_.flush();
}

void Animator::triggerTransition() {
    const MatrixStore::Entry* entry = store_.random();
    if (!entry) return;

    transitionType_ = Transitions::randomType();
    Transitions::plan(transitionType_, plan_);
    memcpy(transitionTarget_, entry->cells, sizeof(transitionTarget_));

    transitionStart_    = millis();
    transitionDuration_ = g_settings.transitionDurationMs;
    transitionNext_     = 0;
    transitionActive_   = true;

    Serial.printf("[anim] %s → '%s'\n",
                  Transitions::name(transitionType_), entry->name.c_str());
}

void Animator::advanceTransition() {
    uint32_t now = millis();
    uint32_t elapsed = now - transitionStart_;
    float progress = (transitionDuration_ == 0)
                         ? 1.0f
                         : (float)elapsed / (float)transitionDuration_;
    if (progress > 1.0f) progress = 1.0f;

    bool anyChanged = false;
    while (transitionNext_ < Config::cellCount &&
           plan_.timings[transitionNext_] <= progress) {
        uint8_t cellIdx = plan_.cellOrder[transitionNext_];
        matrix_.set(cellIdx, transitionTarget_[cellIdx]);
        transitionNext_++;
        anyChanged = true;
    }
    if (anyChanged) matrix_.flush();

    if (progress >= 1.0f && transitionNext_ >= Config::cellCount) {
        transitionActive_ = false;
        scheduleNextEvent();
    }
}
