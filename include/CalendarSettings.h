#ifndef MADBIT_CALENDAR_SETTINGS_H
#define MADBIT_CALENDAR_SETTINGS_H

#include <Arduino.h>
#include <M5Cardputer.h>
#include <Preferences.h>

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

    void draw(const String& syncStatus) const {
        M5Cardputer.Display.fillScreen(BLACK);
        M5Cardputer.Display.drawRect(2, 2, 236, 131, WHITE);
        M5Cardputer.Display.setTextSize(1);
        M5Cardputer.Display.setTextColor(YELLOW, BLACK);
        M5Cardputer.Display.drawString("GOOGLE AGENDA", 12, 9);
        M5Cardputer.Display.drawFastHLine(10, 21, 220, DARKGREY);
        M5Cardputer.Display.setTextColor(WHITE, BLACK);
        M5Cardputer.Display.drawString(
            "Intervalo: " + String(intervalMinutes_) + " min", 16, 43);
        M5Cardputer.Display.setTextColor(WHITE, BLACK);
        const String visibleStatus = syncStatus.length() > 31
            ? syncStatus.substring(0, 28) + "..." : syncStatus;
        M5Cardputer.Display.drawString(visibleStatus, 16, 83);
        M5Cardputer.Display.setTextColor(GREEN, BLACK);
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
