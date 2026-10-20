#ifndef MADBIT_ROUTINE_MANAGER_H
#define MADBIT_ROUTINE_MANAGER_H

#include <stddef.h>
#include <stdint.h>
#include "Routine.h"

class RoutineManager {
public:
    static const size_t MAX_ROUTINES = 4;

    RoutineManager() : count_(0) {
        for (size_t i = 0; i < MAX_ROUTINES; ++i) {
            routines_[i] = 0;
        }
    }

    bool add(Routine& routine) {
        for (size_t i = 0; i < count_; ++i) {
            if (routines_[i] == &routine) {
                return false;
            }
        }
        if (count_ >= MAX_ROUTINES) {
            return false;
        }
        routines_[count_++] = &routine;
        return true;
    }

    void begin() {
        for (size_t i = 0; i < count_; ++i) {
            routines_[i]->begin();
        }
    }

    size_t update(uint32_t now, RoutineEvent* events, size_t capacity) {
        size_t eventCount = 0;
        for (size_t i = 0; i < count_; ++i) {
            const RoutineEvent event = routines_[i]->update(now);
            if (event != ROUTINE_EVENT_NONE && eventCount < capacity && events) {
                events[eventCount++] = event;
            }
        }
        return eventCount;
    }

private:
    Routine* routines_[MAX_ROUTINES];
    size_t count_;
};

#endif
