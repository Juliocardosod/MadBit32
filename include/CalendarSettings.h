#ifndef MADBIT_CALENDAR_SETTINGS_H
#define MADBIT_CALENDAR_SETTINGS_H

#include <Arduino.h>
#include <M5Cardputer.h>
#include <Preferences.h>

class CalendarSettings {
public:
    CalendarSettings() : selected_(0), enabled_(false), intervalMinutes_(5) {}

    void begin(bool enabledDefault, uint8_t intervalDefault) {
        preferences_.begin("madbit", false);
        // Chave nova para aplicar o padrao atual sem herdar o antigo estado
        // desativado usado antes da configuracao da Agenda.
        enabled_ = preferences_.getBool("calendar_on_v2", enabledDefault);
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
        drawRow(0, String("Agenda: ") + (enabled_ ? "ATIVADA" : "desativada"));
        drawRow(1, "Intervalo: " + String(intervalMinutes_) + " min");
        M5Cardputer.Display.setTextColor(WHITE, BLACK);
        const String visibleStatus = syncStatus.length() > 31
            ? syncStatus.substring(0, 28) + "..." : syncStatus;
        M5Cardputer.Display.drawString(visibleStatus, 16, 83);
        M5Cardputer.Display.setTextColor(GREEN, BLACK);
        M5Cardputer.Display.drawString(";/.: mover  ENTER ativa", 12, 99);
        M5Cardputer.Display.drawString(",/.: ajusta intervalo", 12, 112);
        M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
        M5Cardputer.Display.drawString("Credenciais: arquivo no microSD", 12, 125);
    }

    bool handle(const Keyboard_Class::KeysState& keys,
                bool keyUp, bool keyDown, bool keyLeft, bool keyRight) {
        if (keyUp || has(keys, ';')) {
            selected_ = selected_ ? selected_ - 1 : 1;
            return true;
        }
        if (keyDown || has(keys, '.')) {
            selected_ = (selected_ + 1) % 2;
            return true;
        }
        if (selected_ == 1 && (keyLeft || has(keys, ',')) && intervalMinutes_ > 1) {
            --intervalMinutes_;
            preferences_.putUChar("calendar_min", intervalMinutes_);
            return true;
        }
        if (selected_ == 1 && (keyRight || has(keys, '/')) && intervalMinutes_ < 60) {
            ++intervalMinutes_;
            preferences_.putUChar("calendar_min", intervalMinutes_);
            return true;
        }
        if (selected_ == 0 && keys.enter) {
            enabled_ = !enabled_;
            preferences_.putBool("calendar_on_v2", enabled_);
            return true;
        }
        return false;
    }

    bool enabled() const { return enabled_; }
    uint8_t intervalMinutes() const { return intervalMinutes_; }

private:
    Preferences preferences_;
    uint8_t selected_;
    bool enabled_;
    uint8_t intervalMinutes_;

    static bool has(const Keyboard_Class::KeysState& keys, char wanted) {
        for (char c : keys.word) {
            if (c == wanted || c == wanted - ('a' - 'A')) return true;
        }
        return false;
    }

    void drawRow(uint8_t row, const String& label) const {
        const int y = 42 + row * 24;
        const bool selected = selected_ == row;
        if (selected) {
            M5Cardputer.Display.drawRoundRect(10, y - 3, 220, 19, 3, YELLOW);
        }
        M5Cardputer.Display.setTextColor(selected ? YELLOW : WHITE, BLACK);
        M5Cardputer.Display.drawString(selected ? ">" : " ", 16, y);
        M5Cardputer.Display.drawString(label, 32, y);
    }
};

#endif
