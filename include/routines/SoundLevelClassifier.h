#ifndef MADBIT_SOUND_LEVEL_CLASSIFIER_H
#define MADBIT_SOUND_LEVEL_CLASSIFIER_H

#include <stddef.h>
#include <stdint.h>

enum NoiseChange {
    NOISE_CHANGE_NONE = 0,
    NOISE_CHANGE_SILENCE,
    NOISE_CHANGE_NOISE
};

constexpr uint16_t SOUND_LEVEL_RMS_REFERENCE = 2400;
constexpr uint16_t SOUND_LEVEL_SILENCE_MAX_RMS =
    SOUND_LEVEL_RMS_REFERENCE / 4;
constexpr uint16_t SOUND_LEVEL_NOISE_MIN_RMS =
    SOUND_LEVEL_RMS_REFERENCE / 2;

class SoundLevelClassifier {
public:
    explicit SoundLevelClassifier(
        uint16_t noiseThreshold = SOUND_LEVEL_NOISE_MIN_RMS,
        uint16_t silenceThreshold = SOUND_LEVEL_SILENCE_MAX_RMS,
        uint8_t confirmations = 2)
        : noiseThreshold_(noiseThreshold),
          silenceThreshold_(silenceThreshold),
          confirmationsRequired_(confirmations ? confirmations : 1),
          state_(STATE_UNKNOWN),
          candidate_(STATE_UNKNOWN),
          candidateCount_(0) {}

    NoiseChange update(const int16_t* samples, size_t count) {
        if (!samples || count == 0 || noiseThreshold_ <= silenceThreshold_) {
            return NOISE_CHANGE_NONE;
        }

        // Entra em ruído a partir de 2/4 e só volta ao silêncio até 1/4.
        // Entre esses limites, mantém o estado atual para evitar oscilações.
        const bool returningToSilence = state_ == STATE_NOISE;
        const bool noisy = exceedsRms(
            samples, count,
            returningToSilence ? silenceThreshold_ : noiseThreshold_,
            !returningToSilence);
        const State desired = noisy ? STATE_NOISE : STATE_SILENCE;
        if (desired == state_) {
            candidate_ = STATE_UNKNOWN;
            candidateCount_ = 0;
            return NOISE_CHANGE_NONE;
        }

        if (desired != candidate_) {
            candidate_ = desired;
            candidateCount_ = 1;
        } else if (candidateCount_ < confirmationsRequired_) {
            ++candidateCount_;
        }

        if (candidateCount_ < confirmationsRequired_) {
            return NOISE_CHANGE_NONE;
        }

        state_ = desired;
        candidate_ = STATE_UNKNOWN;
        candidateCount_ = 0;
        return state_ == STATE_NOISE ? NOISE_CHANGE_NOISE
                                     : NOISE_CHANGE_SILENCE;
    }

    bool stateKnown() const { return state_ != STATE_UNKNOWN; }
    bool noiseDetected() const { return state_ == STATE_NOISE; }

private:
    enum State { STATE_UNKNOWN, STATE_SILENCE, STATE_NOISE };

    static bool exceedsRms(const int16_t* samples, size_t count,
                           uint16_t threshold, bool includeThreshold) {
        int64_t sum = 0;
        for (size_t i = 0; i < count; ++i) {
            sum += samples[i];
        }
        const int64_t mean = sum / static_cast<int64_t>(count);

        uint64_t sumSquares = 0;
        for (size_t i = 0; i < count; ++i) {
            const int64_t centered = static_cast<int64_t>(samples[i]) - mean;
            sumSquares += static_cast<uint64_t>(centered * centered);
        }

        const uint64_t thresholdSquared =
            static_cast<uint64_t>(threshold) * threshold;
        const uint64_t limit = thresholdSquared * count;
        return includeThreshold ? sumSquares >= limit : sumSquares > limit;
    }

    uint16_t noiseThreshold_;
    uint16_t silenceThreshold_;
    uint8_t confirmationsRequired_;
    State state_;
    State candidate_;
    uint8_t candidateCount_;
};

#endif
