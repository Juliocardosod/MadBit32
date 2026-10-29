#ifndef MADBIT_AUTOMATIC_ROUTINE_FLAGS_H
#define MADBIT_AUTOMATIC_ROUTINE_FLAGS_H

#include <stdint.h>

enum AutomaticRoutine : uint8_t {
    ROUTINE_NOISE_REACTIONS,
    ROUTINE_WEATHER,
    ROUTINE_CALENDAR,
    ROUTINE_TIME_GREETINGS,
    ROUTINE_NETWORK_ALERTS,
    ROUTINE_IDLE_BUDDY,
    ROUTINE_BATTERY_ALERTS,
    AUTOMATIC_ROUTINE_COUNT
};

class AutomaticRoutineFlags {
public:
    AutomaticRoutineFlags() {
        for (uint8_t i = 0; i < AUTOMATIC_ROUTINE_COUNT; ++i) {
            enabled_[i] = true;
        }
    }

    bool enabled(AutomaticRoutine routine) const {
        return routine < AUTOMATIC_ROUTINE_COUNT && enabled_[routine];
    }

    void setEnabled(AutomaticRoutine routine, bool enabled) {
        if (routine < AUTOMATIC_ROUTINE_COUNT) enabled_[routine] = enabled;
    }

private:
    bool enabled_[AUTOMATIC_ROUTINE_COUNT];
};

#endif
