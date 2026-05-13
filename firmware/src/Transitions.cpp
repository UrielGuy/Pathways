#include "Transitions.h"

#include "DisplayMatrix.h"

namespace Transitions {

namespace {

constexpr uint8_t W = Config::gridCols;
constexpr uint8_t H = Config::gridRows;
constexpr uint8_t N = Config::cellCount;

inline uint8_t idx(uint8_t x, uint8_t y) { return DisplayMatrix::indexFrom(x, y); }

// Build a plan from a function group(x, y) -> uint8_t.
// Cells are bucketed by group value, then emitted in ascending group order.
// Each cell's timing = group / (groupMax - groupMin), normalized to [0, 1].
template <typename GroupFn>
void planByGroup(GroupFn g, Plan& out) {
    uint8_t groupOf[N];
    uint8_t gmin = 255, gmax = 0;
    for (uint8_t y = 0; y < H; ++y) {
        for (uint8_t x = 0; x < W; ++x) {
            uint8_t v = g(x, y);
            groupOf[idx(x, y)] = v;
            if (v < gmin) gmin = v;
            if (v > gmax) gmax = v;
        }
    }
    uint8_t span = gmax - gmin;
    uint8_t writeIdx = 0;
    for (uint8_t gv = gmin; gv <= gmax; ++gv) {
        for (uint8_t i = 0; i < N; ++i) {
            if (groupOf[i] == gv) {
                out.cellOrder[writeIdx] = i;
                out.timings[writeIdx] = (span == 0) ? 0.0f : (float)(gv - gmin) / span;
                writeIdx++;
            }
        }
    }
}

// Snake path: emit cells one at a time, timing = position / (N-1).
// `step` returns the i-th cell in the path (0..N-1).
template <typename StepFn>
void planByStep(StepFn step, Plan& out) {
    for (uint8_t i = 0; i < N; ++i) {
        out.cellOrder[i] = step(i);
        out.timings[i] = (N == 1) ? 0.0f : (float)i / (N - 1);
    }
}

}  // namespace

void plan(Type type, Plan& out) {
    switch (type) {
        case Type::SweepLR:
            planByGroup([](uint8_t x, uint8_t) { return x; }, out);
            return;
        case Type::SweepRL:
            planByGroup([](uint8_t x, uint8_t) { return uint8_t(W - 1 - x); }, out);
            return;
        case Type::SweepTB:
            planByGroup([](uint8_t, uint8_t y) { return y; }, out);
            return;
        case Type::SweepBT:
            planByGroup([](uint8_t, uint8_t y) { return uint8_t(H - 1 - y); }, out);
            return;
        case Type::DiagTL_BR:
            planByGroup([](uint8_t x, uint8_t y) { return uint8_t(x + y); }, out);
            return;
        case Type::DiagTR_BL:
            planByGroup([](uint8_t x, uint8_t y) { return uint8_t((W - 1 - x) + y); }, out);
            return;
        case Type::DiagBL_TR:
            planByGroup([](uint8_t x, uint8_t y) { return uint8_t(x + (H - 1 - y)); }, out);
            return;
        case Type::DiagBR_TL:
            planByGroup([](uint8_t x, uint8_t y) {
                return uint8_t((W - 1 - x) + (H - 1 - y));
            }, out);
            return;
        case Type::CenterOut:
            planByGroup([](uint8_t x, uint8_t y) {
                int dx = abs(2 * (int)x - (int)(W - 1));
                int dy = abs(2 * (int)y - (int)(H - 1));
                return uint8_t(dx > dy ? dx : dy);
            }, out);
            return;
        case Type::OutToCenter:
            planByGroup([](uint8_t x, uint8_t y) {
                int dx = abs(2 * (int)x - (int)(W - 1));
                int dy = abs(2 * (int)y - (int)(H - 1));
                int d  = (dx > dy ? dx : dy);
                // Invert: outermost group becomes 0, center becomes max.
                int maxd = (2 * (W - 1)) > (2 * (H - 1)) ? (2 * (W - 1)) : (2 * (H - 1));
                return uint8_t(maxd - d);
            }, out);
            return;
        case Type::SnakeRowLR:
            planByStep([](uint8_t i) {
                uint8_t y = i / W;
                uint8_t k = i % W;
                uint8_t x = (y % 2 == 0) ? k : uint8_t(W - 1 - k);
                return idx(x, y);
            }, out);
            return;
        case Type::SnakeRowRL:
            planByStep([](uint8_t i) {
                uint8_t y = i / W;
                uint8_t k = i % W;
                uint8_t x = (y % 2 == 0) ? uint8_t(W - 1 - k) : k;
                return idx(x, y);
            }, out);
            return;
        case Type::SnakeColTB:
            planByStep([](uint8_t i) {
                uint8_t x = i / H;
                uint8_t k = i % H;
                uint8_t y = (x % 2 == 0) ? k : uint8_t(H - 1 - k);
                return idx(x, y);
            }, out);
            return;
        case Type::SnakeColBT:
            planByStep([](uint8_t i) {
                uint8_t x = i / H;
                uint8_t k = i % H;
                uint8_t y = (x % 2 == 0) ? uint8_t(H - 1 - k) : k;
                return idx(x, y);
            }, out);
            return;
        case Type::COUNT:
        default:
            // Fallback: instant.
            for (uint8_t i = 0; i < N; ++i) {
                out.cellOrder[i] = i;
                out.timings[i] = 0.0f;
            }
            return;
    }
}

Type randomType() {
    uint32_t n = (uint32_t)Type::COUNT;
    return (Type)(esp_random() % n);
}

const char* name(Type t) {
    switch (t) {
        case Type::SweepLR:      return "Sweep L→R";
        case Type::SweepRL:      return "Sweep R→L";
        case Type::SweepTB:      return "Sweep T→B";
        case Type::SweepBT:      return "Sweep B→T";
        case Type::DiagTL_BR:    return "Diag ↘";
        case Type::DiagTR_BL:    return "Diag ↙";
        case Type::DiagBL_TR:    return "Diag ↗";
        case Type::DiagBR_TL:    return "Diag ↖";
        case Type::CenterOut:    return "Center→Out";
        case Type::OutToCenter:  return "Out→Center";
        case Type::SnakeRowLR:   return "Snake (row)";
        case Type::SnakeRowRL:   return "Snake (row rev)";
        case Type::SnakeColTB:   return "Snake (col)";
        case Type::SnakeColBT:   return "Snake (col rev)";
        default:                 return "?";
    }
}

}  // namespace Transitions
