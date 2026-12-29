#ifndef MADBIT_CALENDAR_SETTINGS_H
#define MADBIT_CALENDAR_SETTINGS_H

#include <Arduino.h>
#include <M5Cardputer.h>
#include <Preferences.h>
#include "UiTheme.h"

class CalendarSettings {
public:
    CalendarSettings() : intervalMinutes_(5) {}

    void begin(uint8_t intervalDefault) {
        preferences_.begin("madbit", false);
        intervalMinutes_ = preferences_.getUChar("calendar_min", intervalDefault);
        if (intervalMinutes_ < 1 || intervalMinutes_ > 60) {
            intervalMinutes_ = intervalDefault;
            preferences_.putUChar("calendar_min", intervalMinutes_);
        }
    }

    void draw(const String& syncStatus, const UiTheme& theme) const {
        theme.frame("GOOGLE AGENDA");
        M5Cardputer.Display.setTextSize(1);
        M5Cardputer.Display.setTextColor(WHITE, BLACK);
        M5Cardputer.Display.drawString(
            "Intervalo: " + String(intervalMinutes_) + " min", 16, 43);
        M5Cardputer.Display.setTextColor(WHITE, BLACK);
        const String visibleStatus = syncStatus.length() > 31
            ? syncStatus.substring(0, 28) + "..." : syncStatus;
        M5Cardputer.Display.drawString(visibleStatus, 16, 83);
        M5Cardputer.Display.setTextColor(theme.accent(), BLACK);
        M5Cardputer.Display.drawString(", /: ajusta intervalo", 12, 99);
        M5Cardputer.Display.drawString("Liga/desliga em Rotinas", 12, 112);
        M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
        M5Cardputer.Display.drawString("Credenciais em arquivo local", 12, 125);
    }

    bool handle(const Keyboard_Class::KeysState& keys,
                bool keyLeft, bool keyRight) {
        if ((keyLeft || has(keys, ',')) && intervalMinutes_ > 1) {
            --intervalMinutes_;
            preferences_.putUChar("calendar_min", intervalMinutes_);
            return true;
        }
        if ((keyRight || has(keys, '/')) && intervalMinutes_ < 60) {
            ++intervalMinutes_;
            preferences_.putUChar("calendar_min", intervalMinutes_);
            return true;
        }
        return false;
    }

    uint8_t intervalMinutes() const { return intervalMinutes_; }

private:
    Preferences preferences_;
    uint8_t intervalMinutes_;

    static bool has(const Keyboard_Class::KeysState& keys, char wanted) {
        for (char c : keys.word) {
            if (c == wanted || c == wanted - ('a' - 'A')) return true;
        }
        return false;
    }
};

#endif
