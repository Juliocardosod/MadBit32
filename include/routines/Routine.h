#ifndef MADBIT_ROUTINE_H
#define MADBIT_ROUTINE_H

#include <stdint.h>

enum RoutineEvent {
    ROUTINE_EVENT_NONE = 0,
    ROUTINE_EVENT_AMBIENT_SILENCE,
    ROUTINE_EVENT_AMBIENT_NOISE
};

class Routine {
public:
    virtual ~Routine() {}
    virtual void begin() {}
    virtual RoutineEvent update(uint32_t now) = 0;
};

#endif
