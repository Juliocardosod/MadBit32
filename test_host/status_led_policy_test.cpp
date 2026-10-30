#include <cassert>
#include "personality/StatusLedPolicy.h"

int main() {
    assert(selectStatusLedState(false, false, 0, false,
        false, false, false, false, false, true, false) ==
        STATUS_LED_WIFI_CONNECTING);
    assert(selectStatusLedState(false, false, 0, false,
        false, false, false, false, false, false, true) ==
        STATUS_LED_WIFI_CONNECTED);
    assert(selectStatusLedState(false, false, 0, false,
        true, false, false, false, false, false, true) ==
        STATUS_LED_INTERNET_ERROR);

    assert(selectStatusLedState(false, false, 0, true,
        false, false, false, false, false, false, true) == STATUS_LED_FOCUS);
    assert(selectStatusLedState(true, false, 0, true,
        false, false, false, false, false, false, true) ==
        STATUS_LED_TUNER_WAITING);
    assert(selectStatusLedState(true, true, 5, false,
        false, false, false, false, false, false, false) ==
        STATUS_LED_TUNER_IN_TUNE);
    assert(selectStatusLedState(true, true, -20, false,
        false, false, false, false, false, false, false) ==
        STATUS_LED_TUNER_CLOSE);
    assert(selectStatusLedState(true, true, 21, false,
        false, false, false, false, false, false, false) ==
        STATUS_LED_TUNER_FAR);

    assert(selectStatusLedState(false, false, 0, false,
        false, false, true, true, false, false, false) ==
        STATUS_LED_NOISE_QUIET);
    assert(selectStatusLedState(false, false, 0, false,
        false, false, true, true, true, false, false) ==
        STATUS_LED_NOISE_HIGH);
    assert(selectStatusLedState(false, false, 0, false,
        false, false, false, false, false, false, false) == STATUS_LED_OFF);

    assert(statusLedCanRun(1));
    assert(!statusLedCanRun(0));
}
