#ifndef MADBIT_SYSTEM_SETTINGS_H
#define MADBIT_SYSTEM_SETTINGS_H

#include <Arduino.h>
#include <M5Cardputer.h>
#include <Preferences.h>

class SystemSettings {
public:
    SystemSettings() : selected_(0), brightness_(128), notificationVolume_(55) {}

    void begin() {
        preferences_.begin("madbit", false);
        brightness_ = preferences_.getUChar("screen_bright", 128);
        if (brightness_ < 32) brightness_ = 128;
        notificationVolume_ = preferences_.getUChar("notify_vol", 55);
        if (notificationVolume_ > 100) notificationVolume_ = 55;
        M5Cardputer.Display.setBrightness(brightness_);
    }

    void draw() const {
        M5Cardputer.Display.fillScreen(BLACK);
        M5Cardputer.Display.drawRect(2, 2, 236, 131, WHITE);
        M5Cardputer.Display.setTextSize(1);
        M5Cardputer.Display.setTextColor(YELLOW, BLACK);
        M5Cardputer.Display.drawString("SISTEMA", 12, 9);
        M5Cardputer.Display.drawFastHLine(10, 21, 220, DARKGREY);
        drawRow(0, "Brilho: " + String(brightness_) + "/255");
        drawRow(1, "Volume notificacoes: " +
                   String(notificationVolume_) + "%");
        M5Cardputer.Display.setTextColor(GREEN, BLACK);
        M5Cardputer.Display.drawString(";/.: mover ,/: ajustar  `: voltar", 12, 117);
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
        if (selected_ == 0 && (keyLeft || has(keys, ',')) && brightness_ > 32) {
            brightness_ = brightness_ > 64 ? brightness_ - 32 : 32;
            preferences_.putUChar("screen_bright", brightness_);
            M5Cardputer.Display.setBrightness(brightness_);
            return true;
        }
        if (selected_ == 0 && (keyRight || has(keys, '/')) && brightness_ < 255) {
            brightness_ = brightness_ < 223 ? brightness_ + 32 : 255;
            preferences_.putUChar("screen_bright", brightness_);
            M5Cardputer.Display.setBrightness(brightness_);
            return true;
        }
        if (selected_ == 1 && (keyLeft || has(keys, ',')) &&
            notificationVolume_ >= 5) {
            notificationVolume_ -= 5;
            preferences_.putUChar("notify_vol", notificationVolume_);
            return true;
        }
        if (selected_ == 1 && (keyRight || has(keys, '/')) &&
            notificationVolume_ <= 95) {
            notificationVolume_ += 5;
            preferences_.putUChar("notify_vol", notificationVolume_);
            return true;
        }
        return false;
    }

    uint8_t brightness() const { return brightness_; }
    uint8_t notificationVolume() const { return notificationVolume_; }

private:
    Preferences preferences_;
    uint8_t selected_;
    uint8_t brightness_;
    uint8_t notificationVolume_;

    static bool has(const Keyboard_Class::KeysState& keys, char wanted) {
        for (char c : keys.word) {
            if (c == wanted || c == wanted - ('a' - 'A')) return true;
        }
        return false;
    }

    void drawRow(uint8_t row, const String& label) const {
        const int y = 48 + row * 28;
        const bool selected = selected_ == row;
        if (selected) {
            M5Cardputer.Display.drawRoundRect(10, y - 3, 220, 20, 3, YELLOW);
        }
        M5Cardputer.Display.setTextColor(selected ? YELLOW : WHITE, BLACK);
        M5Cardputer.Display.drawString(selected ? ">" : " ", 16, y);
        M5Cardputer.Display.drawString(label, 32, y);
    }
};

#endif