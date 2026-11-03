#ifndef MADBIT_BUDDY_MOOD_CONTROLLER_H
#define MADBIT_BUDDY_MOOD_CONTROLLER_H

#include <stdint.h>
#include "FaceSelector.h"

enum BuddyMoodEvent {
    BUDDY_MOOD_NOISE_STARTED = 0,
    BUDDY_MOOD_NOISE_ENDED,
    BUDDY_MOOD_FOCUS_COMPLETED,
    BUDDY_MOOD_TUNER_SUCCESS,
    BUDDY_MOOD_CONNECTION_LOST,
    BUDDY_MOOD_CONNECTION_RESTORED,
    BUDDY_MOOD_CALENDAR_REMINDER,
    BUDDY_MOOD_WEATHER_CHANGED
};

// Controlador determinístico: estados de humor com duração limitada, sem
// rede neural, aprendizado automático ou gravações periódicas na flash.
class BuddyMoodController {
private:
    enum MoodIndex {
        MOOD_FOCUS = 0,
        MOOD_PRIDE,
        MOOD_CURIOSITY,
        MOOD_CONFUSION,
        MOOD_IRRITATION,
        MOOD_RELIEF,
        MOOD_COUNT
    };

    enum {
        DECAY_TICK_MS = 5000,
        MIN_EXPRESSION_SCORE = 28,
        FOCUS_SCORE = 72,
        NOISE_SCORE = 92
    };

    uint8_t scores_[MOOD_COUNT];
    uint32_t lastDecayAt_;
    bool clockStarted_;
    bool focusActive_;
    bool noiseActive_;

    static uint8_t decayPerTick(MoodIndex mood) {
        switch (mood) {
            case MOOD_FOCUS: return 4;
            case MOOD_PRIDE: return 6;
            case MOOD_CURIOSITY: return 4;
            case MOOD_CONFUSION: return 5;
            case MOOD_IRRITATION: return 8;
            case MOOD_RELIEF: return 7;
            default: return 0;
        }
    }

    void pulse(MoodIndex mood, uint8_t score) {
        if (score > scores_[mood]) scores_[mood] = score;
    }

    void clearTransientMoods() {
        scores_[MOOD_PRIDE] = 0;
        scores_[MOOD_CURIOSITY] = 0;
        scores_[MOOD_CONFUSION] = 0;
        scores_[MOOD_RELIEF] = 0;
    }

public:
    BuddyMoodController()
        : lastDecayAt_(0), clockStarted_(false), focusActive_(false),
          noiseActive_(false) {
        for (uint8_t i = 0; i < MOOD_COUNT; ++i) scores_[i] = 0;
    }

    void update(uint32_t now) {
        if (!clockStarted_) {
            lastDecayAt_ = now;
            clockStarted_ = true;
            return;
        }

        const uint32_t elapsed = now - lastDecayAt_;
        const uint32_t ticks = elapsed / DECAY_TICK_MS;
        if (ticks) {
            lastDecayAt_ += ticks * DECAY_TICK_MS;
            for (uint8_t i = 0; i < MOOD_COUNT; ++i) {
                const uint32_t loss = ticks * decayPerTick(
                    static_cast<MoodIndex>(i));
                scores_[i] = loss >= scores_[i]
                                 ? 0
                                 : static_cast<uint8_t>(scores_[i] - loss);
            }
        }

        if (focusActive_) scores_[MOOD_FOCUS] = FOCUS_SCORE;
        if (noiseActive_) scores_[MOOD_IRRITATION] = NOISE_SCORE;
    }

    void setFocusActive(bool active, uint32_t now) {
        update(now);
        if (active == focusActive_) return;

        focusActive_ = active;
        scores_[MOOD_FOCUS] = active ? FOCUS_SCORE : 0;
    }

    void resetNoise(uint32_t now) {
        update(now);
        noiseActive_ = false;
        scores_[MOOD_IRRITATION] = 0;
        scores_[MOOD_RELIEF] = 0;
    }

    bool observe(BuddyMoodEvent event, uint32_t now) {
        update(now);
        switch (event) {
            case BUDDY_MOOD_NOISE_STARTED:
                clearTransientMoods();
                noiseActive_ = true;
                scores_[MOOD_IRRITATION] = NOISE_SCORE;
                return true;

            case BUDDY_MOOD_NOISE_ENDED:
                if (!noiseActive_) return false;
                noiseActive_ = false;
                clearTransientMoods();
                scores_[MOOD_IRRITATION] = 0;
                pulse(MOOD_RELIEF, 75);
                return true;

            case BUDDY_MOOD_FOCUS_COMPLETED:
                clearTransientMoods();
                focusActive_ = false;
                scores_[MOOD_FOCUS] = 0;
                pulse(MOOD_PRIDE, 86);
                return true;

            case BUDDY_MOOD_TUNER_SUCCESS:
                clearTransientMoods();
                pulse(MOOD_PRIDE, 76);
                return true;

            case BUDDY_MOOD_CONNECTION_LOST:
                clearTransientMoods();
                pulse(MOOD_CONFUSION, 82);
                return true;

            case BUDDY_MOOD_CONNECTION_RESTORED:
                clearTransientMoods();
                pulse(MOOD_CURIOSITY, 46);
                return true;

            case BUDDY_MOOD_CALENDAR_REMINDER:
                clearTransientMoods();
                pulse(MOOD_CURIOSITY, 52);
                return true;

            case BUDDY_MOOD_WEATHER_CHANGED:
                clearTransientMoods();
                pulse(MOOD_CURIOSITY, 40);
                return true;
        }
        return false;
    }

    FaceReaction reaction(uint32_t now) {
        update(now);

        if (noiseActive_) return FACE_IRRITADO;
        if (focusActive_) {
            return scores_[MOOD_RELIEF] >= scores_[MOOD_FOCUS]
                       ? FACE_ALIVIADO : FACE_FOCADO;
        }

        MoodIndex strongest = MOOD_COUNT;
        uint8_t strongestScore = 0;
        static const MoodIndex priority[] = {
            MOOD_PRIDE, MOOD_CONFUSION, MOOD_RELIEF, MOOD_CURIOSITY
        };
        for (uint8_t i = 0; i < sizeof(priority) / sizeof(priority[0]); ++i) {
            const MoodIndex mood = priority[i];
            if (scores_[mood] > strongestScore) {
                strongest = mood;
                strongestScore = scores_[mood];
            }
        }

        if (strongestScore < MIN_EXPRESSION_SCORE) return FACE_IRONIA;
        switch (strongest) {
            case MOOD_PRIDE: return FACE_ORGULHOSO;
            case MOOD_CONFUSION: return FACE_CONFUSO;
            case MOOD_RELIEF: return FACE_ALIVIADO;
            case MOOD_CURIOSITY: return FACE_CURIOSO;
            default: return FACE_IRONIA;
        }
    }

    bool noiseActive() const { return noiseActive_; }
};

#endif
