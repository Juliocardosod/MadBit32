#include <cassert>
#include "personality/BatteryAge.h"

int main() {
    assert(BatteryAge::fromPercent(100) == BATTERY_AGE_YOUNG);
    assert(BatteryAge::fromPercent(31) == BATTERY_AGE_YOUNG);
    assert(BatteryAge::fromPercent(30) == BATTERY_AGE_AGING);
    assert(BatteryAge::fromPercent(21) == BATTERY_AGE_AGING);
    assert(BatteryAge::fromPercent(20) == BATTERY_AGE_OLD);
    assert(BatteryAge::fromPercent(11) == BATTERY_AGE_OLD);
    assert(BatteryAge::fromPercent(10) == BATTERY_AGE_SKELETON);
    assert(BatteryAge::fromPercent(0) == BATTERY_AGE_SKELETON);
    assert(BatteryAge::fromPercent(-1) == BATTERY_AGE_UNKNOWN);
    assert(BatteryAge::fromPercent(101) == BATTERY_AGE_UNKNOWN);
}
