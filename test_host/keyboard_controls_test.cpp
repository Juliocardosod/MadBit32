#include <assert.h>
#include <stddef.h>

#include "KeyboardControls.h"

struct LegacyKeys {
    bool fn;
    char word[2];
};

struct CurrentKeys {
    bool esc;
    bool up;
    bool down;
    bool left;
    bool right;
    char word[2];
};

int main() {
    const LegacyKeys escape = {true, {'`', '\0'}};
    const LegacyKeys up = {true, {';', '\0'}};
    const LegacyKeys down = {true, {'.', '\0'}};
    const LegacyKeys left = {true, {',', '\0'}};
    const LegacyKeys right = {true, {'/', '\0'}};
    const LegacyKeys noiseShortcut = {false, {'S', '\0'}};

    assert(KeyboardControls::escape(escape, 0));
    assert(KeyboardControls::up(up, 0));
    assert(KeyboardControls::down(down, 0));
    assert(KeyboardControls::left(left, 0));
    assert(KeyboardControls::right(right, 0));
    assert(KeyboardControls::character(noiseShortcut, 's'));
    assert(!KeyboardControls::escape(noiseShortcut, 0));

    const CurrentKeys current = {false, true, false, false, true, {'\0', '\0'}};
    assert(!KeyboardControls::escape(current, 0));
    assert(KeyboardControls::up(current, 0));
    assert(!KeyboardControls::down(current, 0));
    assert(!KeyboardControls::left(current, 0));
    assert(KeyboardControls::right(current, 0));
    return 0;
}
