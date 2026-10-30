#ifndef MADBIT_STATUS_LED_POLICY_H
#define MADBIT_STATUS_LED_POLICY_H

#include <stdint.h>

enum StatusLedState {
    STATUS_LED_OFF,
    STATUS_LED_TUNER_WAITING,
    STATUS_LED_TUNER_FAR,
    STATUS_LED_TUNER_CLOSE,
    STATUS_LED_TUNER_IN_TUNE
};

struct StatusLedColor {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
};

static const uint8_t STATUS_LED_BRIGHTNESS = 255;
static const uint8_t TUNER_DISPLAY_BRIGHTNESS = 255;

inline StatusLedState selectTunerLedState(
    bool tunerActive, bool tunerHasSignal, int cents) {
    if (!tunerActive) return STATUS_LED_OFF;
    if (!tunerHasSignal) return STATUS_LED_TUNER_WAITING;
    const int absoluteCents = cents < 0 ? -cents : cents;
    if (absoluteCents <= 5) return STATUS_LED_TUNER_IN_TUNE;
    if (absoluteCents <= 20) return STATUS_LED_TUNER_CLOSE;
    return STATUS_LED_TUNER_FAR;
}

inline uint8_t tunerDisplayBrightness(bool tunerActive,
                                      uint8_t configuredBrightness) {
    return tunerActive ? TUNER_DISPLAY_BRIGHTNESS : configuredBrightness;
}

inline StatusLedColor statusLedColor(StatusLedState state) {
    switch (state) {
        case STATUS_LED_TUNER_WAITING: return {0, 180, 255};
        case STATUS_LED_TUNER_FAR: return {255, 0, 0};
        case STATUS_LED_TUNER_CLOSE: return {255, 140, 0};
        case STATUS_LED_TUNER_IN_TUNE: return {0, 255, 20};
        case STATUS_LED_OFF:
        default: return {0, 0, 0};
    }
}

#endif
