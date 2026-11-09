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
    assert(progress.actionCount(BUDDY_ACTION_MUSIC) == 0);
    assert(progress.unlockedAchievementCount() == 0);

    assert(progress.award(BUDDY_ACTION_AFFECTION, 1000, reward));
    assert(reward.xpGained == 15);
    assert(reward.bonusXp == 10);
    assert(reward.achievementsUnlocked == 1);
    assert(!reward.leveledUp);
    assert(progress.xp() == 15);
    assert(progress.totalXp() == 15);
    assert(progress.actionCount(BUDDY_ACTION_AFFECTION) == 1);
    assert(progress.achievementUnlocked(BUDDY_ACHIEVEMENT_AFFECTION_1));
    assert(!progress.achievementUnlocked(BUDDY_ACHIEVEMENT_AFFECTION_5));
    assert(progress.achievementProgress(BUDDY_ACHIEVEMENT_AFFECTION_100) == 1);
    assert(BuddyProgress::achievementThreshold(BUDDY_ACHIEVEMENT_AFFECTION_100) == 100);
    assert(BuddyProgress::achievementBonusXp(BUDDY_ACHIEVEMENT_AFFECTION_100) == 250);
    assert(!progress.award(BUDDY_ACTION_AFFECTION, 2000, reward));
    assert(progress.actionCount(BUDDY_ACTION_AFFECTION) == 1);

    assert(progress.award(BUDDY_ACTION_TASK, 2000, reward));
    assert(reward.xpGained == 20);
    assert(reward.bonusXp == 10);
    assert(progress.xp() == 35);
    assert(progress.totalXp() == 35);
    assert(progress.actionCount(BUDDY_ACTION_TASK) == 1);
    assert(!progress.achievementUnlocked(BUDDY_ACHIEVEMENT_ALL_ACTIONS_1));

    assert(progress.award(BUDDY_ACTION_MUSIC, 3000, reward));
    assert(reward.xpGained == 12);
    assert(reward.bonusXp == 10);
    assert(progress.actionCount(BUDDY_ACTION_MUSIC) == 1);
    assert(progress.achievementUnlocked(BUDDY_ACHIEVEMENT_MUSIC_1));
    assert(!progress.award(BUDDY_ACTION_MUSIC, 4000, reward));
    assert(progress.award(BUDDY_ACTION_MUSIC, 603000, reward));
    assert(reward.xpGained == 2);
    assert(reward.bonusXp == 0);
    assert(progress.actionCount(BUDDY_ACTION_MUSIC) == 2);

    progress.restore(1, 95);
    assert(progress.totalXp() == 95);
    assert(progress.award(BUDDY_ACTION_POMODORO, 3000, reward));
    assert(reward.leveledUp);
    assert(reward.level == 2);
    assert(reward.xpGained == 35);
    assert(progress.level() == 2);
    assert(progress.xp() == 30);
    assert(progress.totalXp() == 130);
    assert(progress.xpRequiredForNextLevel() == 125);
    assert(progress.achievementUnlocked(BUDDY_ACHIEVEMENT_POMODORO_1));

    progress.restore(2, 124);
    assert(progress.award(BUDDY_ACTION_TUNER, 4000, reward));
    assert(reward.leveledUp);
    assert(reward.level == 3);
    assert(progress.xp() == 24);
    assert(progress.totalXp() == 249);

    BuddyProgress affectionMilestones;
    for (uint16_t i = 0; i < 100; ++i) {
        const uint32_t now = 1000UL + static_cast<uint32_t>(i) * 30001UL;
        assert(affectionMilestones.award(BUDDY_ACTION_AFFECTION, now, reward));
        const uint16_t expectedBonus = i == 0 ? 10 : i == 4 ? 20 :
                                      i == 19 ? 50 : i == 49 ? 100 :
                                      i == 99 ? 250 : 0;
        assert(reward.bonusXp == expectedBonus);
    }
    assert(affectionMilestones.actionCount(BUDDY_ACTION_AFFECTION) == 100);
    assert(affectionMilestones.achievementUnlocked(BUDDY_ACHIEVEMENT_AFFECTION_1));
    assert(affectionMilestones.achievementUnlocked(BUDDY_ACHIEVEMENT_AFFECTION_5));
    assert(affectionMilestones.achievementUnlocked(BUDDY_ACHIEVEMENT_AFFECTION_20));
    assert(affectionMilestones.achievementUnlocked(BUDDY_ACHIEVEMENT_AFFECTION_50));
    assert(affectionMilestones.achievementUnlocked(BUDDY_ACHIEVEMENT_AFFECTION_100));
    assert(affectionMilestones.unlockedAchievementCount() == 5);
    assert(affectionMilestones.totalXp() == 930);

    BuddyProgress allActions;
    assert(allActions.award(BUDDY_ACTION_AFFECTION, 1000, reward));
    assert(allActions.award(BUDDY_ACTION_POMODORO, 1000, reward));
    assert(allActions.award(BUDDY_ACTION_TASK, 1000, reward));
    assert(allActions.award(BUDDY_ACTION_TUNER, 200000, reward));
    assert(allActions.award(BUDDY_ACTION_MUSIC, 200000, reward));
    assert(reward.bonusXp == 50);
    assert(reward.achievementsUnlocked == 2);
    assert(allActions.achievementUnlocked(BUDDY_ACHIEVEMENT_ALL_ACTIONS_1));
    assert(allActions.unlockedAchievementCount() == 6);

    BuddyProgress combinedFive;
    for (uint8_t round = 0; round < 5; ++round) {
        for (uint8_t action = 0; action < BUDDY_ACTION_COUNT; ++action) {
            const uint32_t now = 1000UL +
                (static_cast<uint32_t>(round) * BUDDY_ACTION_COUNT + action) *
                    180001UL;
            assert(combinedFive.award(static_cast<BuddyAction>(action), now,
                                      reward));
        }
    }
    assert(combinedFive.achievementUnlocked(BUDDY_ACHIEVEMENT_ALL_ACTIONS_5));
    assert(combinedFive.unlockedAchievementCount() == 12);
    assert(reward.bonusXp == 120);

    const uint32_t contagens[BUDDY_ACTION_COUNT] = {100, 100, 100, 100, 100};
    progress.restore(3, 14, 375, contagens);
    assert(progress.totalXp() == 375);
    assert(progress.actionCount(BUDDY_ACTION_AFFECTION) == 100);
    assert(progress.achievementUnlocked(BUDDY_ACHIEVEMENT_AFFECTION_100));
    assert(progress.achievementUnlocked(BUDDY_ACHIEVEMENT_ALL_ACTIONS_5));
    assert(progress.unlockedAchievementCount() == BUDDY_ACHIEVEMENT_COUNT);

    const uint32_t persistedMask =
        1UL << BUDDY_ACHIEVEMENT_AFFECTION_1;
    progress.restore(3, 14, 375, contagens, persistedMask);
    assert(progress.achievementMask() == persistedMask);
    assert(progress.unlockedAchievementCount() == 1);

    const uint32_t oldMask = (1UL << BUDDY_ACHIEVEMENT_AFFECTION_1) |
                             (3UL << 20);
    const uint32_t migratedMask =
        BuddyProgress::migrateAchievementMaskWithoutMusic(oldMask);
    assert(migratedMask & (1UL << BUDDY_ACHIEVEMENT_AFFECTION_1));
    assert(migratedMask & (1UL << BUDDY_ACHIEVEMENT_ALL_ACTIONS_1));
    assert(migratedMask & (1UL << BUDDY_ACHIEVEMENT_ALL_ACTIONS_5));
    assert(!(migratedMask & (1UL << BUDDY_ACHIEVEMENT_MUSIC_1)));

    progress.restore(1, 100);
    assert(progress.level() == 1);
    assert(progress.xp() == 0);
    assert(progress.totalXp() == 0);
    progress.restore(99, 0);
    assert(progress.level() == 99);
    assert(!progress.award(BUDDY_ACTION_POMODORO, 5000, reward));
}
