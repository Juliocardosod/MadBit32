#ifndef MADBIT_WEATHER_SETTINGS_H
#define MADBIT_WEATHER_SETTINGS_H

#include <Arduino.h>
#include <M5Cardputer.h>
#include <Preferences.h>

class WeatherSettings {
public:
    WeatherSettings() : editing_(false) {}

    void begin() {
        preferences_.begin("madbit", false);
        city_ = preferences_.getString("weather_city", "São Paulo, SP");
        if (!city_.length()) city_ = "São Paulo, SP";
    }

    void draw() const {
        M5Cardputer.Display.fillScreen(BLACK);
        M5Cardputer.Display.drawRect(2, 2, 236, 131, WHITE);
        M5Cardputer.Display.setTextSize(1);
        M5Cardputer.Display.setTextColor(YELLOW, BLACK);
        M5Cardputer.Display.drawString("APP CLIMA", 12, 9);
        M5Cardputer.Display.drawFastHLine(10, 21, 220, DARKGREY);
        M5Cardputer.Display.setTextColor(WHITE, BLACK);
        M5Cardputer.Display.drawString("Cidade", 16, 47);
        String visibleCity = editing_ ? draft_ : city_;
        if (visibleCity.length() > 30) {
            visibleCity = visibleCity.substring(visibleCity.length() - 30);
        }
        M5Cardputer.Display.setTextColor(editing_ ? CYAN : YELLOW, BLACK);
        M5Cardputer.Display.drawString(visibleCity + (editing_ ? "_" : ""), 16, 66);
        M5Cardputer.Display.setTextColor(GREEN, BLACK);
        M5Cardputer.Display.drawString(
            editing_ ? "ENTER salva  TAB cancela" : "ENTER altera  `: voltar",
            12, 117);
    }

    bool handle(const Keyboard_Class::KeysState& keys) {
        if (!editing_) {
            if (keys.enter) {
                draft_ = city_;
                editing_ = true;
                return true;
            }
            return false;
        }
        if (keys.tab || has(keys, '`')) {
            editing_ = false;
            return true;
        }
        if (keys.enter) {
            city_ = draft_;
            preferences_.putString("weather_city", city_);
            editing_ = false;
            return true;
        }
        if (keys.del && draft_.length()) draft_.remove(draft_.length() - 1);
        for (char c : keys.word) {
            if (c >= 32 && c <= 126 && draft_.length() < 40) draft_ += c;
        }
        return true;
    }

    bool editing() const { return editing_; }
    const String& city() const { return city_; }

private:
    Preferences preferences_;
    String city_;
    String draft_;
    bool editing_;

    static bool has(const Keyboard_Class::KeysState& keys, char wanted) {
        for (char c : keys.word) {
            if (c == wanted || c == wanted - ('a' - 'A')) return true;
        }
        return false;
    }
};

#endif