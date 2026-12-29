#ifndef MADBIT_UI_THEME_H
#define MADBIT_UI_THEME_H

#include <Arduino.h>
#include <M5Cardputer.h>
#include <Preferences.h>

class UiTheme {
public:
    enum Palette : uint8_t { ROCK, CYBER, EMBER, FOREST, PALETTE_COUNT };
    UiTheme() : selected_(0) {}
    bool begin() {
        if (!prefs_.begin("madbit", false)) return false;
        selected_ = prefs_.getUChar("ui_theme", 0);
        if (selected_ >= PALETTE_COUNT) selected_ = 0;
        return true;
    }
    void next(int direction) { next(direction, prefs_); }
    void begin(Preferences& prefs) {
        selected_ = prefs.getUChar("ui_theme", 0);
        if (selected_ >= PALETTE_COUNT) selected_ = 0;
    }
    void set(Palette palette, Preferences& prefs) {
        selected_ = static_cast<uint8_t>(palette) % PALETTE_COUNT;
        prefs.putUChar("ui_theme", selected_);
    }
    void next(int direction, Preferences& prefs) {
        selected_ = (selected_ + PALETTE_COUNT + (direction < 0 ? -1 : 1)) % PALETTE_COUNT;
        prefs.putUChar("ui_theme", selected_);
    }
    Palette palette() const { return static_cast<Palette>(selected_); }
    const char* name() const {
        static const char* names[] = {"Rock / Verde", "Cyber / Ciano", "Ember / Laranja", "Forest / Lima"};
        return names[selected_ < PALETTE_COUNT ? selected_ : 0];
    }
    uint16_t accent() const {
        switch (palette()) {
            case CYBER: return color565(0, 220, 255);
            case EMBER: return color565(255, 112, 42);
            case FOREST: return color565(150, 230, 75);
            default: return color565(78, 235, 145);
        }
    }
    uint16_t secondary() const {
        switch (palette()) {
            case CYBER: return color565(176, 112, 255);
            case EMBER: return color565(255, 194, 74);
            case FOREST: return color565(65, 205, 150);
            default: return color565(244, 82, 100);
        }
    }
    uint16_t panel() const { return color565(16, 19, 25); }
    void frame(const char* title) const {
        M5Cardputer.Display.fillScreen(BLACK);
        M5Cardputer.Display.fillRect(0, 0, 240, 135, BLACK);
        M5Cardputer.Display.setTextSize(1);
        M5Cardputer.Display.setTextColor(accent(), BLACK);
        M5Cardputer.Display.fillRoundRect(8, 7, 3, 10, 1, accent());
        M5Cardputer.Display.drawString(title, 17, 8);
        M5Cardputer.Display.drawFastHLine(8, 22, 224, color565(38, 43, 53));
    }
    static uint16_t color565(uint8_t r, uint8_t g, uint8_t b) {
        return static_cast<uint16_t>(((r & 0xF8U) << 8) | ((g & 0xFCU) << 3) | (b >> 3));
    }
private:
    uint8_t selected_;
    Preferences prefs_;
};

#endif
