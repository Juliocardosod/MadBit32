#ifndef MADBIT_AMBIENT_NOISE_ROUTINE_H
#define MADBIT_AMBIENT_NOISE_ROUTINE_H

#include <M5Cardputer.h>
#include <math.h>
#include "PdmMicCapture.h"
#include "Routine.h"
#include "SoundLevelClassifier.h"

class AmbientNoiseRoutine : public Routine {
public:
    AmbientNoiseRoutine()
                : micEnabled_(false), samplePending_(false), captureAllowed_(true),
                    consecutiveFailures_(0), failedSamples_(0), restartCount_(0),
                    lastSampleAt_(0), lastRms_(0),
                    classifier_() {}

    void begin() override {
        micEnabled_ = startMicrophone();
        if (!micEnabled_) recordFailure();
        samplePending_ = false;
        consecutiveFailures_ = 0;
        lastSampleAt_ = millis();
    }

    bool pauseForPlayback() {
        const bool wasEnabled = micEnabled_;
        if (micEnabled_) {
            pdmMicCapture().end();
            micEnabled_ = false;
            samplePending_ = false;
        }
        return wasEnabled;
    }

    void setCaptureAllowed(bool allowed) {
        if (captureAllowed_ == allowed) return;
        captureAllowed_ = allowed;
        if (!allowed) {
            if (micEnabled_) pdmMicCapture().end();
            micEnabled_ = false;
            samplePending_ = false;
            lastSampleAt_ = millis();
        } else {
            lastSampleAt_ = millis() - MIC_RETRY_INTERVAL_MS;
        }
    }

    void resumeAfterPlayback(bool wasEnabled) {
        if (!wasEnabled || !captureAllowed_) return;
        micEnabled_ = startMicrophone();
        samplePending_ = false;
        if (micEnabled_) {
            consecutiveFailures_ = 0;
            if (restartCount_ < UINT16_MAX) ++restartCount_;
        } else {
            recordFailure();
        }
        lastSampleAt_ = millis();
    }

    RoutineEvent update(uint32_t now) override {
        if (!captureAllowed_) return ROUTINE_EVENT_NONE;
        if (micEnabled_ && !pdmMicCapture().running()) {
            micEnabled_ = false;
            samplePending_ = false;
            lastSampleAt_ = now - MIC_RETRY_INTERVAL_MS;
        }
        if (!micEnabled_) {
            if (now - lastSampleAt_ < MIC_RETRY_INTERVAL_MS) {
                return ROUTINE_EVENT_NONE;
            }
            lastSampleAt_ = now;
            micEnabled_ = startMicrophone();
            if (micEnabled_) {
                if (restartCount_ < UINT16_MAX) ++restartCount_;
                consecutiveFailures_ = 0;
            } else {
                recordFailure();
            }
            return ROUTINE_EVENT_NONE;
        }
        if (samplePending_) {
            if (pdmMicCapture().busy()) {
                if (now - lastSampleAt_ >= SAMPLE_TIMEOUT_MS) {
                    Serial.printf("[MIC AMB] capture timeout pending=%u\n",
                                  static_cast<unsigned int>(
                                      pdmMicCapture().busy()));
                    pdmMicCapture().end();
                    micEnabled_ = false;
                    samplePending_ = false;
                    recordFailure();
                    lastSampleAt_ = now;
                }
                return ROUTINE_EVENT_NONE;
            }
            samplePending_ = false;
            consecutiveFailures_ = 0;
            if (!pdmMicCapture().takeResult()) {
                recordFailure();
                return ROUTINE_EVENT_NONE;
            }
            return processSamples();
        }
        if (now - lastSampleAt_ < SAMPLE_INTERVAL_MS) {
            return ROUTINE_EVENT_NONE;
        }
        lastSampleAt_ = now;
        samplePending_ = pdmMicCapture().request(samples_, SAMPLE_COUNT);
        if (!samplePending_) {
            Serial.printf("[MIC AMB] capture request rejected running=%u pending=%u\n",
                          pdmMicCapture().running(), pdmMicCapture().busy());
            recordFailure();
            if (consecutiveFailures_ >= MAX_CONSECUTIVE_FAILURES) {
                pdmMicCapture().end();
                micEnabled_ = false;
                lastSampleAt_ = now;
            }
        } else {
            consecutiveFailures_ = 0;
        }
        return ROUTINE_EVENT_NONE;
    }

    uint16_t rms() const { return lastRms_; }
    bool ready() const { return micEnabled_ && pdmMicCapture().running(); }
    bool noiseStateKnown() const { return classifier_.stateKnown(); }
    bool noiseDetected() const { return classifier_.noiseDetected(); }
    uint16_t failedSamples() const { return failedSamples_; }
    uint16_t restartCount() const { return restartCount_; }

private:
    static const uint8_t MAX_CONSECUTIVE_FAILURES = 3;

    bool startMicrophone() {
        M5Cardputer.Speaker.end();
        M5Cardputer.Mic.end();
        const bool started = pdmMicCapture().begin(SAMPLE_RATE);
        return started;
    }

    void recordFailure() {
        if (failedSamples_ < UINT16_MAX) ++failedSamples_;
        if (consecutiveFailures_ < MAX_CONSECUTIVE_FAILURES) {
            ++consecutiveFailures_;
        }
    }

    RoutineEvent processSamples() {
        int64_t sum = 0;
        for (size_t i = 0; i < SAMPLE_COUNT; ++i) {
            sum += samples_[i];
        }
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
    static const size_t SAMPLE_COUNT = 1024;
    static const uint32_t SAMPLE_RATE = 48000;
    static const uint32_t SAMPLE_INTERVAL_MS = 300;
    static const uint32_t MIC_RETRY_INTERVAL_MS = 1000;
    static const uint32_t SAMPLE_TIMEOUT_MS = 1000;

    int16_t samples_[SAMPLE_COUNT];
    bool micEnabled_;
    bool samplePending_;
    bool captureAllowed_;
    uint8_t consecutiveFailures_;
    uint16_t failedSamples_;
    uint16_t restartCount_;
    uint32_t lastSampleAt_;
    uint16_t lastRms_;
    SoundLevelClassifier classifier_;
};

#endif
