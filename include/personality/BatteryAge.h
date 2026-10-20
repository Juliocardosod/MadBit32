#ifndef MADBIT_BATTERY_AGE_H
#define MADBIT_BATTERY_AGE_H

enum BatteryAgeStage {
    BATTERY_AGE_UNKNOWN = -1,
    BATTERY_AGE_YOUNG = 0,
    BATTERY_AGE_AGING,
    BATTERY_AGE_OLD,
    BATTERY_AGE_SKELETON
};

class BatteryAge {
public:
    static BatteryAgeStage fromPercent(int percent) {
        if (percent < 0 || percent > 100) {
            return BATTERY_AGE_UNKNOWN;
        }
        if (percent <= 10) {
            return BATTERY_AGE_SKELETON;
        }
        if (percent <= 20) {
            return BATTERY_AGE_OLD;
        }
        if (percent <= 30) {
            return BATTERY_AGE_AGING;
        }
        return BATTERY_AGE_YOUNG;
    }
};

#endif
