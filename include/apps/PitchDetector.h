#ifndef MADBIT_PITCH_DETECTOR_H
#define MADBIT_PITCH_DETECTOR_H

#include <math.h>
#include <stddef.h>
#include <stdint.h>

namespace PitchDetector {

static const uint32_t MIN_FREQUENCY_HZ = 30;
static const uint32_t MAX_FREQUENCY_HZ = 1000;
static const size_t MAX_LAG = 533;

inline float detectFrequency(const int16_t* samples, size_t count,
                             uint32_t sampleRate) {
    if (!samples || count < 32 || !sampleRate) return 0.0f;

    int64_t meanSum = 0;
    for (size_t i = 0; i < count; ++i) meanSum += samples[i];
    const int32_t mean = static_cast<int32_t>(meanSum / count);

    int32_t peak = 0;
    for (size_t i = 0; i < count; ++i) {
        const int32_t value = abs(static_cast<int32_t>(samples[i]) - mean);
        if (value > peak) peak = value;
    }
    if (peak < 180) return 0.0f;

    size_t minLag = sampleRate / MAX_FREQUENCY_HZ;
    if (minLag < 2) minLag = 2;
    size_t maxLag = sampleRate / MIN_FREQUENCY_HZ;
    if (maxLag > count / 2) maxLag = count / 2;
    if (maxLag > MAX_LAG) maxLag = MAX_LAG;
    if (minLag >= maxLag) return 0.0f;

    float normalizedDifference[MAX_LAG + 1] = {};
    float cumulativeDifference = 0.0f;
    for (size_t lag = 1; lag <= maxLag; ++lag) {
        const size_t comparisonSamples = count - lag;
        float difference = 0.0f;
        for (size_t i = 0; i < comparisonSamples; ++i) {
            const float delta = static_cast<float>(samples[i]) -
                                static_cast<float>(samples[i + lag]);
            difference += delta * delta;
        }
        cumulativeDifference += difference;
        normalizedDifference[lag] = cumulativeDifference > 0.0f
            ? difference * static_cast<float>(lag) / cumulativeDifference
            : 1.0f;
    }

    size_t bestLag = 0;
    for (size_t lag = minLag; lag < maxLag; ++lag) {
        if (normalizedDifference[lag] < 0.20f) {
            while (lag < maxLag &&
                   normalizedDifference[lag + 1] < normalizedDifference[lag]) {
                ++lag;
            }
            bestLag = lag;
            break;
        }
    }
    if (!bestLag) return 0.0f;

    float refinedLag = static_cast<float>(bestLag);
    if (bestLag > 1 && bestLag < maxLag) {
        const float previous = normalizedDifference[bestLag - 1];
        const float center = normalizedDifference[bestLag];
        const float next = normalizedDifference[bestLag + 1];
        const float denominator = previous - 2.0f * center + next;
        if (fabsf(denominator) > 0.000001f) {
            const float offset = 0.5f * (previous - next) / denominator;
            if (fabsf(offset) <= 1.0f) refinedLag += offset;
        }
    }
    return static_cast<float>(sampleRate) / refinedLag;
}

inline const char* noteName(float frequency, int& cents, int& octave) {
    if (frequency <= 0.0f) {
        cents = 0;
        octave = 0;
        return "";
    }
    static const char* const names[] = {
        "C", "C#", "D", "D#", "E", "F",
        "F#", "G", "G#", "A", "A#", "B"
    };
    const float midi = 69.0f + 12.0f * log2f(frequency / 440.0f);
    const int rounded = static_cast<int>(midi + 0.5f);
    cents = static_cast<int>((midi - rounded) * 100.0f);
    octave = rounded / 12 - 1;
    return names[(rounded % 12 + 12) % 12];
}

}  // namespace PitchDetector

#endif
