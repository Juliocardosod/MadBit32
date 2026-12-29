#ifndef MADBIT_WEATHER_SETTINGS_H
#define MADBIT_WEATHER_SETTINGS_H

#include <Arduino.h>
#include <M5Cardputer.h>
#include <Preferences.h>
#include "UiTheme.h"

class WeatherSettings {
public:
    enum { CITY_COUNT = 10, CUSTOM_CITY = CITY_COUNT };

    WeatherSettings() : editing_(false), selected_(0) {}

    void begin() {
        preferences_.begin("madbit", false);
        city_ = preferences_.getString("weather_city", "Sao Paulo, SP");
        if (!city_.length()) city_ = "Sao Paulo, SP";
        selected_ = cityIndex(city_);
    }

    void draw(const UiTheme& theme) const {
        theme.frame(editing_ ? "CIDADE PERSONALIZADA" : "CIDADE DO CLIMA");
        if (editing_) {
            M5Cardputer.Display.fillRoundRect(8, 31, 224, 61, 9, theme.panel());
            M5Cardputer.Display.setTextColor(theme.secondary(), BLACK);
            M5Cardputer.Display.drawString("DIGITE CIDADE E ESTADO", 17, 40);
            String visible = draft_.length() > 30
                ? draft_.substring(draft_.length() - 30) : draft_;
            M5Cardputer.Display.setTextColor(WHITE, BLACK);
            M5Cardputer.Display.drawString(visible + "_", 17, 60);
            M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
            M5Cardputer.Display.drawString("Ex.: Campinas, SP", 17, 77);
            M5Cardputer.Display.setTextColor(theme.accent(), BLACK);
            M5Cardputer.Display.drawString("ENTER salva   TAB cancela", 12, 117);
            return;
        }

        const uint8_t itemCount = CITY_COUNT + 1;
        const uint8_t first = selected_ > 2
            ? min(static_cast<uint8_t>(selected_ - 2),
                  static_cast<uint8_t>(itemCount - 5)) : 0;
        for (uint8_t row = 0; row < 5 && first + row < itemCount; ++row) {
            const uint8_t index = first + row;
            const int y = 27 + row * 17;
            const bool selected = index == selected_;
            const uint16_t background = selected ? theme.accent() : theme.panel();
            M5Cardputer.Display.fillRoundRect(8, y, 224, 15, 5, background);
            if (!selected)
                M5Cardputer.Display.drawRoundRect(8, y, 224, 15, 5, 0x2945);
            M5Cardputer.Display.setTextColor(selected ? BLACK : WHITE, background);
            M5Cardputer.Display.drawString(cityLabel(index), 16, y + 4);
            if (index == cityIndex(city_)) {
                M5Cardputer.Display.setTextColor(selected ? BLACK : theme.accent(), background);
                M5Cardputer.Display.drawRightString("ATUAL", 222, y + 4);
            } else if (selected) {
                M5Cardputer.Display.setTextColor(BLACK, background);
                M5Cardputer.Display.drawRightString("ENTER", 222, y + 4);
            }
        }
        M5Cardputer.Display.setTextColor(theme.accent(), BLACK);
        M5Cardputer.Display.drawString(";/.: mover   ENTER escolher   E digitar", 12, 117);
    }

    bool handle(const Keyboard_Class::KeysState& keys,
                bool keyUp, bool keyDown) {
        if (editing_) {
            if (keys.tab || has(keys, '`')) {
                editing_ = false;
                return true;
            }
            if (keys.enter) {
                if (draft_.length()) {
                    city_ = draft_;
                    preferences_.putString("weather_city", city_);
                    selected_ = CUSTOM_CITY;
                }
                editing_ = false;
                return true;
            }
            if (keys.del && draft_.length()) draft_.remove(draft_.length() - 1);
            for (char c : keys.word) {
                if (c >= 32 && c <= 126 && draft_.length() < 40) draft_ += c;
            }
            return true;
        }

        if (keyUp || has(keys, ';')) {
            selected_ = selected_ ? selected_ - 1 : CITY_COUNT;
            return true;
        }
        if (keyDown || has(keys, '.')) {
            selected_ = (selected_ + 1) % (CITY_COUNT + 1);
            return true;
        }
        if (has(keys, 'e')) {
            draft_ = city_;
            editing_ = true;
            return true;
        }
        if (keys.enter) {
            if (selected_ == CUSTOM_CITY) {
                draft_ = city_;
                editing_ = true;
            } else {
                city_ = cities()[selected_];
                preferences_.putString("weather_city", city_);
            }
            return true;
        }
        return false;
    }

    bool editing() const { return editing_; }
    const String& city() const { return city_; }

private:
    Preferences preferences_;
    String city_;
    String draft_;
    bool editing_;
    uint8_t selected_;

    static const char* const* cities() {
        static const char* const options[CITY_COUNT] = {
            "Sao Paulo, SP", "Rio de Janeiro, RJ", "Brasilia, DF",
            "Curitiba, PR", "Belo Horizonte, MG", "Porto Alegre, RS",
            "Salvador, BA", "Recife, PE", "Fortaleza, CE", "Manaus, AM"
        };
        return options;
    }

    static const char* cityLabel(uint8_t index) {
        return index < CITY_COUNT ? cities()[index] : "Cidade personalizada...";
    }

    static uint8_t cityIndex(const String& city) {
        for (uint8_t i = 0; i < CITY_COUNT; ++i) {
            if (city.equalsIgnoreCase(cities()[i])) return i;
        }
        return CUSTOM_CITY;
    }

    static bool has(const Keyboard_Class::KeysState& keys, char wanted) {
        for (char c : keys.word) {
            if (c == wanted || c == wanted - ('a' - 'A')) return true;
        }
        return false;
    }
};

#endif
