#ifndef MADBIT_WIFI_SETTINGS_H
#define MADBIT_WIFI_SETTINGS_H

#include <Arduino.h>
#include <M5Cardputer.h>
#include <Preferences.h>
#include <WiFi.h>
#include <stdio.h>
#include "WifiNetworkList.h"

class WifiSettings {
public:
    enum {
        AUTO_NETWORK_TIMEOUT_MS = 8000,
        MANUAL_NETWORK_TIMEOUT_MS = 20000,
        AUTO_RETRY_INTERVAL_MS = 30000,
        CONNECTION_FAILURE_GRACE_MS = 1500
    };

    WifiSettings()
        : selected_(0), networkPicker_(false), savedNetworkPicker_(false),
          passwordPrompt_(false), connecting_(false), automaticConnection_(false),
          scanning_(false), scanStartPending_(false), scanFailed_(false),
          selectedNetwork_(0),
          selectedSavedNetwork_(0), autoNetworkIndex_(0), networkCount_(0),
          connectionStarted_(0), lastConnectionDraw_(0),
          lastAutoConnectAttempt_(0), scanStartAt_(0), noticeUntil_(0) {}

    void begin() {
        preferences_.begin("madbit", false);
        loadNetworks();
        WiFi.mode(WIFI_STA);
        WiFi.setAutoReconnect(true);
        if (networks_.count()) startAutomaticConnection();
    }

    void draw() const {
        M5Cardputer.Display.fillScreen(BLACK);
        M5Cardputer.Display.drawRect(2, 2, 236, 131, WHITE);
        M5Cardputer.Display.setTextSize(1);
        M5Cardputer.Display.setTextColor(YELLOW, BLACK);
        const char* title = scanning_ ? "BUSCANDO REDES WI-FI" :
                            connecting_ ? "CONECTANDO AO WI-FI" :
                            passwordPrompt_ ? "SENHA DA REDE" :
                            savedNetworkPicker_ ? "REDES SALVAS" :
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
            String progress = automaticConnection_
                ? String("Testando redes salvas") : String("Aguardando conexao");
            const uint8_t dots = (millis() / 350UL) % 4;
            for (uint8_t i = 0; i < dots; ++i) progress += '.';
            M5Cardputer.Display.drawCenterString(progress, 120, 64);
            M5Cardputer.Display.drawCenterString(
                automaticConnection_ ? "Tentativa automatica" :
                    "Aguarde ate 20 segundos", 120, 84);
            if (automaticConnection_) {
                M5Cardputer.Display.setTextColor(GREEN, BLACK);
                M5Cardputer.Display.drawString("TAB cancela", 12, 117);
            }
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

        if (savedNetworkPicker_) {
            if (!networks_.count()) {
                M5Cardputer.Display.drawCenterString("Nenhuma rede salva", 120, 56);
                M5Cardputer.Display.setTextColor(GREEN, BLACK);
                M5Cardputer.Display.drawCenterString("TAB volta", 120, 117);
                return;
            }
            for (uint8_t i = 0; i < networks_.count(); ++i) {
                const int y = 31 + i * 14;
                const bool selected = i == selectedSavedNetwork_;
                if (selected) {
                    M5Cardputer.Display.drawRoundRect(10, y - 2, 220, 13, 3, YELLOW);
                }
                M5Cardputer.Display.setTextColor(selected ? YELLOW : WHITE, BLACK);
                M5Cardputer.Display.drawString(
                    String(selected ? "> " : "  ") + String(i + 1) + ". " +
                        String(networks_.ssidAt(i)),
                    16, y);
            }
            M5Cardputer.Display.setTextColor(GREEN, BLACK);
            M5Cardputer.Display.drawString("ENTER conecta  R remove  TAB volta", 12, 117);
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
        drawRow(1, "Redes salvas: " + String(networks_.count()) + "/" +
                           String(WifiNetworkList::MAX_NETWORKS));
        String status = WiFi.status() == WL_CONNECTED
            ? String("conectado: ") + WiFi.SSID() : connectionLabel();
        if (noticeUntil_ && static_cast<int32_t>(noticeUntil_ - millis()) > 0) {
            status = connectionNotice_;
        }
        drawRow(2, "Status: " + status);
        M5Cardputer.Display.setTextColor(GREEN, BLACK);
        M5Cardputer.Display.drawString(";/.: mover ENTER  `: voltar", 12, 117);
    }

    bool handle(const Keyboard_Class::KeysState& keys,
                bool keyUp, bool keyDown) {
        if (scanning_) {
            if (keys.tab || has(keys, '`')) {
                WiFi.scanDelete();
                scanning_ = false;
                scanStartPending_ = false;
                WiFi.setAutoReconnect(true);
                networkPicker_ = false;
                reconnectSavedNetworksIfNeeded();
                return true;
            }
            return false;
        }
        if (connecting_) {
            if (automaticConnection_ && (keys.tab || has(keys, '`'))) {
                automaticConnection_ = false;
                connecting_ = false;
                WiFi.setAutoReconnect(false);
                WiFi.disconnect(false, false);
                connectionNotice_ = "Conexao automatica cancelada";
                noticeUntil_ = millis() + 4000UL;
                return true;
            }
            return false;
        }
        if (passwordPrompt_) return handlePassword(keys);
        if (savedNetworkPicker_) return handleSavedNetworkPicker(keys, keyUp, keyDown);
        if (networkPicker_) return handleNetworkPicker(keys, keyUp, keyDown);

        if (keyUp || has(keys, ';')) {
            selected_ = selected_ ? selected_ - 1 : 2;
            return true;
        }
        if (keyDown || has(keys, '.')) {
            selected_ = (selected_ + 1) % 3;
            return true;
        }
        if (!keys.enter) return false;
        if (selected_ == 0) scanNetworks();
        else if (selected_ == 1) {
            savedNetworkPicker_ = true;
            selectedSavedNetwork_ = 0;
        }
        return true;
    }

    bool editing() const {
        return networkPicker_ || savedNetworkPicker_ || passwordPrompt_ ||
               connecting_ || scanning_;
    }

    bool update() {
        const uint32_t now = millis();
        if (scanning_) {
            if (scanStartPending_) {
                if (WiFi.status() == WL_CONNECTED &&
                    now - scanStartAt_ < 250UL) return false;
                scanStartPending_ = false;
                const int16_t started = WiFi.scanNetworks(true, true);
                if (started == WIFI_SCAN_FAILED) {
                    scanning_ = false;
                    scanFailed_ = true;
                    WiFi.setAutoReconnect(true);
                    return true;
                }
                return false;
            }
            const int16_t result = WiFi.scanComplete();
            if (result == WIFI_SCAN_RUNNING) return false;
            scanning_ = false;
            scanFailed_ = result == WIFI_SCAN_FAILED;
            networkCount_ = result > 0 ? result : 0;
            selectedNetwork_ = 0;
            WiFi.setAutoReconnect(true);
            return true;
        }
        if (!connecting_) {
            if (!networkPicker_ && !savedNetworkPicker_ && !passwordPrompt_ &&
                networks_.count() && WiFi.status() != WL_CONNECTED &&
                now - lastAutoConnectAttempt_ >= AUTO_RETRY_INTERVAL_MS) {
                startAutomaticConnection();
                return true;
            }
            return false;
        }
        const wl_status_t connection = WiFi.status();
        if (connection == WL_CONNECTED) {
            ssid_ = pendingSsid_;
            password_ = pendingPassword_;
            bool saved = true;
            if (!automaticConnection_) {
                saved = networks_.addOrUpdate(ssid_.c_str(), password_.c_str());
                if (saved) saveNetworks();
            }
            automaticConnection_ = false;
            lastAutoConnectAttempt_ = now;
            finishConnection(saved ? "Conectado a " + ssid_
                                   : "Conectado; lista cheia");
            return true;
        }
        const uint32_t timeout = automaticConnection_
            ? AUTO_NETWORK_TIMEOUT_MS : MANUAL_NETWORK_TIMEOUT_MS;
        const bool failedStatus =
            (connection == WL_CONNECT_FAILED || connection == WL_NO_SSID_AVAIL) &&
            now - connectionStarted_ >= CONNECTION_FAILURE_GRACE_MS;
        if (failedStatus || now - connectionStarted_ >= timeout) {
            if (automaticConnection_ && autoNetworkIndex_ + 1 < networks_.count()) {
                trySavedNetwork(autoNetworkIndex_ + 1);
                return true;
            }
            if (automaticConnection_) {
                automaticConnection_ = false;
                connecting_ = false;
                lastAutoConnectAttempt_ = now;
                connectionNotice_ = "Nenhuma rede salva disponivel";
                noticeUntil_ = now + 4000UL;
                return true;
            }
            const String reason = now - connectionStarted_ >= timeout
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

    wl_status_t status() const { return WiFi.status(); }

private:
    Preferences preferences_;
    WifiNetworkList networks_;
    String ssid_;
    String password_;
    String passwordDraft_;
    String pendingSsid_;
    String pendingPassword_;
    String connectionNotice_;
    uint8_t selected_;
    bool networkPicker_;
    bool savedNetworkPicker_;
    bool passwordPrompt_;
    bool connecting_;
    bool automaticConnection_;
    bool scanning_;
    bool scanStartPending_;
    bool scanFailed_;
    int selectedNetwork_;
    uint8_t selectedSavedNetwork_;
    uint8_t autoNetworkIndex_;
    int networkCount_;
    uint32_t connectionStarted_;
    uint32_t lastConnectionDraw_;
    uint32_t lastAutoConnectAttempt_;
    uint32_t scanStartAt_;
    uint32_t noticeUntil_;

    static bool has(const Keyboard_Class::KeysState& keys, char wanted) {
        for (char c : keys.word) {
            if (c == wanted || (wanted >= 'a' && wanted <= 'z' && c == wanted - ('a' - 'A'))) return true;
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
        savedNetworkPicker_ = false;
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
        WiFi.setScanTimeout(60000UL);
        WiFi.scanDelete();
        scanStartPending_ = true;
        scanStartAt_ = millis();
    }

    bool handleNetworkPicker(const Keyboard_Class::KeysState& keys,
                             bool keyUp, bool keyDown) {
        if (keys.tab || has(keys, '`')) {
            networkPicker_ = false;
            reconnectSavedNetworksIfNeeded();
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

    bool handleSavedNetworkPicker(const Keyboard_Class::KeysState& keys,
                                  bool keyUp, bool keyDown) {
        if (keys.tab || has(keys, '`')) {
            savedNetworkPicker_ = false;
            reconnectSavedNetworksIfNeeded();
            return true;
        }
        if (!networks_.count()) return true;
        if (keyUp || has(keys, ';')) {
            selectedSavedNetwork_ = selectedSavedNetwork_
                ? selectedSavedNetwork_ - 1 : networks_.count() - 1;
        } else if (keyDown || has(keys, '.')) {
            selectedSavedNetwork_ =
                (selectedSavedNetwork_ + 1) % networks_.count();
        } else if (keys.enter) {
            const String selectedSsid = networks_.ssidAt(selectedSavedNetwork_);
            const String selectedPassword =
                networks_.passwordAt(selectedSavedNetwork_);
            savedNetworkPicker_ = false;
            startConnection(selectedSsid, selectedPassword);
        } else if (has(keys, 'r')) {
            networks_.removeAt(selectedSavedNetwork_);
            saveNetworks();
            if (selectedSavedNetwork_ >= networks_.count() &&
                networks_.count()) {
                selectedSavedNetwork_ = networks_.count() - 1;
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
        automaticConnection_ = false;
        pendingSsid_ = selectedSsid;
        pendingPassword_ = selectedPassword;
        beginPendingConnection();
    }

    void startAutomaticConnection() {
        if (!networks_.count()) return;
        automaticConnection_ = true;
        lastAutoConnectAttempt_ = millis();
        trySavedNetwork(0);
    }

    void trySavedNetwork(uint8_t index) {
        if (index >= networks_.count()) return;
        autoNetworkIndex_ = index;
        pendingSsid_ = networks_.ssidAt(index);
        pendingPassword_ = networks_.passwordAt(index);
        beginPendingConnection();
    }

    void beginPendingConnection() {
        WiFi.disconnect(false, false);
        WiFi.begin(pendingSsid_.c_str(), pendingPassword_.c_str());
        WiFi.setAutoReconnect(true);
        connecting_ = true;
        connectionStarted_ = millis();
        lastConnectionDraw_ = connectionStarted_;
        noticeUntil_ = 0;
    }

    void loadNetworks() {
        const bool hasNetworkList = preferences_.isKey("wifi_count");
        if (hasNetworkList) {
            const uint8_t savedCount = preferences_.getUChar("wifi_count", 0);
            const uint8_t limit = savedCount > WifiNetworkList::MAX_NETWORKS
                ? WifiNetworkList::MAX_NETWORKS : savedCount;
            for (uint8_t i = 0; i < limit; ++i) {
                char ssidKey[16];
                char passwordKey[16];
                preferenceKeys(i, ssidKey, sizeof(ssidKey),
                               passwordKey, sizeof(passwordKey));
                const String savedSsid = preferences_.getString(ssidKey, "");
                const String savedPassword =
                    preferences_.getString(passwordKey, "");
                networks_.append(savedSsid.c_str(), savedPassword.c_str());
            }
            if (savedCount != networks_.count()) saveNetworks();
        } else {
            const String legacySsid = preferences_.getString("wifi_ssid", "");
            const String legacyPassword = preferences_.getString("wifi_pass", "");
            if (networks_.append(legacySsid.c_str(), legacyPassword.c_str())) {
                saveNetworks();
            }
        }
        ssid_ = networks_.count() ? networks_.ssidAt(0) : "";
        password_ = networks_.count() ? networks_.passwordAt(0) : "";
    }

    void saveNetworks() {
        for (uint8_t i = 0; i < WifiNetworkList::MAX_NETWORKS; ++i) {
            char ssidKey[16];
            char passwordKey[16];
            preferenceKeys(i, ssidKey, sizeof(ssidKey),
                           passwordKey, sizeof(passwordKey));
            if (i < networks_.count()) {
                preferences_.putString(ssidKey, networks_.ssidAt(i));
                preferences_.putString(passwordKey, networks_.passwordAt(i));
            } else {
                preferences_.remove(ssidKey);
                preferences_.remove(passwordKey);
            }
        }
        preferences_.putUChar("wifi_count", networks_.count());
        preferences_.putString("wifi_ssid",
            networks_.count() ? networks_.ssidAt(0) : "");
        preferences_.putString("wifi_pass",
            networks_.count() ? networks_.passwordAt(0) : "");
    }

    static void preferenceKeys(uint8_t index, char* ssidKey,
                               size_t ssidCapacity, char* passwordKey,
                               size_t passwordCapacity) {
        snprintf(ssidKey, ssidCapacity, "wifi_ssid%u",
                 static_cast<unsigned int>(index));
        snprintf(passwordKey, passwordCapacity, "wifi_pass%u",
                 static_cast<unsigned int>(index));
    }

    void finishConnection(const String& message) {
        connecting_ = false;
        connectionNotice_ = message;
        noticeUntil_ = millis() + 4000UL;
    }

    void reconnectSavedNetworksIfNeeded() {
        if (networks_.count() && WiFi.status() != WL_CONNECTED) {
            startAutomaticConnection();
        }
    }

};

#endif
