#ifndef MADBIT_GITHUB_SETTINGS_H
#define MADBIT_GITHUB_SETTINGS_H

#include <Arduino.h>
#include <M5Cardputer.h>
#include <Preferences.h>

class GitHubSettings {
public:
    GitHubSettings()
        : selected_(0), enabled_(true), notificationsEnabled_(true),
          xpEnabled_(true), intervalMinutes_(10), editingToken_(false),
          tokenRevision_(0) {}

    void begin() {
        preferences_.begin("madbit", false);
        token_ = preferences_.getString("gh_token", "");
        enabled_ = preferences_.getBool("gh_enabled", true);
        notificationsEnabled_ = preferences_.getBool("gh_notices", true);
        xpEnabled_ = preferences_.getBool("gh_xp", true);
        intervalMinutes_ = preferences_.getUChar("gh_interval", 10);
        if (intervalMinutes_ < 5 || intervalMinutes_ > 60) {
            intervalMinutes_ = 10;
            preferences_.putUChar("gh_interval", intervalMinutes_);
        }
    }

    void draw(const String& syncStatus) const {
        drawFrame(editingToken_ ? "TOKEN GITHUB" : "GITHUB / PROJETOS");
        M5Cardputer.Display.setTextColor(WHITE, BLACK);

        if (editingToken_) {
            M5Cardputer.Display.drawString(
                "Digite o fine-grained PAT (oculto)", 16, 37);
            M5Cardputer.Display.drawString(
                "Tamanho: " + String(tokenDraft_.length()), 16, 58);
            M5Cardputer.Display.setTextColor(GREEN, BLACK);
            M5Cardputer.Display.drawString("ENTER salva  TAB cancela", 12, 99);
            M5Cardputer.Display.drawString("BACKSPACE apaga", 12, 113);
            return;
        }

        drawRow(0, token_.length() ? "Token: configurado" : "Token: definir");
        drawRow(1, String("Monitor: ") + (enabled_ ? "ligado" : "desligado"));
        drawRow(2, "Intervalo: " + String(intervalMinutes_) + " min");
        drawRow(3, String("Avisos filtrados: ") +
                     (notificationsEnabled_ ? "sim" : "nao"));
        drawRow(4, String("XP de projeto: ") + (xpEnabled_ ? "sim" : "nao"));
        drawRow(5, token_.length() ? "Apagar token" : "Sem token salvo");

        M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
        String visibleStatus = syncStatus.length() > 31
            ? syncStatus.substring(0, 28) + "..." : syncStatus;
        M5Cardputer.Display.drawString(visibleStatus, 16, 103);
        M5Cardputer.Display.setTextColor(GREEN, BLACK);
        M5Cardputer.Display.drawString(";/.: mover  ENTER  ,/.: ajustar", 12, 119);
    }

    bool handle(const Keyboard_Class::KeysState& keys,
                bool keyUp, bool keyDown, bool keyLeft, bool keyRight) {
        if (editingToken_) return handleToken(keys);

        if (keyUp || has(keys, ';')) {
            selected_ = selected_ ? selected_ - 1 : 5;
            return true;
        }
        if (keyDown || has(keys, '.')) {
            selected_ = (selected_ + 1) % 6;
            return true;
        }
        if (selected_ == 2 && (keyLeft || has(keys, ',')) &&
            intervalMinutes_ > 5) {
            --intervalMinutes_;
            preferences_.putUChar("gh_interval", intervalMinutes_);
            return true;
        }
        if (selected_ == 2 && (keyRight || has(keys, '/')) &&
            intervalMinutes_ < 60) {
            ++intervalMinutes_;
            preferences_.putUChar("gh_interval", intervalMinutes_);
            return true;
        }
        if (!keys.enter) return false;

        if (selected_ == 0) {
            tokenDraft_ = "";
            editingToken_ = true;
        } else if (selected_ == 1) {
            enabled_ = !enabled_;
            preferences_.putBool("gh_enabled", enabled_);
        } else if (selected_ == 3) {
            notificationsEnabled_ = !notificationsEnabled_;
            preferences_.putBool("gh_notices", notificationsEnabled_);
        } else if (selected_ == 4) {
            xpEnabled_ = !xpEnabled_;
            preferences_.putBool("gh_xp", xpEnabled_);
        } else if (selected_ == 5 && token_.length()) {
            token_ = "";
            preferences_.remove("gh_token");
            clearActivityCursors();
            ++tokenRevision_;
        }
        return true;
    }

    bool editing() const { return editingToken_; }
    bool enabled() const { return enabled_; }
    bool notificationsEnabled() const { return notificationsEnabled_; }
    bool xpEnabled() const { return xpEnabled_; }
    bool configured() const { return token_.length() > 0; }
    uint8_t intervalMinutes() const { return intervalMinutes_; }
    const String& token() const { return token_; }
    uint32_t tokenRevision() const { return tokenRevision_; }

private:
    Preferences preferences_;
    String token_;
    String tokenDraft_;
    uint8_t selected_;
    bool enabled_;
    bool notificationsEnabled_;
    bool xpEnabled_;
    uint8_t intervalMinutes_;
    bool editingToken_;
    uint32_t tokenRevision_;

    static void drawFrame(const char* title) {
        M5Cardputer.Display.fillScreen(BLACK);
        M5Cardputer.Display.drawRect(2, 2, 236, 131, WHITE);
        M5Cardputer.Display.setTextSize(1);
        M5Cardputer.Display.setTextColor(YELLOW, BLACK);
        M5Cardputer.Display.drawString(title, 12, 9);
        M5Cardputer.Display.drawFastHLine(10, 21, 220, DARKGREY);
    }

    void drawRow(uint8_t row, const String& label) const {
        const int y = 29 + row * 12;
        const bool selected = selected_ == row;
        if (selected) {
            M5Cardputer.Display.drawRoundRect(10, y - 1, 220, 12, 3, YELLOW);
        }
        M5Cardputer.Display.setTextColor(selected ? YELLOW : WHITE, BLACK);
        M5Cardputer.Display.drawString(selected ? ">" : " ", 15, y);
        M5Cardputer.Display.drawString(label, 29, y);
    }

    bool handleToken(const Keyboard_Class::KeysState& keys) {
        if (keys.tab || has(keys, '`')) {
            tokenDraft_ = "";
            editingToken_ = false;
            return true;
        }
        if (keys.enter) {
            if (tokenDraft_.length()) {
                token_ = tokenDraft_;
                preferences_.putString("gh_token", token_);
                clearActivityCursors();
                ++tokenRevision_;
            }
            tokenDraft_ = "";
            editingToken_ = false;
            return true;
        }
        if (keys.del && tokenDraft_.length()) {
            tokenDraft_.remove(tokenDraft_.length() - 1);
        }
        for (char c : keys.word) {
            if (c >= 33 && c <= 126 && tokenDraft_.length() < 200) {
                tokenDraft_ += c;
            }
        }
        return true;
    }

    void clearActivityCursors() {
        preferences_.remove("gh_events_id");
        preferences_.remove("gh_recv_id");
        preferences_.remove("gh_events_base");
        preferences_.remove("gh_recv_base");
    }

    static bool has(const Keyboard_Class::KeysState& keys, char wanted) {
        for (char c : keys.word) {
            if (c == wanted ||
                (wanted >= 'a' && wanted <= 'z' &&
                 c == wanted - ('a' - 'A'))) {
                return true;
            }
        }
        return false;
    }
};

#endif
