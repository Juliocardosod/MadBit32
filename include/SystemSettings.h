#ifndef MADBIT_SYSTEM_SETTINGS_H
#define MADBIT_SYSTEM_SETTINGS_H

#include <Arduino.h>
#include <M5Cardputer.h>
#include <Preferences.h>
#include "BuddyStatsStorage.h"

class SystemSettings {
public:
    enum { BUDDY_COLOR_COUNT = 9 };

    SystemSettings() : selected_(0), brightness_(128), notificationVolume_(55),
                       buddyColorIndex_(0), buddyFilled_(true), storage_(nullptr),
                       pendingSdSave_(false), lastSdSaveAttempt_(0) {}

    void begin(BuddyStatsStorage& storage) {
        storage_ = &storage;
        if (!preferences_.begin("madbit", false)) {
            log_e("Configurações: falha ao abrir preferências NVS");
        }
        brightness_ = preferences_.getUChar("screen_bright", 128);
        if (brightness_ < 32) brightness_ = 128;
        notificationVolume_ = preferences_.getUChar("notify_vol", 55);
        if (notificationVolume_ > 100) notificationVolume_ = 55;
        const bool hasNvsBuddySettings =
            preferences_.isKey("buddy_color") &&
            preferences_.isKey("buddy_fill");
        BuddySettingsSnapshot cardSettings = {};
        const bool hasCardBuddySettings =
            storage_->loadSettings(cardSettings);
        if (hasNvsBuddySettings) {
            buddyColorIndex_ = preferences_.getUChar("buddy_color", 0);
            buddyFilled_ = preferences_.getBool("buddy_fill", true);
        } else if (hasCardBuddySettings) {
            buddyColorIndex_ = cardSettings.colorIndex;
            buddyFilled_ = cardSettings.filled;
            saveBuddySettingsToNvs();
        } else {
            buddyColorIndex_ = preferences_.getUChar("buddy_color", 0);
            buddyFilled_ = preferences_.getBool("buddy_fill", true);
        }
        if (buddyColorIndex_ >= BUDDY_COLOR_COUNT) buddyColorIndex_ = 0;
        M5Cardputer.Display.setBrightness(brightness_);
        saveBuddySettingsToSd();
    }

    void retryPendingSdSave(uint32_t now) {
        if (!pendingSdSave_ ||
            now - lastSdSaveAttempt_ < 30000UL) {
            return;
        }
        saveBuddySettingsToSd();
    }

    void draw() const {
        M5Cardputer.Display.fillScreen(BLACK);
        M5Cardputer.Display.drawRect(2, 2, 236, 131, WHITE);
        M5Cardputer.Display.setTextSize(1);
        M5Cardputer.Display.setTextColor(YELLOW, BLACK);
        M5Cardputer.Display.drawString("SISTEMA", 12, 9);
        M5Cardputer.Display.drawFastHLine(10, 21, 220, DARKGREY);
        drawRow(0, "Brilho tela: " + String(brightness_) + "/255");
        drawRow(1, "Volume notificacoes: " +
                   String(notificationVolume_) + "%");
        drawRow(2, "Cor do Buddy: " + String(buddyColorName()));
        drawRow(3, String("Face Buddy: ") +
                   (buddyFilled_ ? "Preenchida" : "Contorno"));
        M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
        M5Cardputer.Display.drawString("Cor no corpo; detalhes pretos", 12, 98);
        M5Cardputer.Display.setTextColor(GREEN, BLACK);
        M5Cardputer.Display.drawString(";/.: mover ,/: ajustar  `: voltar", 12, 120);
    }

    bool handle(const Keyboard_Class::KeysState& keys,
                bool keyUp, bool keyDown, bool keyLeft, bool keyRight) {
        if (keyUp || has(keys, ';')) {
            selected_ = selected_ ? selected_ - 1 : 3;
            return true;
        }
        if (keyDown || has(keys, '.')) {
            selected_ = (selected_ + 1) % 4;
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
        if (selected_ == 2 && (keyLeft || has(keys, ','))) {
            buddyColorIndex_ = buddyColorIndex_
                ? buddyColorIndex_ - 1 : BUDDY_COLOR_COUNT - 1;
            persistBuddySettings();
            return true;
        }
        if (selected_ == 2 && (keyRight || has(keys, '/'))) {
            buddyColorIndex_ = (buddyColorIndex_ + 1) % BUDDY_COLOR_COUNT;
            persistBuddySettings();
            return true;
        }
        if (selected_ == 3 &&
            (keyLeft || keyRight || has(keys, ',') || has(keys, '/'))) {
            buddyFilled_ = !buddyFilled_;
            persistBuddySettings();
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
    bool buddyFilled() const { return buddyFilled_; }
    uint16_t buddyColor() const {
        return buddyColors()[validBuddyColorIndex()].color;
    }

private:
    Preferences preferences_;
    uint8_t selected_;
    uint8_t brightness_;
    uint8_t notificationVolume_;
    uint8_t buddyColorIndex_;
    bool buddyFilled_;
    BuddyStatsStorage* storage_;
    bool pendingSdSave_;
    uint32_t lastSdSaveAttempt_;

    void persistBuddySettings() {
        saveBuddySettingsToNvs();
        saveBuddySettingsToSd();
    }

    void saveBuddySettingsToNvs() {
        const size_t colorBytes =
            preferences_.putUChar("buddy_color", buddyColorIndex_);
        const size_t fillBytes =
            preferences_.putBool("buddy_fill", buddyFilled_);
        if (colorBytes != sizeof(buddyColorIndex_) ||
            fillBytes != sizeof(uint8_t)) {
            log_e("Configurações: falha ao gravar cor/face na NVS");
        }
    }

    void saveBuddySettingsToSd() {
        if (storage_ == nullptr) return;
        lastSdSaveAttempt_ = millis();
        const BuddySettingsSnapshot settings = {
            buddyColorIndex_, buddyFilled_
        };
        pendingSdSave_ = !storage_->saveSettings(settings);
    }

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
