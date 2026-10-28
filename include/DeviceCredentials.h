#ifndef MADBIT_DEVICE_CREDENTIALS_H
#define MADBIT_DEVICE_CREDENTIALS_H

#include <Arduino.h>
#if __has_include("GoogleCalendarCredentials.local.h")
#include "GoogleCalendarCredentials.local.h"
#else
#include "GoogleCalendarCredentials.example.h"
#endif

#if __has_include("GitHubCredentials.local.h")
#include "GitHubCredentials.local.h"
#else
#include "GitHubCredentials.example.h"
#endif

class DeviceCredentials {
public:
    bool loadFromBuildConfig() {
        googleEndpoint_ = MADBIT_GOOGLE_CALENDAR_ENDPOINT;
        googleKey_ = MADBIT_GOOGLE_CALENDAR_KEY;
        githubToken_ = MADBIT_GITHUB_TOKEN;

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

        return googleCalendarConfigured() || githubToken_.length();
    }

    const String& googleEndpoint() const { return googleEndpoint_; }
    const String& googleKey() const { return googleKey_; }
    const String& githubToken() const { return githubToken_; }
    bool googleCalendarConfigured() const {
        return googleEndpoint_.length() && googleKey_.length();
    }

private:
    static constexpr size_t MAX_ENDPOINT_LENGTH = 256;
    static constexpr size_t MAX_GOOGLE_KEY_LENGTH = 128;
    static constexpr size_t MAX_GITHUB_TOKEN_LENGTH = 255;

    String googleEndpoint_;
    String googleKey_;
    String githubToken_;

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
};

#endif
