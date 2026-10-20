#ifndef MADBIT_AMBIENT_NOISE_ROUTINE_H
#define MADBIT_AMBIENT_NOISE_ROUTINE_H

#include <M5Cardputer.h>
#include "Routine.h"
#include "SoundLevelClassifier.h"

class AmbientNoiseRoutine : public Routine {
public:
    AmbientNoiseRoutine()
        : micEnabled_(false), lastSampleAt_(0),
          classifier_(1800, 1000, 2) {}

    void begin() override {
        micEnabled_ = M5Cardputer.Mic.isEnabled() && M5Cardputer.Mic.begin();
    }

    RoutineEvent update(uint32_t now) override {
        if (!micEnabled_ || now - lastSampleAt_ < SAMPLE_INTERVAL_MS) {
            return ROUTINE_EVENT_NONE;
        }
        lastSampleAt_ = now;

        if (!M5Cardputer.Mic.record(samples_, SAMPLE_COUNT, SAMPLE_RATE)) {
            return ROUTINE_EVENT_NONE;
        }

        const NoiseChange change = classifier_.update(samples_, SAMPLE_COUNT);
        if (change == NOISE_CHANGE_NOISE) {
            return ROUTINE_EVENT_AMBIENT_NOISE;
        }
        if (change == NOISE_CHANGE_SILENCE) {
            return ROUTINE_EVENT_AMBIENT_SILENCE;
        }
        return ROUTINE_EVENT_NONE;
    }

private:
    static const size_t SAMPLE_COUNT = 256;
    static const uint32_t SAMPLE_RATE = 16000;
    static const uint32_t SAMPLE_INTERVAL_MS = 300;

    int16_t samples_[SAMPLE_COUNT];
    bool micEnabled_;
    uint32_t lastSampleAt_;
    SoundLevelClassifier classifier_;
};

#endif
