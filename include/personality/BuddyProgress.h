#ifndef MADBIT_BUDDY_PROGRESS_H
#define MADBIT_BUDDY_PROGRESS_H

#include <stdint.h>

enum BuddyAction {
    BUDDY_ACTION_AFFECTION,
    BUDDY_ACTION_POMODORO,
    BUDDY_ACTION_TASK,
    BUDDY_ACTION_TUNER,
    BUDDY_ACTION_COUNT
};

struct BuddyReward {
    uint16_t xpGained;
    uint8_t level;
    bool leveledUp;
};

class BuddyProgress {
public:
    BuddyProgress() : level_(1), xp_(0) {
        for (uint8_t i = 0; i < BUDDY_ACTION_COUNT; ++i) {
            lastAwardAt_[i] = 0;
            hasAwarded_[i] = false;
        }
    }

    void restore(uint8_t level, uint16_t xp) {
        if (level < 1 || level > MAX_LEVEL || xp >= xpRequired(level)) {
            level_ = 1;
            xp_ = 0;
            return;
        }
        level_ = level;
        xp_ = xp;
    }

    bool award(BuddyAction action, uint32_t now, BuddyReward& reward) {
        reward.xpGained = 0;
        reward.level = level_;
        reward.leveledUp = false;
        if (action >= BUDDY_ACTION_COUNT || level_ >= MAX_LEVEL) return false;

        if (hasAwarded_[action] && now - lastAwardAt_[action] < cooldown(action)) {
            return false;
        }
        hasAwarded_[action] = true;
        lastAwardAt_[action] = now;

        const uint16_t points = xpFor(action);
        xp_ += points;
        while (level_ < MAX_LEVEL && xp_ >= xpRequired(level_)) {
            xp_ -= xpRequired(level_);
            ++level_;
            reward.leveledUp = true;
        }
        reward.xpGained = points;
        reward.level = level_;
        return true;
    }

    uint8_t level() const { return level_; }
    uint16_t xp() const { return xp_; }
    uint16_t xpRequiredForNextLevel() const {
        return level_ < MAX_LEVEL ? xpRequired(level_) : 0;
    }

private:
    static const uint8_t MAX_LEVEL = 99;

    uint8_t level_;
    uint16_t xp_;
    uint32_t lastAwardAt_[BUDDY_ACTION_COUNT];
    bool hasAwarded_[BUDDY_ACTION_COUNT];

    static uint16_t xpRequired(uint8_t level) {
        return static_cast<uint16_t>(100 + (level - 1) * 25);
    }

    static uint16_t xpFor(BuddyAction action) {
        switch (action) {
            case BUDDY_ACTION_AFFECTION: return 5;
            case BUDDY_ACTION_POMODORO: return 25;
            case BUDDY_ACTION_TASK: return 10;
            case BUDDY_ACTION_TUNER: return 15;
            default: return 0;
        }
    }

    static uint32_t cooldown(BuddyAction action) {
        switch (action) {
            case BUDDY_ACTION_AFFECTION: return 30000UL;
            case BUDDY_ACTION_POMODORO: return 1000UL;
            case BUDDY_ACTION_TASK: return 15000UL;
            case BUDDY_ACTION_TUNER: return 180000UL;
            default: return UINT32_MAX;
        }
    }
};

#endif