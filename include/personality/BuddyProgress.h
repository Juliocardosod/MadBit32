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

enum BuddyAchievement {
    BUDDY_ACHIEVEMENT_AFFECTION,
    BUDDY_ACHIEVEMENT_POMODORO,
    BUDDY_ACHIEVEMENT_TASK,
    BUDDY_ACHIEVEMENT_TUNER,
    BUDDY_ACHIEVEMENT_ALL_ACTIONS,
    BUDDY_ACHIEVEMENT_COUNT
};

struct BuddyReward {
    uint16_t xpGained;
    uint8_t level;
    bool leveledUp;
};

class BuddyProgress {
public:
    BuddyProgress() : level_(1), xp_(0), totalXp_(0) {
        for (uint8_t i = 0; i < BUDDY_ACTION_COUNT; ++i) {
            lastAwardAt_[i] = 0;
            hasAwarded_[i] = false;
            actionCounts_[i] = 0;
        }
    }

    void restore(uint8_t level, uint16_t xp) {
        if (level < 1 || level > MAX_LEVEL || xp >= xpRequired(level)) {
            level_ = 1;
            xp_ = 0;
        } else {
            level_ = level;
            xp_ = xp;
        }
        totalXp_ = lifetimeXpFor(level_, xp_);
        for (uint8_t i = 0; i < BUDDY_ACTION_COUNT; ++i) {
            actionCounts_[i] = 0;
        }
    }

    void restore(uint8_t level, uint16_t xp, uint32_t totalXp,
                 const uint32_t actionCounts[BUDDY_ACTION_COUNT]) {
        restore(level, xp);
        totalXp_ = totalXp;
        if (!actionCounts) return;
        for (uint8_t i = 0; i < BUDDY_ACTION_COUNT; ++i) {
            actionCounts_[i] = actionCounts[i];
        }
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
        totalXp_ += points;
        ++actionCounts_[action];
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
    uint32_t totalXp() const { return totalXp_; }
    uint32_t actionCount(BuddyAction action) const {
        return action < BUDDY_ACTION_COUNT ? actionCounts_[action] : 0;
    }
    bool achievementUnlocked(BuddyAchievement achievement) const {
        switch (achievement) {
            case BUDDY_ACHIEVEMENT_AFFECTION:
                return actionCount(BUDDY_ACTION_AFFECTION) >= 1;
            case BUDDY_ACHIEVEMENT_POMODORO:
                return actionCount(BUDDY_ACTION_POMODORO) >= 1;
            case BUDDY_ACHIEVEMENT_TASK:
                return actionCount(BUDDY_ACTION_TASK) >= 1;
            case BUDDY_ACHIEVEMENT_TUNER:
                return actionCount(BUDDY_ACTION_TUNER) >= 1;
            case BUDDY_ACHIEVEMENT_ALL_ACTIONS:
                for (uint8_t i = 0; i < BUDDY_ACTION_COUNT; ++i) {
                    if (!actionCounts_[i]) return false;
                }
                return true;
            default:
                return false;
        }
    }
    uint8_t unlockedAchievementCount() const {
        uint8_t unlocked = 0;
        for (uint8_t i = 0; i < BUDDY_ACHIEVEMENT_COUNT; ++i) {
            if (achievementUnlocked(static_cast<BuddyAchievement>(i))) {
                ++unlocked;
            }
        }
        return unlocked;
    }
    uint16_t xpRequiredForNextLevel() const {
        return level_ < MAX_LEVEL ? xpRequired(level_) : 0;
    }

private:
    static const uint8_t MAX_LEVEL = 99;

    uint8_t level_;
    uint16_t xp_;
    uint32_t totalXp_;
    uint32_t lastAwardAt_[BUDDY_ACTION_COUNT];
    bool hasAwarded_[BUDDY_ACTION_COUNT];
    uint32_t actionCounts_[BUDDY_ACTION_COUNT];

    static uint16_t xpRequired(uint8_t level) {
        return static_cast<uint16_t>(100 + (level - 1) * 25);
    }

    static uint32_t lifetimeXpFor(uint8_t level, uint16_t xp) {
        uint32_t total = xp;
        for (uint8_t previousLevel = 1; previousLevel < level;
             ++previousLevel) {
            total += xpRequired(previousLevel);
        }
        return total;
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
