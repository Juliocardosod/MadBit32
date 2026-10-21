#ifndef MADBIT_AMBIENT_NOISE_ROUTINE_H
#define MADBIT_AMBIENT_NOISE_ROUTINE_H

#include <M5Cardputer.h>
#include <math.h>
#include "Routine.h"
#include "SoundLevelClassifier.h"

class AmbientNoiseRoutine : public Routine {
public:
    AmbientNoiseRoutine()
        : micEnabled_(false), samplePending_(false), lastSampleAt_(0), lastRms_(0),
          classifier_(700, 350, 2) {}

    void begin() override {
        micEnabled_ = M5Cardputer.Mic.isEnabled() && M5Cardputer.Mic.begin();
        samplePending_ = false;
        lastSampleAt_ = millis();
    }

    bool pauseForPlayback() {
        const bool wasEnabled = micEnabled_;
        if (micEnabled_) {
            M5Cardputer.Mic.end();
            micEnabled_ = false;
            samplePending_ = false;
        }
        return wasEnabled;
    }

    void resumeAfterPlayback(bool wasEnabled) {
        if (!wasEnabled || !M5Cardputer.Mic.isEnabled()) return;
        micEnabled_ = M5Cardputer.Mic.begin();
        samplePending_ = false;
        lastSampleAt_ = millis();
    }

    RoutineEvent update(uint32_t now) override {
        if (micEnabled_ && !M5Cardputer.Mic.isRunning()) {
            micEnabled_ = false;
            samplePending_ = false;
            lastSampleAt_ = now - MIC_RETRY_INTERVAL_MS;
        }
        if (!micEnabled_) {
            if (now - lastSampleAt_ < MIC_RETRY_INTERVAL_MS) {
                return ROUTINE_EVENT_NONE;
            }
            lastSampleAt_ = now;
            micEnabled_ = M5Cardputer.Mic.isEnabled() &&
                          M5Cardputer.Mic.begin();
            return ROUTINE_EVENT_NONE;
        }
        if (samplePending_) {
            if (M5Cardputer.Mic.isRecording()) {
                if (now - lastSampleAt_ >= SAMPLE_TIMEOUT_MS) {
                    M5Cardputer.Mic.end();
                    micEnabled_ = false;
                    samplePending_ = false;
                    lastSampleAt_ = now;
                }
                return ROUTINE_EVENT_NONE;
            }
            samplePending_ = false;
            return processSamples();
        }
        if (now - lastSampleAt_ < SAMPLE_INTERVAL_MS) {
            return ROUTINE_EVENT_NONE;
        }
        lastSampleAt_ = now;
        samplePending_ = M5Cardputer.Mic.record(
            samples_, SAMPLE_COUNT, SAMPLE_RATE);
        return ROUTINE_EVENT_NONE;
    }

    uint16_t rms() const { return lastRms_; }
    bool ready() const { return micEnabled_ && M5Cardputer.Mic.isRunning(); }

private:
    RoutineEvent processSamples() {

        int64_t sum = 0;
        for (size_t i = 0; i < SAMPLE_COUNT; ++i) sum += samples_[i];
        const int64_t mean = sum / static_cast<int64_t>(SAMPLE_COUNT);
        uint64_t squares = 0;
        for (size_t i = 0; i < SAMPLE_COUNT; ++i) {
            const int64_t centered = static_cast<int64_t>(samples_[i]) - mean;
            squares += static_cast<uint64_t>(centered * centered);
        }
        lastRms_ = static_cast<uint16_t>(sqrtf(
            static_cast<float>(squares / SAMPLE_COUNT)));

        const NoiseChange change = classifier_.update(samples_, SAMPLE_COUNT);
        if (change == NOISE_CHANGE_NOISE) {
            return ROUTINE_EVENT_AMBIENT_NOISE;
        }
        if (change == NOISE_CHANGE_SILENCE) {
            return ROUTINE_EVENT_AMBIENT_SILENCE;
        }
        return ROUTINE_EVENT_NONE;
    }
    static const size_t SAMPLE_COUNT = 256;
    static const uint32_t SAMPLE_RATE = 16000;
    static const uint32_t SAMPLE_INTERVAL_MS = 300;
    static const uint32_t MIC_RETRY_INTERVAL_MS = 1000;
    static const uint32_t SAMPLE_TIMEOUT_MS = 1000;

    int16_t samples_[SAMPLE_COUNT];
    bool micEnabled_;
    bool samplePending_;
    uint32_t lastSampleAt_;
    uint16_t lastRms_;
    SoundLevelClassifier classifier_;
};

#endif
