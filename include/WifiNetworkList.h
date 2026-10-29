#ifndef MADBIT_WIFI_NETWORK_LIST_H
#define MADBIT_WIFI_NETWORK_LIST_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

class WifiNetworkList {
public:
    enum {
        MAX_NETWORKS = 5,
        MAX_SSID_LENGTH = 32,
        MAX_PASSWORD_LENGTH = 63
    };

    WifiNetworkList() : count_(0) {}

    uint8_t count() const { return count_; }
    bool isFull() const { return count_ >= MAX_NETWORKS; }

    const char* ssidAt(uint8_t index) const {
        return index < count_ ? ssids_[index] : "";
    }

    const char* passwordAt(uint8_t index) const {
        return index < count_ ? passwords_[index] : "";
    }

    int indexOf(const char* ssid) const {
        if (!ssid) return -1;
        for (uint8_t i = 0; i < count_; ++i) {
            if (strcmp(ssids_[i], ssid) == 0) return i;
        }
        return -1;
    }

    bool append(const char* ssid, const char* password) {
        if (!valid(ssid, password) || isFull() || indexOf(ssid) >= 0) {
            return false;
        }
        copy(ssids_[count_], ssid, sizeof(ssids_[count_]));
        copy(passwords_[count_], password, sizeof(passwords_[count_]));
        ++count_;
        return true;
    }

    // New networks and manually selected networks become the first priority.
    // Existing entries update their password and move to the front.
    bool addOrUpdate(const char* ssid, const char* password) {
        if (!valid(ssid, password)) return false;
        const int existing = indexOf(ssid);
        if (existing >= 0) {
            copy(passwords_[existing], password, sizeof(passwords_[existing]));
            moveToFront(static_cast<uint8_t>(existing));
            return true;
        }
        if (isFull()) return false;
        for (uint8_t i = count_; i > 0; --i) {
            memcpy(ssids_[i], ssids_[i - 1], sizeof(ssids_[i]));
            memcpy(passwords_[i], passwords_[i - 1], sizeof(passwords_[i]));
        }
        copy(ssids_[0], ssid, sizeof(ssids_[0]));
        copy(passwords_[0], password, sizeof(passwords_[0]));
        ++count_;
        return true;
    }

    bool moveToFront(uint8_t index) {
        if (index >= count_) return false;
        if (!index) return true;
        char ssid[MAX_SSID_LENGTH + 1];
        char password[MAX_PASSWORD_LENGTH + 1];
        memcpy(ssid, ssids_[index], sizeof(ssid));
        memcpy(password, passwords_[index], sizeof(password));
        for (uint8_t i = index; i > 0; --i) {
            memcpy(ssids_[i], ssids_[i - 1], sizeof(ssids_[i]));
            memcpy(passwords_[i], passwords_[i - 1], sizeof(passwords_[i]));
        }
        memcpy(ssids_[0], ssid, sizeof(ssid));
        memcpy(passwords_[0], password, sizeof(password));
        return true;
    }

    bool removeAt(uint8_t index) {
        if (index >= count_) return false;
        for (uint8_t i = index; i + 1 < count_; ++i) {
            memcpy(ssids_[i], ssids_[i + 1], sizeof(ssids_[i]));
            memcpy(passwords_[i], passwords_[i + 1], sizeof(passwords_[i]));
        }
        --count_;
        memset(ssids_[count_], 0, sizeof(ssids_[count_]));
        memset(passwords_[count_], 0, sizeof(passwords_[count_]));
        return true;
    }

private:
    char ssids_[MAX_NETWORKS][MAX_SSID_LENGTH + 1];
    char passwords_[MAX_NETWORKS][MAX_PASSWORD_LENGTH + 1];
    uint8_t count_;

    static bool valid(const char* ssid, const char* password) {
        if (!ssid || !password) return false;
        const size_t ssidLength = strlen(ssid);
        const size_t passwordLength = strlen(password);
        return ssidLength > 0 && ssidLength <= MAX_SSID_LENGTH &&
               passwordLength <= MAX_PASSWORD_LENGTH;
    }

    static void copy(char* destination, const char* source, size_t capacity) {
        const size_t length = strlen(source);
        memcpy(destination, source, length + 1);
        if (length + 1 < capacity) {
            memset(destination + length + 1, 0, capacity - length - 1);
        }
    }
};

#endif
