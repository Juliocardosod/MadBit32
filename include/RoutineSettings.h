#ifndef MADBIT_ROUTINE_SETTINGS_H
#define MADBIT_ROUTINE_SETTINGS_H

#include <Arduino.h>
#include <M5Cardputer.h>
#include <Preferences.h>
#include "AutomaticRoutineFlags.h"

class RoutineSettings {
public:
    RoutineSettings() : selected_(0) {}

    void begin(bool calendarDefault) {
        preferences_.begin("madbit", false);
        for (uint8_t i = 0; i < AUTOMATIC_ROUTINE_COUNT; ++i) {
            const AutomaticRoutine routine = static_cast<AutomaticRoutine>(i);
            bool fallback = true;
            if (routine == ROUTINE_CALENDAR) {
                fallback = preferences_.getBool("calendar_on_v2", calendarDefault);
            }
            const bool value = preferences_.getBool(key(routine), fallback);
            flags_.setEnabled(routine, value);
            if (!preferences_.isKey(key(routine))) {
                preferences_.putBool(key(routine), value);
            }
        }
    }

    bool enabled(AutomaticRoutine routine) const {
        return flags_.enabled(routine);
    }

    void draw() const {
        M5Cardputer.Display.fillScreen(BLACK);
        M5Cardputer.Display.drawRect(2, 2, 236, 131, WHITE);
        M5Cardputer.Display.setTextSize(1);
        M5Cardputer.Display.setTextColor(YELLOW, BLACK);
        M5Cardputer.Display.drawString("ROTINAS AUTOMATICAS", 12, 9);
        M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
        M5Cardputer.Display.drawRightString(
            String(selected_ + 1) + "/" + String(AUTOMATIC_ROUTINE_COUNT),
            228, 9);
        M5Cardputer.Display.drawFastHLine(10, 21, 220, DARKGREY);

        const uint8_t first = firstVisible();
        for (uint8_t row = 0; row < 5 && first + row < AUTOMATIC_ROUTINE_COUNT;
             ++row) {
            const AutomaticRoutine routine =
                static_cast<AutomaticRoutine>(first + row);
            const int y = 29 + row * 16;
            const bool selected = routine == selected_;
            if (selected) {
                M5Cardputer.Display.drawRoundRect(10, y - 2, 220, 15, 3, YELLOW);
            }
            M5Cardputer.Display.setTextColor(selected ? YELLOW : WHITE, BLACK);
            M5Cardputer.Display.drawString(selected ? ">" : " ", 16, y);
            M5Cardputer.Display.drawString(label(routine), 31, y);
            M5Cardputer.Display.setTextColor(
                enabled(routine) ? GREEN : DARKGREY, BLACK);
            M5Cardputer.Display.drawRightString(
                enabled(routine) ? "ATIVA" : "DESATIVADA", 222, y);
        }

        M5Cardputer.Display.setTextColor(GREEN, BLACK);
        M5Cardputer.Display.drawString(";/.: mover  ENTER: alternar", 12, 111);
        M5Cardputer.Display.drawString("`: voltar", 12, 123);
    }

    bool handle(const Keyboard_Class::KeysState& keys,
                bool keyUp, bool keyDown) {
        if (keyUp || has(keys, ';')) {
            selected_ = selected_ ? selected_ - 1 : AUTOMATIC_ROUTINE_COUNT - 1;
            return true;
        }
        if (keyDown || has(keys, '.')) {
            selected_ = (selected_ + 1) % AUTOMATIC_ROUTINE_COUNT;
            return true;
        }
        if (keys.enter) {
            const AutomaticRoutine routine =
                static_cast<AutomaticRoutine>(selected_);
            flags_.setEnabled(routine, !enabled(routine));
            preferences_.putBool(key(routine), enabled(routine));
            return true;
        }
        return false;
    }

private:
    Preferences preferences_;
    AutomaticRoutineFlags flags_;
    uint8_t selected_;

    static const char* key(AutomaticRoutine routine) {
        static const char* const keys[] = {
            "routine_noise", "routine_weather", "routine_agenda",
            "routine_time", "routine_network", "routine_idle",
            "routine_battery"
        };
        return routine < AUTOMATIC_ROUTINE_COUNT ? keys[routine] : "";
    }

    static const char* label(AutomaticRoutine routine) {
        static const char* const labels[] = {
            "Reacoes a ruido", "Avisos de clima", "Avisos da Agenda",
            "Saudacoes por horario", "Alertas de conexao", "Buddy ocioso",
            "Avisos de bateria"
        };
        return routine < AUTOMATIC_ROUTINE_COUNT ? labels[routine] : "";
    }

    uint8_t firstVisible() const {
        if (selected_ < 5) return 0;
        return selected_ - 4;
    }

    static bool has(const Keyboard_Class::KeysState& keys, char wanted) {
        for (char c : keys.word) {
            if (c == wanted || c == wanted - ('a' - 'A')) return true;
        }
        return false;
    }
};

#endif
