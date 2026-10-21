#include <cassert>
#include "personality/BuddyProgress.h"

int main() {
    BuddyProgress progress;
    BuddyReward reward;

    assert(progress.level() == 1);
    assert(progress.xp() == 0);
    assert(progress.xpRequiredForNextLevel() == 100);

    assert(progress.award(BUDDY_ACTION_AFFECTION, 1000, reward));
    assert(reward.xpGained == 5);
    assert(!reward.leveledUp);
    assert(progress.xp() == 5);
    assert(!progress.award(BUDDY_ACTION_AFFECTION, 2000, reward));

    assert(progress.award(BUDDY_ACTION_TASK, 2000, reward));
    assert(reward.xpGained == 10);
    assert(progress.xp() == 15);

    progress.restore(1, 95);
    assert(progress.award(BUDDY_ACTION_POMODORO, 3000, reward));
    assert(reward.leveledUp);
    assert(reward.level == 2);
    assert(reward.xpGained == 25);
    assert(progress.level() == 2);
    assert(progress.xp() == 20);
    assert(progress.xpRequiredForNextLevel() == 125);

    progress.restore(2, 124);
    assert(progress.award(BUDDY_ACTION_TUNER, 4000, reward));
    assert(reward.leveledUp);
    assert(reward.level == 3);
    assert(progress.xp() == 14);

    progress.restore(1, 100);
    assert(progress.level() == 1);
    assert(progress.xp() == 0);
    progress.restore(99, 0);
    assert(progress.level() == 99);
    assert(!progress.award(BUDDY_ACTION_POMODORO, 5000, reward));
}