#ifndef MADBIT_DEVICE_CREDENTIALS_H
#define MADBIT_DEVICE_CREDENTIALS_H

#include <Arduino.h>
#include <SPI.h>
#include <SD.h>

class DeviceCredentials {
public:
    static const char* googleFilePath() {
        return "/madbit-google-credentials.ini";
    }
    static const char* githubFilePath() {
        return "/madbit-github-credentials.ini";
    }

    bool loadFromSd() {
        googleEndpoint_ = "";
        googleKey_ = "";
        githubToken_ = "";
        SPI.begin(SD_SCK_PIN, SD_MISO_PIN, SD_MOSI_PIN, SD_CS_PIN);
        if (!SD.begin(SD_CS_PIN, SPI, SD_SPI_FREQUENCY, "/sd", 2, false)) {
            SPI.end();
            return false;
        }

        const bool googleLoaded = loadFile(googleFilePath(), true);
        const bool githubLoaded = loadFile(githubFilePath(), false);
        SD.end();
        SPI.end();

        if (!googleEndpoint_.startsWith(
                "https://script.google.com/macros/s/") ||
            !googleEndpoint_.endsWith("/exec") ||
            googleEndpoint_.length() > MAX_ENDPOINT_LENGTH) {
            googleEndpoint_ = "";
        }
        if (googleKey_.length() > MAX_GOOGLE_KEY_LENGTH ||
            !isAlphaNumericValue(googleKey_)) {
            googleKey_ = "";
        }
        if (githubToken_.length() > MAX_GITHUB_TOKEN_LENGTH ||
            !isSingleLineValue(githubToken_)) {
            githubToken_ = "";
        }

        return googleLoaded || githubLoaded;
    }

    const String& googleEndpoint() const { return googleEndpoint_; }
    const String& googleKey() const { return googleKey_; }
    const String& githubToken() const { return githubToken_; }
    bool googleCalendarConfigured() const {
        return googleEndpoint_.length() && googleKey_.length();
    }

private:
    static constexpr int SD_CS_PIN = 12;
    static constexpr int SD_MOSI_PIN = 14;
    static constexpr int SD_SCK_PIN = 40;
    static constexpr int SD_MISO_PIN = 39;
    static constexpr uint32_t SD_SPI_FREQUENCY = 10000000;
    static constexpr size_t MAX_FILE_SIZE = 2048;
    static constexpr size_t MAX_ENDPOINT_LENGTH = 256;
    static constexpr size_t MAX_GOOGLE_KEY_LENGTH = 128;
    static constexpr size_t MAX_GITHUB_TOKEN_LENGTH = 255;

    String googleEndpoint_;
    String googleKey_;
    String githubToken_;

    bool loadFile(const char* path, bool googleFile) {
        File file = SD.open(path, FILE_READ);
        if (!file || file.size() > MAX_FILE_SIZE) {
            if (file) file.close();
            return false;
        }

        while (file.available()) {
            String line = file.readStringUntil('\n');
            parseLine(line, googleFile);
        }
        file.close();
        return true;
    }

    static bool isSingleLineValue(const String& value) {
        for (size_t i = 0; i < value.length(); ++i) {
            const char character = value[i];
            if (character < 33 || character > 126) return false;
        }
        return true;
    }

    static bool isAlphaNumericValue(const String& value) {
        for (size_t i = 0; i < value.length(); ++i) {
            const char character = value[i];
            if (!((character >= 'a' && character <= 'z') ||
                  (character >= 'A' && character <= 'Z') ||
                  (character >= '0' && character <= '9'))) {
                return false;
            }
        }
        return true;
    }

    void parseLine(String& line, bool googleFile) {
        line.trim();
        if (!line.length() || line[0] == '#' || line[0] == ';') return;

        const int separator = line.indexOf('=');
        if (separator <= 0) return;

        String name = line.substring(0, separator);
        String value = line.substring(separator + 1);
        name.trim();
        name.toUpperCase();
        value.trim();

        if (googleFile && name == "GOOGLE_CALENDAR_ENDPOINT") {
            googleEndpoint_ = value;
        } else if (googleFile && name == "GOOGLE_CALENDAR_KEY") {
            googleKey_ = value;
        } else if (!googleFile && name == "GITHUB_TOKEN") {
            githubToken_ = value;
        }
    }
};

#endif
