#ifndef MADBIT_SYSTEM_SETTINGS_H
#define MADBIT_SYSTEM_SETTINGS_H

#include <Arduino.h>
#include <M5Cardputer.h>
#include <Preferences.h>

class SystemSettings {
public:
    enum { BUDDY_COLOR_COUNT = 9 };

    SystemSettings() : selected_(0), brightness_(128), notificationVolume_(55),
                       buddyColorIndex_(0), ledBrightnessPercent_(25),
                       statusLedEnabled_(true) {}

    void begin() {
        preferences_.begin("madbit", false);
        brightness_ = preferences_.getUChar("screen_bright", 128);
        if (brightness_ < 32) brightness_ = 128;
        notificationVolume_ = preferences_.getUChar("notify_vol", 55);
        if (notificationVolume_ > 100) notificationVolume_ = 55;
        buddyColorIndex_ = preferences_.getUChar("buddy_color", 0);
        if (buddyColorIndex_ >= BUDDY_COLOR_COUNT) buddyColorIndex_ = 0;
        ledBrightnessPercent_ = preferences_.getUChar("led_bright", 25);
        if (ledBrightnessPercent_ > 100) ledBrightnessPercent_ = 25;
        statusLedEnabled_ = preferences_.getBool("led_enabled", true);
        M5Cardputer.Display.setBrightness(brightness_);
    }

    void draw() const {
        M5Cardputer.Display.fillScreen(BLACK);
        M5Cardputer.Display.drawRect(2, 2, 236, 131, WHITE);
        M5Cardputer.Display.setTextSize(1);
        M5Cardputer.Display.setTextColor(YELLOW, BLACK);
        M5Cardputer.Display.drawString("SISTEMA", 12, 9);
        M5Cardputer.Display.drawFastHLine(10, 21, 220, DARKGREY);
        drawRow(0, "Brilho tela: " + String(brightness_) + "/255");
        drawRow(1, "Brilho LED: " + String(ledBrightnessPercent_) + "%");
        drawRow(2, "Volume notificacoes: " +
                   String(notificationVolume_) + "%");
        drawRow(3, "Cor do Buddy: " + String(buddyColorName()));
        drawRow(4, String("LED de status: ") +
                      (statusLedEnabled_ ? "Ligado" : "Desligado"));
        M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
        M5Cardputer.Display.drawString(
            "RGB pode falhar abaixo de 100%", 12, 108);
        M5Cardputer.Display.setTextColor(GREEN, BLACK);
        M5Cardputer.Display.drawString(";/.: mover ,/: ajustar  `: voltar", 12, 120);
    }

    bool handle(const Keyboard_Class::KeysState& keys,
                bool keyUp, bool keyDown, bool keyLeft, bool keyRight) {
        if (keyUp || has(keys, ';')) {
            selected_ = selected_ ? selected_ - 1 : 4;
            return true;
        }
        if (keyDown || has(keys, '.')) {
            selected_ = (selected_ + 1) % 5;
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
            ledBrightnessPercent_ >= 10) {
            ledBrightnessPercent_ -= 10;
            preferences_.putUChar("led_bright", ledBrightnessPercent_);
            return true;
        }
        if (selected_ == 1 && (keyRight || has(keys, '/')) &&
            ledBrightnessPercent_ <= 90) {
            ledBrightnessPercent_ += 10;
            preferences_.putUChar("led_bright", ledBrightnessPercent_);
            return true;
        }
        if (selected_ == 3 && (keyLeft || has(keys, ','))) {
            buddyColorIndex_ = buddyColorIndex_
                ? buddyColorIndex_ - 1 : BUDDY_COLOR_COUNT - 1;
            preferences_.putUChar("buddy_color", buddyColorIndex_);
            return true;
        }
        if (selected_ == 3 && (keyRight || has(keys, '/'))) {
            buddyColorIndex_ = (buddyColorIndex_ + 1) % BUDDY_COLOR_COUNT;
            preferences_.putUChar("buddy_color", buddyColorIndex_);
            return true;
        }
        if (selected_ == 4 &&
            (keyLeft || keyRight || has(keys, ',') || has(keys, '/'))) {
            statusLedEnabled_ = !statusLedEnabled_;
            preferences_.putBool("led_enabled", statusLedEnabled_);
            return true;
        }
        if (selected_ == 2 && (keyLeft || has(keys, ',')) &&
            notificationVolume_ >= 5) {
            notificationVolume_ -= 5;
            preferences_.putUChar("notify_vol", notificationVolume_);
            return true;
        }
        if (selected_ == 2 && (keyRight || has(keys, '/')) &&
            notificationVolume_ <= 95) {
            notificationVolume_ += 5;
            preferences_.putUChar("notify_vol", notificationVolume_);
            return true;
        }
        return false;
    }

    uint8_t brightness() const { return brightness_; }
    uint8_t ledBrightnessPercent() const {
        return statusLedEnabled_ ? ledBrightnessPercent_ : 0;
    }
    uint8_t notificationVolume() const { return notificationVolume_; }
    uint16_t buddyColor() const {
        return buddyColors()[validBuddyColorIndex()].color;
    }

private:
    Preferences preferences_;
    uint8_t selected_;
    uint8_t brightness_;
    uint8_t notificationVolume_;
    uint8_t buddyColorIndex_;
    uint8_t ledBrightnessPercent_;
    bool statusLedEnabled_;

    struct BuddyColorOption {
        const char* name;
        uint16_t color;
    };

    static uint16_t color565(uint8_t red, uint8_t green, uint8_t blue) {
        return static_cast<uint16_t>(((red & 0xF8U) << 8) |
                                     ((green & 0xFCU) << 3) |
                                     (blue >> 3));
    }

    static const BuddyColorOption* buddyColors() {
        static const BuddyColorOption colors[BUDDY_COLOR_COUNT] = {
            {"Verde", GREEN},
            {"Ciano", CYAN},
            {"Amarelo", YELLOW},
            {"Branco", WHITE},
            {"Azul", color565(30, 144, 255)},
            {"Roxo", color565(160, 64, 255)},
            {"Rosa", color565(255, 70, 180)},
            {"Laranja", color565(255, 128, 0)},
            {"Vermelho", color565(255, 48, 48)}
        };
        return colors;
    }

    uint8_t validBuddyColorIndex() const {
        return buddyColorIndex_ < BUDDY_COLOR_COUNT ? buddyColorIndex_ : 0;
    }

    const char* buddyColorName() const {
        return buddyColors()[validBuddyColorIndex()].name;
    }

    static bool has(const Keyboard_Class::KeysState& keys, char wanted) {
        for (char c : keys.word) {
            if (c == wanted || c == wanted - ('a' - 'A')) return true;
        }
        return false;
    }

    void drawRow(uint8_t row, const String& label) const {
        const int y = 28 + row * 16;
        const bool selected = selected_ == row;
        if (selected) {
            M5Cardputer.Display.drawRoundRect(10, y - 2, 220, 16, 3, YELLOW);
        }
        M5Cardputer.Display.setTextColor(selected ? YELLOW : WHITE, BLACK);
        M5Cardputer.Display.drawString(selected ? ">" : " ", 16, y);
        M5Cardputer.Display.drawString(label, 32, y);
    }
};

#endif
