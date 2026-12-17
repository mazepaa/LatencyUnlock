#pragma once
#include "config.hpp"
#include <cmath>

struct LUStats { double sum = 0; int n = 0; };
inline LUStats& Stats() { static LUStats s; return s; }

inline void LU_AddCut(float devSeconds) {
    if (std::abs(devSeconds) < 0.08f) { Stats().sum += devSeconds; Stats().n++; }
}
inline float LU_LatenessMs() {
    auto& s = Stats();
    return s.n ? (float)(s.sum / s.n * 1000.0) * Cfg().adaptiveSign : 0.0f;
}
inline float LU_SuggestedStepMs() {
    return std::clamp(LU_LatenessMs() * 0.5f, -10.0f, 10.0f);
}
inline void LU_ResetStats() { Stats() = LUStats{}; }
