#ifndef KEYBOARD_CONTROLS_H
#define KEYBOARD_CONTROLS_H

class KeyboardControls {
private:
    template <typename Keys>
    static bool containsCharacter(const Keys& keys, char expected) {
        for (char key : keys.word) {
            if (key == expected ||
                (expected >= 'a' && expected <= 'z' &&
                 key == expected - ('a' - 'A'))) {
                return true;
            }
        }
        return false;
    }

    template <typename Keys>
    static auto withFunctionKey(const Keys& keys, char shortcut, int)
        -> decltype(keys.fn, bool()) {
        return keys.fn && containsCharacter(keys, shortcut);
    }

    template <typename Keys>
    static bool withFunctionKey(const Keys&, char, long) {
        return false;
    }

public:
    template <typename Keys>
    static auto escape(const Keys& keys, int) -> decltype(keys.esc, bool()) {
        return keys.esc || containsCharacter(keys, '`');
    }

    template <typename Keys>
    static bool escape(const Keys& keys, long) {
        return withFunctionKey(keys, '`', 0) || containsCharacter(keys, '`');
    }

    template <typename Keys>
    static auto up(const Keys& keys, int) -> decltype(keys.up, bool()) {
        return keys.up || containsCharacter(keys, ';');
    }

    template <typename Keys>
    static bool up(const Keys& keys, long) {
        return withFunctionKey(keys, ';', 0) || containsCharacter(keys, ';');
    }

    template <typename Keys>
    static auto down(const Keys& keys, int) -> decltype(keys.down, bool()) {
        return keys.down || containsCharacter(keys, '.');
    }

    template <typename Keys>
    static bool down(const Keys& keys, long) {
        return withFunctionKey(keys, '.', 0) || containsCharacter(keys, '.');
    }

    template <typename Keys>
    static auto left(const Keys& keys, int) -> decltype(keys.left, bool()) {
        return keys.left || containsCharacter(keys, ',');
    }

    template <typename Keys>
    static bool left(const Keys& keys, long) {
        return withFunctionKey(keys, ',', 0) || containsCharacter(keys, ',');
    }

    template <typename Keys>
    static auto right(const Keys& keys, int) -> decltype(keys.right, bool()) {
        return keys.right || containsCharacter(keys, '/');
    }

    template <typename Keys>
    static bool right(const Keys& keys, long) {
        return withFunctionKey(keys, '/', 0) || containsCharacter(keys, '/');
    }

    template <typename Keys>
    static bool character(const Keys& keys, char expected) {
        return containsCharacter(keys, expected);
    }
};

#endif
