#include <cassert>
#include "personality/StatusLedPolicy.h"

int main() {
    assert(selectRoutineLedState(false, false, 0, false, false, false) ==
        STATUS_LED_OFF);
    assert(selectRoutineLedState(false, false, 0, true, false, false) ==
        STATUS_LED_FOCUS);
    assert(selectRoutineLedState(false, false, 0, false, true, false) ==
        STATUS_LED_OFF);
    assert(selectRoutineLedState(false, false, 0, false, true, true) ==
        STATUS_LED_NOISE_HIGH);
    assert(selectRoutineLedState(true, false, 0, true, true, true) ==
        STATUS_LED_TUNER_WAITING);
    assert(selectRoutineLedState(true, true, 5, false, false, false) ==
        STATUS_LED_TUNER_IN_TUNE);
    assert(selectRoutineLedState(true, true, -20, false, false, false) ==
        STATUS_LED_TUNER_CLOSE);
    assert(selectRoutineLedState(true, true, 21, false, false, false) ==
        STATUS_LED_TUNER_FAR);

    assert(isStatusLedEvent(STATUS_LED_WIFI_CONNECTED));
    assert(isStatusLedEvent(STATUS_LED_WIFI_ERROR));
    assert(isStatusLedEvent(STATUS_LED_INTERNET_ERROR));
    assert(isStatusLedEvent(STATUS_LED_NOISE_QUIET));
    assert(!isStatusLedEvent(STATUS_LED_NOISE_HIGH));
    assert(!isStatusLedEvent(STATUS_LED_FOCUS));
    assert(isRoutineLedState(STATUS_LED_TUNER_IN_TUNE));
    assert(isRoutineLedState(STATUS_LED_NOISE_HIGH));
    assert(!isRoutineLedState(STATUS_LED_WIFI_CONNECTED));
    assert(statusLedEventActive(100, 1099));
    assert(!statusLedEventActive(100, 1100));
    assert(statusLedEventBlinkOn(100, 100));
    assert(!statusLedEventBlinkOn(100, 280));

    assert(statusLedCanRun(1));
    assert(!statusLedCanRun(0));
}
