#ifndef MADBIT_STATUS_LED_H
#define MADBIT_STATUS_LED_H

#include <FastLED.h>
#include "StatusLedPolicy.h"

class StatusLed {
public:
    StatusLed() : initialized_(false), lastState_(STATUS_LED_OFF),
                  lastFrameAt_(0) {}

    void begin() {
        FastLED.addLeds<WS2812, 21, GRB>(pixels_, 1);
        FastLED.setBrightness(STATUS_LED_BRIGHTNESS);
        pixels_[0] = CRGB::Black;
        FastLED.show();
        initialized_ = true;
    }

    void update(StatusLedState state, uint32_t now) {
        if (!initialized_) return;
        if (state == STATUS_LED_OFF) {
            renderOff(now);
            return;
        }

        const bool animated = state == STATUS_LED_TUNER_WAITING;
        if (!animated && state == lastState_) return;
        if (animated && now - lastFrameAt_ < 20UL && state == lastState_) {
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
        pixels_[0] = CRGB(
            static_cast<uint8_t>(color.red * animationLevel / 255U),
            static_cast<uint8_t>(color.green * animationLevel / 255U),
            static_cast<uint8_t>(color.blue * animationLevel / 255U));
        FastLED.show();
        lastState_ = state;
        lastFrameAt_ = now;
    }

private:
    CRGB pixels_[1];
    bool initialized_;
    StatusLedState lastState_;
    uint32_t lastFrameAt_;

    void renderOff(uint32_t now) {
        if (lastState_ == STATUS_LED_OFF) return;
        pixels_[0] = CRGB::Black;
        FastLED.show();
        lastState_ = STATUS_LED_OFF;
        lastFrameAt_ = now;
    }
};

#endif
