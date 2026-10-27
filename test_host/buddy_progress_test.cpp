#include <cassert>
#include "personality/BuddyProgress.h"

int main() {
    BuddyProgress progress;
    BuddyReward reward;

    assert(progress.level() == 1);
    assert(progress.xp() == 0);
    assert(progress.totalXp() == 0);
    assert(progress.xpRequiredForNextLevel() == 100);
    assert(progress.actionCount(BUDDY_ACTION_AFFECTION) == 0);
    assert(progress.unlockedAchievementCount() == 0);

    assert(progress.award(BUDDY_ACTION_AFFECTION, 1000, reward));
    assert(reward.xpGained == 5);
    assert(!reward.leveledUp);
    assert(progress.xp() == 5);
    assert(progress.totalXp() == 5);
    assert(progress.actionCount(BUDDY_ACTION_AFFECTION) == 1);
    assert(progress.achievementUnlocked(BUDDY_ACHIEVEMENT_AFFECTION));
    assert(!progress.award(BUDDY_ACTION_AFFECTION, 2000, reward));
    assert(progress.actionCount(BUDDY_ACTION_AFFECTION) == 1);

    assert(progress.award(BUDDY_ACTION_TASK, 2000, reward));
    assert(reward.xpGained == 10);
    assert(progress.xp() == 15);
    assert(progress.totalXp() == 15);
    assert(progress.actionCount(BUDDY_ACTION_TASK) == 1);
    assert(!progress.achievementUnlocked(BUDDY_ACHIEVEMENT_ALL_ACTIONS));

    progress.restore(1, 95);
    assert(progress.totalXp() == 95);
    assert(progress.award(BUDDY_ACTION_POMODORO, 3000, reward));
    assert(reward.leveledUp);
    assert(reward.level == 2);
    assert(reward.xpGained == 25);
    assert(progress.level() == 2);
    assert(progress.xp() == 20);
    assert(progress.totalXp() == 120);
    assert(progress.xpRequiredForNextLevel() == 125);
    assert(progress.achievementUnlocked(BUDDY_ACHIEVEMENT_POMODORO));

    progress.restore(2, 124);
    assert(progress.award(BUDDY_ACTION_TUNER, 4000, reward));
    assert(reward.leveledUp);
    assert(reward.level == 3);
    assert(progress.xp() == 14);

    const uint32_t contagens[BUDDY_ACTION_COUNT] = {1, 2, 3, 4};
    progress.restore(3, 14, 375, contagens);
    assert(progress.totalXp() == 375);
    assert(progress.actionCount(BUDDY_ACTION_AFFECTION) == 1);
    assert(progress.actionCount(BUDDY_ACTION_POMODORO) == 2);
    assert(progress.actionCount(BUDDY_ACTION_TASK) == 3);
    assert(progress.actionCount(BUDDY_ACTION_TUNER) == 4);
    assert(progress.achievementUnlocked(BUDDY_ACHIEVEMENT_ALL_ACTIONS));
    assert(progress.unlockedAchievementCount() == BUDDY_ACHIEVEMENT_COUNT);

    progress.restore(1, 100);
    assert(progress.level() == 1);
    assert(progress.xp() == 0);
    progress.restore(99, 0);
    assert(progress.level() == 99);
    assert(!progress.award(BUDDY_ACTION_POMODORO, 5000, reward));
}
