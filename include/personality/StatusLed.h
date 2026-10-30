#ifndef MADBIT_STATUS_LED_H
#define MADBIT_STATUS_LED_H

#include <FastLED.h>
#include "StatusLedPolicy.h"

class StatusLed {
public:
    StatusLed() : initialized_(false), lastState_(STATUS_LED_OFF),
                  lastBrightness_(255), lastFrameAt_(0),
                  powerEnabled_(false) {}

    void begin() {
        pinMode(38, OUTPUT);
        digitalWrite(38, HIGH);
        FastLED.addLeds<WS2812, 21, GRB>(pixels_, 1);
        pixels_[0] = CRGB::Black;
        FastLED.show();
        initialized_ = true;
        powerEnabled_ = true;
    }

    void update(StatusLedState state, uint8_t ledBrightnessPercent,
                uint32_t now) {
        if (!initialized_) return;
        if (!statusLedCanRun(ledBrightnessPercent)) {
            if (powerEnabled_) {
                pixels_[0] = CRGB::Black;
                FastLED.setBrightness(0);
                FastLED.show();
                digitalWrite(38, LOW);
                powerEnabled_ = false;
            }
            lastState_ = STATUS_LED_OFF;
            lastBrightness_ = 0;
            lastFrameAt_ = now;
            return;
        }
        if (!powerEnabled_) {
            digitalWrite(38, HIGH);
            powerEnabled_ = true;
        }

        const bool animated = state == STATUS_LED_WIFI_CONNECTING ||
                              state == STATUS_LED_FOCUS ||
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
    bool powerEnabled_;
};

#endif
