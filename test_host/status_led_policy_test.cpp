#include <cassert>
#include "personality/StatusLedPolicy.h"

int main() {
    assert(selectTunerLedState(false, false, 0) == STATUS_LED_OFF);
    assert(selectTunerLedState(true, false, 0) == STATUS_LED_TUNER_WAITING);
    assert(selectTunerLedState(true, true, 5) == STATUS_LED_TUNER_IN_TUNE);
    assert(selectTunerLedState(true, true, -20) == STATUS_LED_TUNER_CLOSE);
    assert(selectTunerLedState(true, true, 21) == STATUS_LED_TUNER_FAR);

    assert(tunerDisplayBrightness(true, 64) == 255);
    assert(tunerDisplayBrightness(false, 64) == 64);
    assert(TUNER_DISPLAY_BRIGHTNESS == 255);
    assert(STATUS_LED_BRIGHTNESS == 255);

    const StatusLedColor tuned = statusLedColor(STATUS_LED_TUNER_IN_TUNE);
    assert(tuned.green == 255);
    assert(statusLedColor(STATUS_LED_OFF).red == 0);
}
