#ifndef MADBIT_WIFI_SETTINGS_H
#define MADBIT_WIFI_SETTINGS_H

#include <Arduino.h>
#include <M5Cardputer.h>
#include <Preferences.h>
#include <WiFi.h>

class WifiSettings {
public:
    WifiSettings()
        : selected_(0), notificationVolume_(55), editing_(false), networkPicker_(false),
          passwordPrompt_(false), connecting_(false), scanning_(false), scanFailed_(false),
          selectedNetwork_(0), networkCount_(0), connectionStarted_(0),
          lastConnectionDraw_(0), noticeUntil_(0) {}

    void begin() {
        preferences_.begin("madbit", false);
        ssid_ = preferences_.getString("wifi_ssid", "");
        password_ = preferences_.getString("wifi_pass", "");
        city_ = preferences_.getString("weather_city", "São Paulo, SP");
        notificationVolume_ = preferences_.getUChar("notify_vol", 55);
        if (notificationVolume_ > 100) {
            notificationVolume_ = 55;
            preferences_.putUChar("notify_vol", notificationVolume_);
        }
        if (!city_.length()) {
            city_ = "São Paulo, SP";
            preferences_.putString("weather_city", city_);
        }
        WiFi.mode(WIFI_STA);
        WiFi.setAutoReconnect(true);
        // WiFi.begin inicia a conexao de forma assincrona; o loop continua livre.
        if (ssid_.length()) WiFi.begin(ssid_.c_str(), password_.c_str());
    }

    void draw(uint8_t brightness) const {
        M5Cardputer.Display.fillScreen(BLACK);
        M5Cardputer.Display.drawRect(2, 2, 236, 131, WHITE);
        M5Cardputer.Display.setTextSize(1);
        M5Cardputer.Display.setTextColor(YELLOW, BLACK);
        const char* title = scanning_ ? "BUSCANDO REDES WI-FI" :
                            connecting_ ? "CONECTANDO AO WI-FI" :
                            passwordPrompt_ ? "SENHA DA REDE" :
                            networkPicker_ ? "ESCOLHER REDE WI-FI" : "REDE WI-FI";
        M5Cardputer.Display.drawString(title, 12, 9);
        M5Cardputer.Display.drawFastHLine(10, 21, 220, DARKGREY);
        M5Cardputer.Display.setTextColor(WHITE, BLACK);

        if (scanning_) {
            String progress = "Procurando pontos de acesso";
            const uint8_t dots = (millis() / 350UL) % 4;
            for (uint8_t i = 0; i < dots; ++i) progress += '.';
            M5Cardputer.Display.drawCenterString(progress, 120, 57);
            M5Cardputer.Display.drawCenterString("Isso pode levar alguns segundos", 120, 77);
            M5Cardputer.Display.setTextColor(GREEN, BLACK);
            M5Cardputer.Display.drawCenterString("TAB cancela", 120, 117);
            return;
        }

        if (connecting_) {
            M5Cardputer.Display.drawCenterString(pendingSsid_, 120, 43);
            String progress = "Aguardando conexao";
            const uint8_t dots = (millis() / 350UL) % 4;
            for (uint8_t i = 0; i < dots; ++i) progress += '.';
            M5Cardputer.Display.drawCenterString(progress, 120, 64);
            M5Cardputer.Display.drawCenterString("Aguarde ate 20 segundos", 120, 84);
            return;
        }

        if (passwordPrompt_) {
            M5Cardputer.Display.drawString("Rede: " + pendingSsid_, 16, 34);
            String visible = passwordDraft_.length() > 33
                ? String("...") + passwordDraft_.substring(passwordDraft_.length() - 30)
                : passwordDraft_;
            M5Cardputer.Display.drawString(visible + "_", 16, 55);
            M5Cardputer.Display.setTextColor(GREEN, BLACK);
            M5Cardputer.Display.drawString("Senha visivel enquanto digita", 12, 117);
            M5Cardputer.Display.setTextColor(WHITE, BLACK);
            M5Cardputer.Display.drawString("ENTER conecta; BACKSPACE apaga", 12, 94);
            M5Cardputer.Display.drawString("TAB/backtick cancela", 12, 78);
            return;
        }

        if (networkPicker_) {
            if (networkCount_ <= 0) {
                M5Cardputer.Display.drawString(scanFailed_ ? "Falha ao buscar redes" :
                                               "Nenhuma rede encontrada", 16, 42);
                M5Cardputer.Display.setTextColor(GREEN, BLACK);
                M5Cardputer.Display.drawString("ENTER busca novamente", 12, 117);
            } else {
                const int first = selectedNetwork_ > 6 ? selectedNetwork_ - 6 : 0;
                for (int row = 0; row < 7 && first + row < networkCount_; ++row) {
                    const int index = first + row;
                    const bool selected = index == selectedNetwork_;
                    const int y = 29 + row * 12;
                    String name = WiFi.SSID(index);
                    if (!name.length()) name = "(rede oculta)";
                    if (name.length() > 23) name = name.substring(0, 20) + "...";
                    if (selected) {
                        M5Cardputer.Display.drawRoundRect(10, y - 1, 220, 11, 3, YELLOW);
                        M5Cardputer.Display.setTextColor(YELLOW, BLACK);
                    } else {
                        M5Cardputer.Display.setTextColor(WHITE, BLACK);
                    }
                    M5Cardputer.Display.drawString(selected ? ">" : " ", 15, y);
                    M5Cardputer.Display.drawString(name, 29, y);
                    if (WiFi.encryptionType(index) == WIFI_AUTH_OPEN) {
                        M5Cardputer.Display.drawRightString("aberta", 225, y);
                    }
                }
                M5Cardputer.Display.setTextColor(GREEN, BLACK);
                M5Cardputer.Display.drawString(";/.: escolhe  ENTER conecta", 12, 117);
            }
            M5Cardputer.Display.setTextColor(WHITE, BLACK);
            M5Cardputer.Display.drawString("TAB/backtick volta", 12, 128);
            return;
        }

        drawRow(0, "Buscar redes Wi-Fi");
        drawRow(1, "Rede salva: " + (ssid_.length() ? ssid_ : String("nenhuma")));
        String status = connectionLabel();
        if (noticeUntil_ && static_cast<int32_t>(noticeUntil_ - millis()) > 0) {
            status = connectionNotice_;
        }
        drawRow(2, "Status: " + status);
        drawRow(3, "Cidade: " + city_);
        char line[32];
        snprintf(line, sizeof(line), "Brilho: %u/255", brightness);
        drawRow(4, line);
        snprintf(line, sizeof(line), "Volume notificacoes: %u%%",
             notificationVolume_);
        drawRow(5, line);
        M5Cardputer.Display.setTextColor(GREEN, BLACK);
        M5Cardputer.Display.drawString(";/.: mover  ,/: volume  ENTER", 12, 117);
    }

    bool handle(const Keyboard_Class::KeysState& keys, uint8_t& brightness,
                bool keyUp, bool keyDown, bool keyLeft, bool keyRight) {
        if (scanning_) {
            return false;
        }
        if (connecting_) return false;
        if (passwordPrompt_) return handlePassword(keys);
        if (networkPicker_) return handleNetworkPicker(keys, keyUp, keyDown);
        if (editing_) return editCity(keys);

        if (keyUp || has(keys, ';')) {
            selected_ = selected_ ? selected_ - 1 : 5;
            return true;
        }
        if (keyDown || has(keys, '.')) {
            selected_ = (selected_ + 1) % 6;
            return true;
        }
        if (selected_ == 4 && (keyLeft || has(keys, ',')) && brightness > 32) {
            brightness = brightness > 64 ? brightness - 32 : 32;
            M5Cardputer.Display.setBrightness(brightness);
            return true;
        }
        if (selected_ == 4 && (keyRight || has(keys, '/')) && brightness < 255) {
            brightness = brightness < 223 ? brightness + 32 : 255;
            M5Cardputer.Display.setBrightness(brightness);
            return true;
        }
        if (selected_ == 5 && (keyLeft || has(keys, ',')) &&
            notificationVolume_ >= 5) {
            notificationVolume_ -= 5;
            preferences_.putUChar("notify_vol", notificationVolume_);
            return true;
        }
        if (selected_ == 5 && (keyRight || has(keys, '/')) &&
            notificationVolume_ <= 95) {
            notificationVolume_ += 5;
            preferences_.putUChar("notify_vol", notificationVolume_);
            return true;
        }
        if (!keys.enter) return false;
        if (selected_ == 0) scanNetworks();
        else if (selected_ == 3) {
            editing_ = true;
        } else if (selected_ == 1 && ssid_.length()) {
            startConnection(ssid_, password_);
        }
        return true;
    }

    bool editing() const {
        return editing_ || networkPicker_ || passwordPrompt_ || connecting_ || scanning_;
    }

    bool update() {
        const uint32_t now = millis();
        if (!connecting_) return false;
        const wl_status_t connection = WiFi.status();
        if (connection == WL_CONNECTED) {
            ssid_ = pendingSsid_;
            password_ = pendingPassword_;
            preferences_.putString("wifi_ssid", ssid_);
            preferences_.putString("wifi_pass", password_);
            finishConnection("Conectado a " + ssid_);
            return true;
        }
        if (connection == WL_CONNECT_FAILED || connection == WL_NO_SSID_AVAIL ||
            now - connectionStarted_ >= 20000UL) {
            const String reason = now - connectionStarted_ >= 20000UL
                ? String("Tempo esgotado") : String("Falha ao conectar");
            finishConnection(reason);
            return true;
        }
        if (now - lastConnectionDraw_ >= 350UL) {
            lastConnectionDraw_ = now;
            return true;
        }
        return false;
    }

    const String& city() const { return city_; }
    uint8_t notificationVolume() const { return notificationVolume_; }
    wl_status_t status() const { return WiFi.status(); }

private:
    Preferences preferences_;
    String ssid_;
    String password_;
    String city_;
    String passwordDraft_;
    String pendingSsid_;
    String pendingPassword_;
    String connectionNotice_;
    uint8_t selected_;
    uint8_t notificationVolume_;
    bool editing_;
    bool networkPicker_;
    bool passwordPrompt_;
    bool connecting_;
    bool scanning_;
    bool scanFailed_;
    int selectedNetwork_;
    int networkCount_;
    uint32_t connectionStarted_;
    uint32_t lastConnectionDraw_;
    uint32_t noticeUntil_;

    static bool has(const Keyboard_Class::KeysState& keys, char wanted) {
        for (char c : keys.word) {
            if (c == wanted || c == wanted - ('a' - 'A')) return true;
        }
        return false;
    }

    String connectionLabel() const {
        switch (WiFi.status()) {
            case WL_CONNECTED: return String("conectado");
            case WL_CONNECT_FAILED: return String("falha na senha");
            case WL_NO_SSID_AVAIL: return String("rede nao encontrada");
            case WL_IDLE_STATUS: return String("conectando");
            default: return ssid_.length() ? String("desconectado") : String("selecione uma rede");
        }
    }

    void drawRow(uint8_t row, const String& label) const {
        String visible = label.length() > 32
            ? label.substring(0, 29) + "..." : label;
        const int y = 28 + row * 14;
        if (selected_ == row) {
            M5Cardputer.Display.drawRoundRect(10, y - 2, 220, 14, 3, YELLOW);
            M5Cardputer.Display.setTextColor(YELLOW, BLACK);
            M5Cardputer.Display.drawString(">", 15, y);
        } else {
            M5Cardputer.Display.setTextColor(WHITE, BLACK);
        }
        M5Cardputer.Display.drawString(visible, 29, y);
    }

    void scanNetworks() {
        networkPicker_ = true;
        passwordPrompt_ = false;
        networkCount_ = 0;
        selectedNetwork_ = 0;
        scanFailed_ = false;
        scanning_ = true;
        M5Cardputer.Display.fillScreen(BLACK);
        M5Cardputer.Display.drawRect(2, 2, 236, 131, WHITE);
        M5Cardputer.Display.setTextColor(YELLOW, BLACK);
        M5Cardputer.Display.drawCenterString("BUSCANDO REDES WI-FI", 120, 42);
        M5Cardputer.Display.setTextColor(WHITE, BLACK);
        M5Cardputer.Display.drawCenterString("Aguarde alguns segundos", 120, 68);

        // O ESP32 pode falhar ao varrer enquanto esta associado ou tentando conectar.
        // Bruce tambem desconecta a STA antes da busca. As credenciais permanecem salvas.
        WiFi.setAutoReconnect(false);
        WiFi.disconnect(false, false);
        delay(100);
        WiFi.setScanTimeout(60000UL);
        WiFi.scanDelete();
        const int16_t result = WiFi.scanNetworks(false, true);
        scanning_ = false;
        scanFailed_ = result < 0;
        networkCount_ = result > 0 ? result : 0;
        WiFi.setAutoReconnect(true);
        if (ssid_.length()) WiFi.begin(ssid_.c_str(), password_.c_str());
    }

    bool handleNetworkPicker(const Keyboard_Class::KeysState& keys,
                             bool keyUp, bool keyDown) {
        if (keys.tab || has(keys, '`')) {
            networkPicker_ = false;
            return true;
        }
        if (networkCount_ <= 0) {
            if (keys.enter) scanNetworks();
            return true;
        }
        if (keyUp || has(keys, ';')) {
            selectedNetwork_ = selectedNetwork_ > 0 ? selectedNetwork_ - 1 : networkCount_ - 1;
        } else if (keyDown || has(keys, '.')) {
            selectedNetwork_ = (selectedNetwork_ + 1) % networkCount_;
        } else if (keys.enter) {
            pendingSsid_ = WiFi.SSID(selectedNetwork_);
            if (WiFi.encryptionType(selectedNetwork_) == WIFI_AUTH_OPEN) {
                pendingPassword_ = "";
                networkPicker_ = false;
                startConnection(pendingSsid_, pendingPassword_);
            } else {
                passwordDraft_ = "";
                passwordPrompt_ = true;
            }
        }
        return true;
    }

    bool handlePassword(const Keyboard_Class::KeysState& keys) {
        if (keys.tab || has(keys, '`')) {
            passwordPrompt_ = false;
            networkPicker_ = true;
            return true;
        }
        if (keys.enter) {
            pendingPassword_ = passwordDraft_;
            passwordPrompt_ = false;
            networkPicker_ = false;
            startConnection(pendingSsid_, pendingPassword_);
            return true;
        }
        if (keys.del && passwordDraft_.length()) {
            passwordDraft_.remove(passwordDraft_.length() - 1);
        }
        for (char c : keys.word) {
            if (c >= 32 && c <= 126 && passwordDraft_.length() < 63) {
                passwordDraft_ += c;
            }
        }
        return true;
    }

    void startConnection(const String& selectedSsid, const String& selectedPassword) {
        pendingSsid_ = selectedSsid;
        pendingPassword_ = selectedPassword;
        WiFi.disconnect(false, false);
        WiFi.begin(pendingSsid_.c_str(), pendingPassword_.c_str());
        WiFi.setAutoReconnect(true);
        connecting_ = true;
        connectionStarted_ = millis();
        lastConnectionDraw_ = connectionStarted_;
        noticeUntil_ = 0;
    }

    void finishConnection(const String& message) {
        connecting_ = false;
        connectionNotice_ = message;
        noticeUntil_ = millis() + 4000UL;
    }

    bool editCity(const Keyboard_Class::KeysState& keys) {
        if (keys.tab || has(keys, '`')) {
            editing_ = false;
            return true;
        }
        if (keys.enter) {
            preferences_.putString("weather_city", city_);
            editing_ = false;
            return true;
        }
        if (keys.del && city_.length()) city_.remove(city_.length() - 1);
        for (char c : keys.word) {
            if (c >= 32 && c <= 126 && city_.length() < 40) city_ += c;
        }
        return true;
    }
};

#endif
