#include <assert.h>
#include "personality/BuddyMoodController.h"

int main() {
    BuddyMoodController buddy;
    assert(buddy.reaction(0) == FACE_IRONIA);
    assert(!buddy.observe(BUDDY_MOOD_NOISE_ENDED, 1));
    assert(buddy.reaction(1) == FACE_IRONIA);

    buddy.setFocusActive(true, 2);
    assert(buddy.reaction(2) == FACE_FOCADO);

    assert(buddy.observe(BUDDY_MOOD_NOISE_STARTED, 3));
    assert(buddy.noiseActive());
    assert(buddy.reaction(3) == FACE_IRRITADO);
    assert(buddy.reaction(120000) == FACE_IRRITADO);

    assert(buddy.observe(BUDDY_MOOD_NOISE_ENDED, 120000));
    assert(!buddy.noiseActive());
    assert(buddy.reaction(120000) == FACE_ALIVIADO);
    assert(buddy.reaction(130000) == FACE_FOCADO);

    buddy.setFocusActive(false, 130000);
    assert(buddy.observe(BUDDY_MOOD_FOCUS_COMPLETED, 200000));
    assert(buddy.reaction(200000) == FACE_ORGULHOSO);
    assert(buddy.reaction(300000) == FACE_IRONIA);

    assert(buddy.observe(BUDDY_MOOD_CONNECTION_LOST, 300000));
    assert(buddy.reaction(300000) == FACE_CONFUSO);
    assert(buddy.observe(BUDDY_MOOD_CONNECTION_RESTORED, 300001));
    assert(buddy.reaction(300001) == FACE_CURIOSO);

    BuddyMoodController disabledNoise;
    assert(disabledNoise.observe(BUDDY_MOOD_NOISE_STARTED, 0));
    disabledNoise.resetNoise(1);
    assert(disabledNoise.reaction(1) == FACE_IRONIA);

    BuddyMoodController weather;
    assert(weather.observe(BUDDY_MOOD_WEATHER_CHANGED, 0));
    assert(weather.reaction(0) == FACE_CURIOSO);

    BuddyMoodController calendar;
    assert(calendar.observe(BUDDY_MOOD_FOCUS_COMPLETED, 0));
    assert(calendar.reaction(0) == FACE_ORGULHOSO);
    assert(calendar.observe(BUDDY_MOOD_CALENDAR_REMINDER, 1));
    assert(calendar.reaction(1) == FACE_CURIOSO);

    BuddyMoodController wraparound;
    const uint32_t beforeWrap = 0xFFFFFF00UL;
    assert(wraparound.observe(BUDDY_MOOD_FOCUS_COMPLETED, beforeWrap));
    assert(wraparound.reaction(beforeWrap) == FACE_ORGULHOSO);
    assert(wraparound.reaction(0x00010000UL) == FACE_IRONIA);
}
