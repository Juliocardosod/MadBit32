#ifndef MADBIT_STATUS_LED_H
#define MADBIT_STATUS_LED_H

#include <FastLED.h>
#include "StatusLedPolicy.h"

class StatusLed {
public:
    StatusLed() : initialized_(false), lastState_(STATUS_LED_OFF),
                  lastBrightness_(255), lastFrameAt_(0), eventState_(STATUS_LED_OFF),
                  eventStartedAt_(0), eventActive_(false) {}

    void begin() {
        pinMode(38, OUTPUT);
        digitalWrite(38, HIGH);
        FastLED.addLeds<WS2812, 21, GRB>(pixels_, 1);
        pixels_[0] = CRGB::Black;
        FastLED.show();
        initialized_ = true;
    }

    void signal(StatusLedState state, uint32_t now) {
        if (!isStatusLedEvent(state)) return;
        eventState_ = state;
        eventStartedAt_ = now;
        eventActive_ = true;
    }

    void update(StatusLedState routineState, uint8_t ledBrightnessPercent,
                uint32_t now) {
        if (!initialized_) return;
        if (!statusLedCanRun(ledBrightnessPercent)) {
            eventActive_ = false;
            renderOff(0, now);
            return;
        }

        StatusLedState state = routineState;
        if (!isRoutineLedState(state) && eventActive_) {
            if (statusLedEventActive(eventStartedAt_, now)) {
                state = statusLedEventBlinkOn(eventStartedAt_, now)
                    ? eventState_ : STATUS_LED_OFF;
            } else {
                eventActive_ = false;
            }
        }
        if (state == STATUS_LED_OFF) {
            renderOff(ledBrightnessPercent, now);
            return;
        }

        const bool animated = state == STATUS_LED_FOCUS ||
                              state == STATUS_LED_TUNER_WAITING;
        if (!animated && state == lastState_ &&
            ledBrightnessPercent == lastBrightness_) {
            return;
        }
        if (animated && now - lastFrameAt_ < 20UL && state == lastState_ &&
            ledBrightnessPercent == lastBrightness_) {
            return;
        }

        uint8_t animationLevel = 255;
        if (animated) {
            const uint8_t phase = static_cast<uint8_t>((now / 12UL) % 160UL);
            animationLevel = phase < 80
                ? static_cast<uint8_t>(48 + phase * 207 / 80)
                : static_cast<uint8_t>(255 - (phase - 80) * 207 / 80);
        }

        const StatusLedColor color = statusLedColor(state);
        FastLED.setBrightness(static_cast<uint8_t>(
            ledBrightnessPercent * 255U / 100U));
        pixels_[0] = CRGB(
            static_cast<uint8_t>(color.red * animationLevel / 255U),
            static_cast<uint8_t>(color.green * animationLevel / 255U),
            static_cast<uint8_t>(color.blue * animationLevel / 255U));
        FastLED.show();
        lastState_ = state;
        lastBrightness_ = ledBrightnessPercent;
        lastFrameAt_ = now;
    }

private:
    CRGB pixels_[1];
    bool initialized_;
    StatusLedState lastState_;
    uint8_t lastBrightness_;
    uint32_t lastFrameAt_;
    StatusLedState eventState_;
    uint32_t eventStartedAt_;
    bool eventActive_;

    void renderOff(uint8_t requestedBrightness, uint32_t now) {
        if (lastState_ == STATUS_LED_OFF &&
            lastBrightness_ == requestedBrightness) return;
        pixels_[0] = CRGB::Black;
        FastLED.setBrightness(0);
        FastLED.show();
        lastState_ = STATUS_LED_OFF;
        lastBrightness_ = requestedBrightness;
        lastFrameAt_ = now;
    }
};

#endif
