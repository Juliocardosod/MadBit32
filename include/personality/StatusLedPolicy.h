#ifndef MADBIT_STATUS_LED_POLICY_H
#define MADBIT_STATUS_LED_POLICY_H

#include <stdint.h>

enum StatusLedState {
    STATUS_LED_OFF,
    STATUS_LED_WIFI_CONNECTING,
    STATUS_LED_WIFI_CONNECTED,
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

inline StatusLedState selectStatusLedState(
    bool tunerActive, bool tunerHasSignal, int cents, bool focusActive,
    bool internetKnown, bool internetAvailable, bool noiseEnabled,
    bool noiseStateKnown, bool noiseDetected, bool wifiConnecting,
    bool wifiConnected) {
    if (tunerActive) {
        if (!tunerHasSignal) return STATUS_LED_TUNER_WAITING;
        const int absoluteCents = cents < 0 ? -cents : cents;
        if (absoluteCents <= 5) return STATUS_LED_TUNER_IN_TUNE;
        if (absoluteCents <= 20) return STATUS_LED_TUNER_CLOSE;
        return STATUS_LED_TUNER_FAR;
    }
    if (focusActive) return STATUS_LED_FOCUS;
    if (internetKnown && !internetAvailable) return STATUS_LED_INTERNET_ERROR;
    if (noiseEnabled && noiseStateKnown) {
        return noiseDetected ? STATUS_LED_NOISE_HIGH : STATUS_LED_NOISE_QUIET;
    }
    if (wifiConnecting) return STATUS_LED_WIFI_CONNECTING;
    if (wifiConnected) return STATUS_LED_WIFI_CONNECTED;
    return STATUS_LED_OFF;
}

inline StatusLedColor statusLedColor(StatusLedState state) {
    switch (state) {
        case STATUS_LED_WIFI_CONNECTING: return {0, 0, 255};
        case STATUS_LED_WIFI_CONNECTED: return {0, 255, 40};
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
