#include <cassert>
#include "routines/RoutineManager.h"

class FakeRoutine : public Routine {
public:
    explicit FakeRoutine(RoutineEvent event) : event_(event), begins_(0), updates_(0) {}
    void begin() override { ++begins_; }
    RoutineEvent update(uint32_t) override {
        ++updates_;
        return event_;
    }

    RoutineEvent event_;
    int begins_;
    int updates_;
};

int main() {
    RoutineManager manager;
    FakeRoutine silence(ROUTINE_EVENT_AMBIENT_SILENCE);
    FakeRoutine noise(ROUTINE_EVENT_AMBIENT_NOISE);
    assert(manager.add(silence));
    assert(manager.add(noise));
    assert(!manager.add(noise));

    manager.begin();
    assert(silence.begins_ == 1);
    assert(noise.begins_ == 1);

    RoutineEvent events[RoutineManager::MAX_ROUTINES];
    const size_t count = manager.update(1234, events, RoutineManager::MAX_ROUTINES);
    assert(count == 2);
    assert(events[0] == ROUTINE_EVENT_AMBIENT_SILENCE);
    assert(events[1] == ROUTINE_EVENT_AMBIENT_NOISE);
    assert(silence.updates_ == 1);
    assert(noise.updates_ == 1);
}
