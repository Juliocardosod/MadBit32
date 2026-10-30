#include <cassert>
#include "AutomaticRoutineFlags.h"

int main() {
    AutomaticRoutineFlags flags;
    for (uint8_t i = 0; i < AUTOMATIC_ROUTINE_COUNT; ++i) {
        assert(flags.enabled(static_cast<AutomaticRoutine>(i)));
    }

    flags.setEnabled(ROUTINE_CALENDAR, false);
    assert(!flags.enabled(ROUTINE_CALENDAR));
    assert(flags.enabled(ROUTINE_WEATHER));

    flags.setEnabled(ROUTINE_CALENDAR, true);
    assert(flags.enabled(ROUTINE_CALENDAR));
}
