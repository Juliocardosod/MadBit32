#ifndef MADBIT_STATUS_LED_POLICY_H
#define MADBIT_STATUS_LED_POLICY_H

#include <stdint.h>

enum StatusLedState {
    STATUS_LED_OFF,
    STATUS_LED_WIFI_CONNECTING,
    STATUS_LED_WIFI_CONNECTED,
    STATUS_LED_WIFI_ERROR,
    STATUS_LED_INTERNET_ERROR,
    STATUS_LED_FOCUS,
    STATUS_LED_TUNER_WAITING,
    STATUS_LED_TUNER_FAR,
    STATUS_LED_TUNER_CLOSE,
    STATUS_LED_TUNER_IN_TUNE,
    STATUS_LED_NOISE_QUIET,
    STATUS_LED_NOISE_HIGH
};

struct StatusLedColor {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
};

static const uint32_t STATUS_LED_EVENT_DURATION_MS = 1000UL;
static const uint32_t STATUS_LED_EVENT_BLINK_INTERVAL_MS = 180UL;

inline StatusLedState selectRoutineLedState(
    bool tunerActive, bool tunerHasSignal, int cents, bool focusActive,
    bool noiseActive, bool noiseDetected) {
    if (tunerActive) {
        if (!tunerHasSignal) return STATUS_LED_TUNER_WAITING;
        const int absoluteCents = cents < 0 ? -cents : cents;
        if (absoluteCents <= 5) return STATUS_LED_TUNER_IN_TUNE;
        if (absoluteCents <= 20) return STATUS_LED_TUNER_CLOSE;
        return STATUS_LED_TUNER_FAR;
    }
    if (focusActive) return STATUS_LED_FOCUS;
    if (noiseActive && noiseDetected) return STATUS_LED_NOISE_HIGH;
    return STATUS_LED_OFF;
}

inline bool isRoutineLedState(StatusLedState state) {
    switch (state) {
        case STATUS_LED_FOCUS:
        case STATUS_LED_TUNER_WAITING:
        case STATUS_LED_TUNER_FAR:
        case STATUS_LED_TUNER_CLOSE:
        case STATUS_LED_TUNER_IN_TUNE:
        case STATUS_LED_NOISE_HIGH:
            return true;
        default:
            return false;
    }
}

inline bool isStatusLedEvent(StatusLedState state) {
    switch (state) {
        case STATUS_LED_WIFI_CONNECTING:
        case STATUS_LED_WIFI_CONNECTED:
        case STATUS_LED_WIFI_ERROR:
        case STATUS_LED_INTERNET_ERROR:
        case STATUS_LED_NOISE_QUIET:
            return true;
        default:
            return false;
    }
}

inline bool statusLedEventActive(uint32_t startedAt, uint32_t now) {
    return now - startedAt < STATUS_LED_EVENT_DURATION_MS;
}

inline bool statusLedEventBlinkOn(uint32_t startedAt, uint32_t now) {
    return statusLedEventActive(startedAt, now) &&
        ((now - startedAt) / STATUS_LED_EVENT_BLINK_INTERVAL_MS) % 2U == 0;
}

inline StatusLedColor statusLedColor(StatusLedState state) {
    switch (state) {
        case STATUS_LED_WIFI_CONNECTING: return {0, 0, 255};
        case STATUS_LED_WIFI_CONNECTED: return {0, 255, 40};
        case STATUS_LED_WIFI_ERROR: return {255, 0, 0};
        case STATUS_LED_INTERNET_ERROR: return {255, 0, 0};
        case STATUS_LED_FOCUS: return {160, 0, 255};
        case STATUS_LED_TUNER_WAITING: return {0, 180, 255};
        case STATUS_LED_TUNER_FAR: return {255, 0, 0};
        case STATUS_LED_TUNER_CLOSE: return {255, 140, 0};
        case STATUS_LED_TUNER_IN_TUNE: return {0, 255, 20};
        case STATUS_LED_NOISE_QUIET: return {0, 140, 60};
        case STATUS_LED_NOISE_HIGH: return {255, 50, 0};
        case STATUS_LED_OFF:
        default: return {0, 0, 0};
    }
}

inline bool statusLedCanRun(uint8_t ledBrightnessPercent) {
    return ledBrightnessPercent > 0;
}

#endif
