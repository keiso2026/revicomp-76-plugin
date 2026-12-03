#pragma once
#include <JuceHeader.h>
#include <cmath>
// Core DSP helpers for ReviComp 76, shared by processor and tests.
// Fixed threshold; Input drives into it. Saturation is a tanh
// FET/transformer-style curve. The aliasing test compares rendering
// this curve at base rate vs 2x oversampled (the processor always
// uses the 2x path for the saturation stage only).
namespace rc76
{
inline float inputGainDb (float inputPercent) { return -6.0f + inputPercent * 0.36f; } // 0%=-6, 40%=8.4, 100%=30
inline float ratioValue (int index) { static const float r[4]={4.0f,8.0f,12.0f,20.0f}; return r[juce::jlimit(0,3,index)]; }
inline float saturateSample (float x)
{
    // Slightly strong: drive 2.2, normalised so 0.5 in is near unity-ish.
    return std::tanh (2.2f * x) / std::tanh (2.2f * 0.5f) * 0.5f;
}
inline float computeGainReductionDb (float detectorDb, int ratioIndex, bool allMode)
{
    constexpr float thresholdDb = -18.0f;
    const float over = detectorDb - thresholdDb;
    if (over <= 0.0f) return 0.0f;
    if (allMode)
    {
        // Unstable all-buttons behaviour: effectively higher ratio plus
        // an extra aggressive term.
        return -(over * (1.0f - 1.0f/40.0f) + over * 0.35f);
    }
    const float r = ratioValue (ratioIndex);
    return -over * (1.0f - 1.0f / r);
}
} // namespace rc76
