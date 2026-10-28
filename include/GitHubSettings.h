#ifndef MADBIT_GITHUB_SETTINGS_H
#define MADBIT_GITHUB_SETTINGS_H

#include <Arduino.h>
#include <M5Cardputer.h>
#include <Preferences.h>

class GitHubSettings {
public:
    GitHubSettings()
        : selected_(1), enabled_(true), notificationsEnabled_(true),
          xpEnabled_(true), intervalMinutes_(10), tokenRevision_(0) {}

    void begin() {
        preferences_.begin("madbit", false);
        // Remove tokens saved by older firmware; the token is supplied by the
        // local build configuration and is never persisted in Preferences.
        if (preferences_.isKey("gh_token")) preferences_.remove("gh_token");
        enabled_ = preferences_.getBool("gh_enabled", true);
        notificationsEnabled_ = preferences_.getBool("gh_notices", true);
        xpEnabled_ = preferences_.getBool("gh_xp", true);
        intervalMinutes_ = preferences_.getUChar("gh_interval", 10);
        if (intervalMinutes_ < 5 || intervalMinutes_ > 60) {
            intervalMinutes_ = 10;
            preferences_.putUChar("gh_interval", intervalMinutes_);
        }
    }

    void setTokenFromBuildConfig(const String& token) {
        token_ = token;
        const uint32_t fingerprint = tokenFingerprint(token_);
        if (preferences_.getUInt("gh_token_fp", 0) != fingerprint) {
            clearActivityCursors();
            preferences_.putUInt("gh_token_fp", fingerprint);
            ++tokenRevision_;
        }
    }

    void draw(const String& syncStatus) const {
        drawFrame("GITHUB / PROJETOS");
        M5Cardputer.Display.setTextColor(WHITE, BLACK);

        drawRow(0, String("Token: ") +
                     (token_.length() ? "configurado" : "ausente"));
        drawRow(1, String("Monitor: ") + (enabled_ ? "ligado" : "desligado"));
        drawRow(2, "Intervalo: " + String(intervalMinutes_) + " min");
        drawRow(3, String("Avisos filtrados: ") +
                     (notificationsEnabled_ ? "sim" : "nao"));
        drawRow(4, String("XP de projeto: ") + (xpEnabled_ ? "sim" : "nao"));

        M5Cardputer.Display.setTextColor(DARKGREY, BLACK);
        String visibleStatus = syncStatus.length() > 31
            ? syncStatus.substring(0, 28) + "..." : syncStatus;
        M5Cardputer.Display.drawString(visibleStatus, 16, 103);
        M5Cardputer.Display.setTextColor(GREEN, BLACK);
        M5Cardputer.Display.drawString(";/.: mover  ,/.: intervalo", 12, 119);
    }

    bool handle(const Keyboard_Class::KeysState& keys,
                bool keyUp, bool keyDown, bool keyLeft, bool keyRight) {
        if (keyUp || has(keys, ';')) {
            selected_ = selected_ <= 1 ? 4 : selected_ - 1;
            return true;
        }
        if (keyDown || has(keys, '.')) {
            selected_ = selected_ >= 4 ? 1 : selected_ + 1;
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

        if (selected_ == 1) {
            enabled_ = !enabled_;
            preferences_.putBool("gh_enabled", enabled_);
        } else if (selected_ == 3) {
            notificationsEnabled_ = !notificationsEnabled_;
            preferences_.putBool("gh_notices", notificationsEnabled_);
        } else if (selected_ == 4) {
            xpEnabled_ = !xpEnabled_;
            preferences_.putBool("gh_xp", xpEnabled_);
        }
        return true;
    }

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
    uint8_t selected_;
    bool enabled_;
    bool notificationsEnabled_;
    bool xpEnabled_;
    uint8_t intervalMinutes_;
    uint32_t tokenRevision_;

    static uint32_t tokenFingerprint(const String& token) {
        if (!token.length()) return 0;
        uint32_t hash = 2166136261UL;
        for (size_t i = 0; i < token.length(); ++i) {
            hash ^= static_cast<uint8_t>(token[i]);
            hash *= 16777619UL;
        }
        return hash;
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

    static void drawFrame(const char* title) {
        M5Cardputer.Display.fillScreen(BLACK);
        M5Cardputer.Display.drawRect(2, 2, 236, 131, WHITE);
        M5Cardputer.Display.setTextSize(1);
        M5Cardputer.Display.setTextColor(YELLOW, BLACK);
        M5Cardputer.Display.drawString(title, 12, 9);
        M5Cardputer.Display.drawFastHLine(10, 21, 220, DARKGREY);
    }

    void drawRow(uint8_t row, const String& label) const {
        const int y = 29 + row * 14;
        const bool selected = selected_ == row;
        if (selected) {
            M5Cardputer.Display.drawRoundRect(10, y - 1, 220, 13, 3, YELLOW);
        }
        M5Cardputer.Display.setTextColor(selected ? YELLOW : WHITE, BLACK);
        M5Cardputer.Display.drawString(selected ? ">" : " ", 15, y);
        M5Cardputer.Display.drawString(label, 29, y);
    }
};

#endif
