#ifndef MADBIT_TV_REMOTE_H
#define MADBIT_TV_REMOTE_H

#include <Arduino.h>
#include <M5Cardputer.h>
#include <IRsend.h>
#include "UiTheme.h"

class TvRemote {
public:
    enum Brand : uint8_t { SAMSUNG, LG, SONY, PHILIPS, PANASONIC, BRAND_COUNT };
    enum Button : uint8_t { POWER, VOL_UP, VOL_DOWN, MUTE, SOURCE, BUTTON_COUNT };
    TvRemote() : brand_(0), button_(0), ready_(false), sent_(false), sentAt_(0), sender_(44) {}
    void begin() { sender_.begin(); ready_ = true; }
    void draw(const UiTheme& theme) const {
        theme.frame("TV REMOTE / IR");
        static const char* brands[] = {"SAMSUNG", "LG", "SONY", "PHILIPS", "PANASONIC"};
        static const char* buttons[] = {"POWER", "VOL +", "VOL -", "MUTE", "INPUT"};
        M5Cardputer.Display.setTextColor(WHITE, theme.panel());
        M5Cardputer.Display.drawString("MARCA", 16, 34);
        M5Cardputer.Display.fillRoundRect(70, 29, 150, 20, 4, 0x2128);
        M5Cardputer.Display.setTextColor(theme.accent(), 0x2128);
        M5Cardputer.Display.drawString(brands[brand_], 80, 35);
        M5Cardputer.Display.setTextColor(WHITE, theme.panel());
        M5Cardputer.Display.drawString("COMANDO", 16, 60);
        for (uint8_t i = 0; i < BUTTON_COUNT; ++i) {
            const int x = 16 + (i % 3) * 72;
            const int y = 78 + (i / 3) * 22;
            const bool selected = i == button_;
            M5Cardputer.Display.fillRoundRect(x, y, 64, 18, 4,
                selected ? theme.accent() : 0x2128);
            M5Cardputer.Display.setTextColor(selected ? BLACK : WHITE,
                selected ? theme.accent() : 0x2128);
            M5Cardputer.Display.drawCenterString(buttons[i], x + 32, y + 5);
        }
        M5Cardputer.Display.setTextColor(sent_ ? theme.accent() : theme.secondary(), theme.panel());
        M5Cardputer.Display.drawRightString(sent_ ? "SINAL ENVIADO" : "IR pronto", 225, 108);
        M5Cardputer.Display.setTextColor(theme.accent(), BLACK);
        M5Cardputer.Display.drawString(";/.: marca ,/ comando ENTER: enviar `: sair", 10, 121);
    }
    bool handle(const Keyboard_Class::KeysState& keys, bool up, bool down,
                bool left, bool right, bool enter, uint32_t now) {
        if (up || has(keys, ';')) { brand_ = (brand_ + BRAND_COUNT - 1) % BRAND_COUNT; return true; }
        if (down || has(keys, '.')) { brand_ = (brand_ + 1) % BRAND_COUNT; return true; }
        if (left || has(keys, ',')) { button_ = (button_ + BUTTON_COUNT - 1) % BUTTON_COUNT; return true; }
        if (right || has(keys, '/')) { button_ = (button_ + 1) % BUTTON_COUNT; return true; }
        if (enter || keys.enter) { send(); sent_ = true; sentAt_ = now; return true; }
        if (sent_ && now - sentAt_ > 900) { sent_ = false; return true; }
        return false;
    }
private:
    uint8_t brand_, button_;
    bool ready_, sent_;
    uint32_t sentAt_;
    IRsend sender_;
    void send() {
        if (!ready_) begin();
        // Códigos usuais de protocolo para funções básicas; alguns modelos
        // podem exigir códigos específicos do fabricante.
        if (brand_ == SONY) {
            static const uint8_t commands[] = {0x15, 0x12, 0x13, 0x14, 0x25};
            sender_.sendSony((0x01 << 7) | commands[button_], 12);
            return;
        }
        if (brand_ == PHILIPS) {
            static const uint8_t commands[] = {0x0C, 0x10, 0x11, 0x0D, 0x38};
            sender_.sendRC5((0x00 << 6) | commands[button_], 12);
            return;
        }
        if (brand_ == PANASONIC) {
            static const uint32_t commands[] = {0x3D, 0x1D, 0x1E, 0x3C, 0x0B};
            sender_.sendPanasonic(0x4004, commands[button_]);
            return;
        }
        if (brand_ == LG) {
            // Códigos NEC de 32 bits usados por muitos controles LG.
            static const uint32_t commands[] = {
                0x20DF10EF, 0x20DF40BF, 0x20DFC03F, 0x20DF906F, 0x20DFD02F
            };
            sender_.sendNEC(commands[button_], 32);
            return;
        }
        static const uint32_t samsung[] = {0x02, 0x07, 0x0B, 0x0F, 0x01};
        sender_.sendSAMSUNG((0x07 << 8) | samsung[button_], 32);
    }
    static bool has(const Keyboard_Class::KeysState& keys, char wanted) {
        for (char c : keys.word) if (c == wanted) return true;
        return false;
    }
};

#endif
