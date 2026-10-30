#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>
#include "apps/PitchDetector.h"

namespace {

const uint32_t SAMPLE_RATE = 16000;
const size_t SAMPLE_COUNT = 2048;

void makeTone(int16_t* samples, float frequency, float amplitude) {
    const float pi = 3.14159265358979323846f;
    for (size_t i = 0; i < SAMPLE_COUNT; ++i) {
        const float phase = 2.0f * pi * frequency * i / SAMPLE_RATE;
        samples[i] = static_cast<int16_t>(amplitude * sinf(phase));
    }
}

void makeHarmonicTone(int16_t* samples, float frequency, float amplitude) {
    const float pi = 3.14159265358979323846f;
    for (size_t i = 0; i < SAMPLE_COUNT; ++i) {
        const float phase = 2.0f * pi * frequency * i / SAMPLE_RATE;
        const float signal = 0.65f * sinf(phase) +
                             0.25f * sinf(2.0f * phase + 0.4f) +
                             0.10f * sinf(3.0f * phase + 0.7f);
        samples[i] = static_cast<int16_t>(amplitude * signal);
    }
}

}  // namespace

int main() {
    const float testNotes[] = {
        30.87f, 41.20f, 82.41f, 110.00f,
        146.83f, 196.00f, 246.94f, 329.63f, 440.00f, 987.77f
    };
    int16_t samples[SAMPLE_COUNT];

    for (float expected : testNotes) {
        makeTone(samples, expected, 12000.0f);
        const float detected = PitchDetector::detectFrequency(
            samples, SAMPLE_COUNT, SAMPLE_RATE);
        assert(detected > 0.0f);
        assert(fabsf(detected - expected) / expected < 0.02f);
    }

    makeHarmonicTone(samples, 82.41f, 12000.0f);
    const float harmonicTone = PitchDetector::detectFrequency(
        samples, SAMPLE_COUNT, SAMPLE_RATE);
    assert(harmonicTone > 0.0f);
    assert(fabsf(harmonicTone - 82.41f) / 82.41f < 0.02f);

    for (size_t i = 0; i < SAMPLE_COUNT; ++i) samples[i] = 0;
    assert(PitchDetector::detectFrequency(samples, SAMPLE_COUNT, SAMPLE_RATE) == 0.0f);

    int cents = 0;
    int octave = 0;
    assert(std::strcmp(
        PitchDetector::noteName(440.0f, cents, octave), "A") == 0);
    assert(octave == 4);
    assert(abs(cents) <= 1);
}
