#ifndef MADBIT_BUDDY_PROGRESS_H
#define MADBIT_BUDDY_PROGRESS_H

#include <stdint.h>

enum BuddyAction {
    BUDDY_ACTION_AFFECTION,
    BUDDY_ACTION_POMODORO,
    BUDDY_ACTION_TASK,
    BUDDY_ACTION_TUNER,
    BUDDY_ACTION_GITHUB,
    BUDDY_ACTION_COUNT
};

enum BuddyAchievement {
    BUDDY_ACHIEVEMENT_AFFECTION_1,
    BUDDY_ACHIEVEMENT_AFFECTION_5,
    BUDDY_ACHIEVEMENT_AFFECTION_20,
    BUDDY_ACHIEVEMENT_AFFECTION_50,
    BUDDY_ACHIEVEMENT_AFFECTION_100,
    BUDDY_ACHIEVEMENT_POMODORO_1,
    BUDDY_ACHIEVEMENT_POMODORO_5,
    BUDDY_ACHIEVEMENT_POMODORO_20,
    BUDDY_ACHIEVEMENT_POMODORO_50,
    BUDDY_ACHIEVEMENT_POMODORO_100,
    BUDDY_ACHIEVEMENT_TASK_1,
    BUDDY_ACHIEVEMENT_TASK_5,
    BUDDY_ACHIEVEMENT_TASK_20,
    BUDDY_ACHIEVEMENT_TASK_50,
    BUDDY_ACHIEVEMENT_TASK_100,
    BUDDY_ACHIEVEMENT_TUNER_1,
    BUDDY_ACHIEVEMENT_TUNER_5,
    BUDDY_ACHIEVEMENT_TUNER_20,
    BUDDY_ACHIEVEMENT_TUNER_50,
    BUDDY_ACHIEVEMENT_TUNER_100,
    BUDDY_ACHIEVEMENT_ALL_ACTIONS_1,
    BUDDY_ACHIEVEMENT_ALL_ACTIONS_5,
    BUDDY_ACHIEVEMENT_GITHUB_1,
    BUDDY_ACHIEVEMENT_GITHUB_5,
    BUDDY_ACHIEVEMENT_GITHUB_20,
    BUDDY_ACHIEVEMENT_GITHUB_50,
    BUDDY_ACHIEVEMENT_GITHUB_100,
    BUDDY_ACHIEVEMENT_COUNT
};

struct BuddyReward {
    uint16_t xpGained;
    uint16_t bonusXp;
    uint8_t level;
    uint8_t achievementsUnlocked;
    uint32_t unlockedAchievementMask;
    bool leveledUp;
};

class BuddyProgress {
public:
    BuddyProgress() : level_(1), xp_(0), totalXp_(0), achievementMask_(0) {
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
        achievementMask_ = 0;
        for (uint8_t i = 0; i < BUDDY_ACTION_COUNT; ++i) {
            actionCounts_[i] = 0;
        }
    }

    // Legacy-metrics restore: unlock milestones already reached without
    // granting their one-time bonus XP a second time.
    void restore(uint8_t level, uint16_t xp, uint32_t totalXp,
                 const uint32_t actionCounts[4]) {
        restore(level, xp);
        totalXp_ = totalXp;
        if (!actionCounts) return;
        for (uint8_t i = 0; i < 4; ++i) {
            actionCounts_[i] = actionCounts[i];
        }
        actionCounts_[BUDDY_ACTION_GITHUB] = 0;
        achievementMask_ = reachedAchievementsMask();
    }

    void restore(uint8_t level, uint16_t xp, uint32_t totalXp,
                 const uint32_t actionCounts[4],
                 uint32_t achievementMask) {
        restore(level, xp, totalXp, actionCounts);
        achievementMask_ = achievementMask & allAchievementsMask();
    }

    void restoreWithGitHub(uint8_t level, uint16_t xp, uint32_t totalXp,
                           const uint32_t actionCounts[BUDDY_ACTION_COUNT],
                           uint32_t achievementMask) {
        restore(level, xp, totalXp, actionCounts);
        actionCounts_[BUDDY_ACTION_GITHUB] = actionCounts
            ? actionCounts[BUDDY_ACTION_GITHUB] : 0;
        achievementMask_ = achievementMask & allAchievementsMask();
    }

    bool award(BuddyAction action, uint32_t now, BuddyReward& reward) {
        reward.xpGained = 0;
        reward.bonusXp = 0;
        reward.level = level_;
        reward.achievementsUnlocked = 0;
        reward.unlockedAchievementMask = 0;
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
        reward.xpGained = points;

        for (uint8_t i = 0; i < BUDDY_ACHIEVEMENT_COUNT; ++i) {
            const BuddyAchievement achievement =
                static_cast<BuddyAchievement>(i);
            const uint32_t bit = achievementBit(achievement);
            if ((achievementMask_ & bit) || !achievementReached(achievement)) {
                continue;
            }

            const uint16_t bonus = achievementBonusXp(achievement);
            achievementMask_ |= bit;
            reward.unlockedAchievementMask |= bit;
            ++reward.achievementsUnlocked;
            reward.bonusXp += bonus;
            reward.xpGained += bonus;
            xp_ += bonus;
            totalXp_ += bonus;
        }

        while (level_ < MAX_LEVEL && xp_ >= xpRequired(level_)) {
            xp_ -= xpRequired(level_);
            ++level_;
            reward.leveledUp = true;
        }
        reward.level = level_;
        return true;
    }

    uint8_t level() const { return level_; }
    uint16_t xp() const { return xp_; }
    uint32_t totalXp() const { return totalXp_; }
    uint32_t achievementMask() const { return achievementMask_; }
    uint32_t actionCount(BuddyAction action) const {
        return action < BUDDY_ACTION_COUNT ? actionCounts_[action] : 0;
    }
    bool achievementUnlocked(BuddyAchievement achievement) const {
        const uint8_t index = static_cast<uint8_t>(achievement);
        return index < BUDDY_ACHIEVEMENT_COUNT &&
               (achievementMask_ & achievementBit(achievement));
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
    uint32_t achievementProgress(BuddyAchievement achievement) const {
        const uint8_t index = static_cast<uint8_t>(achievement);
        if (index >= BUDDY_ACHIEVEMENT_COUNT) return 0;
        if (isLegacyActionAchievement(index)) {
            return actionCounts_[index / MILESTONES_PER_ACTION];
        }
        if (isGitHubAchievement(index)) {
            return actionCounts_[BUDDY_ACTION_GITHUB];
        }

        uint32_t progress = UINT32_MAX;
        for (uint8_t i = 0; i < BUDDY_ACTION_COUNT; ++i) {
            if (actionCounts_[i] < progress) progress = actionCounts_[i];
        }
        return progress;
    }
    static uint16_t achievementThreshold(BuddyAchievement achievement) {
        static const uint16_t thresholds[MILESTONES_PER_ACTION] = {
            1, 5, 20, 50, 100
        };
        const uint8_t index = static_cast<uint8_t>(achievement);
        if (isLegacyActionAchievement(index)) {
            return thresholds[index % MILESTONES_PER_ACTION];
        }
        if (index == BUDDY_ACHIEVEMENT_ALL_ACTIONS_1) return 1;
        if (index == BUDDY_ACHIEVEMENT_ALL_ACTIONS_5) return 5;
        if (isGitHubAchievement(index)) {
            return thresholds[index - BUDDY_ACHIEVEMENT_GITHUB_1];
        }
        return 0;
    }
    static uint16_t achievementBonusXp(BuddyAchievement achievement) {
        static const uint16_t bonuses[MILESTONES_PER_ACTION] = {
            10, 20, 50, 100, 250
        };
        const uint8_t index = static_cast<uint8_t>(achievement);
        if (isLegacyActionAchievement(index)) {
            return bonuses[index % MILESTONES_PER_ACTION];
        }
        if (index == BUDDY_ACHIEVEMENT_ALL_ACTIONS_1) return 40;
        if (index == BUDDY_ACHIEVEMENT_ALL_ACTIONS_5) return 100;
        if (isGitHubAchievement(index)) {
            return bonuses[index - BUDDY_ACHIEVEMENT_GITHUB_1];
        }
        return 0;
    }
    static const char* achievementName(BuddyAchievement achievement) {
        static const char* const names[BUDDY_ACHIEVEMENT_COUNT] = {
            "Carinho inicial", "Amigo do Buddy", "Carinho firme",
            "Parceiro leal", "Buddy leal", "Foco inicial",
            "Ritmo de foco", "Foco constante", "Foco implacavel",
            "Mestre do foco", "Tarefa inicial", "Organizador",
            "Lista ativa", "Executor serial", "Mestre checklist",
            "Nota inicial", "Ouvido atento", "Afina na pratica",
            "Mestre das notas", "Rock afinado", "Versatil",
            "Multiferramenta", "Projeto iniciado", "Projeto ativo",
            "Construtor constante", "Dev dedicado", "Mestre dos projetos"
        };
        const uint8_t index = static_cast<uint8_t>(achievement);
        return index < BUDDY_ACHIEVEMENT_COUNT ? names[index] : "";
    }
    uint16_t xpRequiredForNextLevel() const {
        return level_ < MAX_LEVEL ? xpRequired(level_) : 0;
    }

private:
    static const uint8_t MAX_LEVEL = 99;
    static const uint8_t MILESTONES_PER_ACTION = 5;
    // Os primeiros 20 indices pertencem as quatro acoes originais. Mantemos
    // essa faixa fixa para preservar a mascara de conquistas ja salva em NVS.
    static const uint8_t ACTION_ACHIEVEMENT_COUNT = 4 * MILESTONES_PER_ACTION;

    uint8_t level_;
    uint16_t xp_;
    uint32_t totalXp_;
    uint32_t lastAwardAt_[BUDDY_ACTION_COUNT];
    bool hasAwarded_[BUDDY_ACTION_COUNT];
    uint32_t actionCounts_[BUDDY_ACTION_COUNT];
    uint32_t achievementMask_;

    static uint32_t achievementBit(BuddyAchievement achievement) {
        const uint8_t index = static_cast<uint8_t>(achievement);
        return index < BUDDY_ACHIEVEMENT_COUNT ? 1UL << index : 0;
    }
    static uint32_t allAchievementsMask() {
        return (1UL << BUDDY_ACHIEVEMENT_COUNT) - 1;
    }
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
            case BUDDY_ACTION_GITHUB: return 20;
            default: return 0;
        }
    }
    static uint32_t cooldown(BuddyAction action) {
        switch (action) {
            case BUDDY_ACTION_AFFECTION: return 30000UL;
            case BUDDY_ACTION_POMODORO: return 1000UL;
            case BUDDY_ACTION_TASK: return 15000UL;
            case BUDDY_ACTION_TUNER: return 180000UL;
            case BUDDY_ACTION_GITHUB: return 0;
            default: return UINT32_MAX;
        }
    }
    bool achievementReached(BuddyAchievement achievement) const {
        const uint8_t index = static_cast<uint8_t>(achievement);
        const uint32_t target = achievementThreshold(achievement);
        if (isLegacyActionAchievement(index)) {
            const BuddyAction action = static_cast<BuddyAction>(
                index / MILESTONES_PER_ACTION);
            return actionCounts_[action] >= target;
        }
        if (isGitHubAchievement(index)) {
            return actionCounts_[BUDDY_ACTION_GITHUB] >= target;
        }
        for (uint8_t i = 0; i < BUDDY_ACTION_COUNT; ++i) {
            if (actionCounts_[i] < target) return false;
        }
        return target > 0;
    }

    static bool isLegacyActionAchievement(uint8_t index) {
        return index < ACTION_ACHIEVEMENT_COUNT;
    }

    static bool isGitHubAchievement(uint8_t index) {
        return index >= BUDDY_ACHIEVEMENT_GITHUB_1 &&
               index <= BUDDY_ACHIEVEMENT_GITHUB_100;
    }
    uint32_t reachedAchievementsMask() const {
        uint32_t mask = 0;
        for (uint8_t i = 0; i < BUDDY_ACHIEVEMENT_COUNT; ++i) {
            const BuddyAchievement achievement =
                static_cast<BuddyAchievement>(i);
            if (achievementReached(achievement)) {
                mask |= achievementBit(achievement);
            }
        }
        return mask;
    }
};

#endif
