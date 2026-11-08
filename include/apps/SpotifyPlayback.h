#ifndef MADBIT_SPOTIFY_PLAYBACK_H
#define MADBIT_SPOTIFY_PLAYBACK_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

#if __has_include("SpotifyCredentials.h")
#include "SpotifyCredentials.h"
#else
#define MADBIT_SPOTIFY_CLIENT_ID ""
#define MADBIT_SPOTIFY_REFRESH_TOKEN ""
#endif

enum SpotifyAction {
    SPOTIFY_PLAY,
    SPOTIFY_PAUSE,
    SPOTIFY_PREVIOUS,
    SPOTIFY_NEXT
};

class SpotifyPlayback {
public:
    SpotifyPlayback()
        : playing_(false), artworkSize_(0), tokenExpiresAt_(0),
          lastPoll_(0), pollAttempted_(false) {
        status_ = configured() ? "Aguardando Spotify" : "Configure o Spotify";
    }

    bool configured() const {
        return MADBIT_SPOTIFY_CLIENT_ID[0] &&
               MADBIT_SPOTIFY_REFRESH_TOKEN[0] &&
               strcmp(MADBIT_SPOTIFY_CLIENT_ID, "SEU_CLIENT_ID") != 0 &&
               strcmp(MADBIT_SPOTIFY_REFRESH_TOKEN, "SEU_REFRESH_TOKEN") != 0;
    }

    bool update(bool active, bool wifiConnected, uint32_t now) {
        if (!active) return false;
        const String previousStatus = status_;
        if (!configured()) {
            status_ = "Configure SpotifyCredentials.h";
            return previousStatus != status_;
        }
        if (!wifiConnected) {
            status_ = "Wi-Fi desconectado";
            return previousStatus != status_;
        }
        if (pollAttempted_ && now - lastPoll_ < 5000UL) return false;
        pollAttempted_ = true;
        lastPoll_ = now;
        const String previousUri = trackUri_;
        const String previousTrack = trackName_;
        const String previousArtist = artistName_;
        const String statusBeforeFetch = status_;
        const bool previousPlaying = playing_;
        const bool fetched = fetchPlayback();
        return previousUri != trackUri_ || previousTrack != trackName_ ||
               previousArtist != artistName_ || statusBeforeFetch != status_ ||
               previousPlaying != playing_ ||
               (!fetched && statusBeforeFetch != status_);
    }

    void requestRefresh() { pollAttempted_ = false; }

    bool control(SpotifyAction action, bool wifiConnected) {
        if (!configured()) {
            status_ = "Configure SpotifyCredentials.h";
            return false;
        }
        if (!wifiConnected) {
            status_ = "Wi-Fi desconectado";
            return false;
        }
        if (!ensureToken()) return false;

        const char* endpoint = "";
        const bool usePut = action == SPOTIFY_PLAY || action == SPOTIFY_PAUSE;
        switch (action) {
            case SPOTIFY_PLAY: endpoint = "play"; break;
            case SPOTIFY_PAUSE: endpoint = "pause"; break;
            case SPOTIFY_PREVIOUS: endpoint = "previous"; break;
            case SPOTIFY_NEXT: endpoint = "next"; break;
        }

        for (uint8_t attempt = 0; attempt < 2; ++attempt) {
            WiFiClientSecure client;
            client.useBuiltinCACertBundle();
            HTTPClient http;
            http.setConnectTimeout(8000);
            http.setTimeout(8000);
            if (!http.begin(client, String("https://api.spotify.com/v1/me/player/") + endpoint)) {
                status_ = "Falha HTTPS Spotify";
                return false;
            }
            http.addHeader("Authorization", String("Bearer ") + accessToken_);
            http.addHeader("Content-Length", "0");
            const int code = usePut ? http.PUT("") : http.POST("");
            http.end();
            if (code == 401 && attempt == 0) {
                accessToken_ = "";
                if (!refreshAccessToken()) return false;
                continue;
            }
            if (code == 200 || code == 202 || code == 204) {
                status_ = "Comando enviado";
                requestRefresh();
                return true;
            }
            status_ = code == 404 ? "Abra o Spotify em um dispositivo"
                                  : String("Spotify HTTP ") + code;
            return false;
        }
        return false;
    }

    bool isPlaying() const { return playing_; }
    const String& trackUri() const { return trackUri_; }
    const String& trackName() const { return trackName_; }
    const String& artistName() const { return artistName_; }
    const String& status() const { return status_; }
    const uint8_t* artworkData() const { return artwork_; }
    size_t artworkSize() const { return artworkSize_; }

private:
    static const size_t MAX_ARTWORK_SIZE = 20000;
    String accessToken_;
    String trackUri_;
    String trackName_;
    String artistName_;
    String artworkUrl_;
    String status_;
    bool playing_;
    uint8_t artwork_[MAX_ARTWORK_SIZE];
    size_t artworkSize_;
    uint32_t tokenExpiresAt_;
    uint32_t lastPoll_;
    bool pollAttempted_;

    static String encodeForm(const String& value) {
        String result;
        const char hex[] = "0123456789ABCDEF";
        for (size_t i = 0; i < value.length(); ++i) {
            const uint8_t c = static_cast<uint8_t>(value[i]);
            if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                (c >= '0' && c <= '9') || c == '-' || c == '_' ||
                c == '.' || c == '~') {
                result += static_cast<char>(c);
            } else if (c == ' ') {
                result += '+';
            } else {
                result += '%';
                result += hex[c >> 4];
                result += hex[c & 0x0F];
            }
        }
        return result;
    }

    bool ensureToken() {
        if (accessToken_.length() &&
            static_cast<int32_t>(millis() - tokenExpiresAt_) < 0) {
            return true;
        }
        return refreshAccessToken();
    }

    bool refreshAccessToken() {
        WiFiClientSecure client;
        client.useBuiltinCACertBundle();
        HTTPClient http;
        http.setConnectTimeout(8000);
        http.setTimeout(8000);
        if (!http.begin(client, "https://accounts.spotify.com/api/token")) {
            status_ = "Falha HTTPS Spotify";
            return false;
        }
        http.addHeader("Content-Type", "application/x-www-form-urlencoded");
        const String body = String("grant_type=refresh_token&refresh_token=") +
            encodeForm(MADBIT_SPOTIFY_REFRESH_TOKEN) + "&client_id=" +
            encodeForm(MADBIT_SPOTIFY_CLIENT_ID);
        const int code = http.POST(body);
        if (code != HTTP_CODE_OK) {
            http.end();
            status_ = String("OAuth Spotify HTTP ") + code;
            return false;
        }
        DynamicJsonDocument document(1536);
        const DeserializationError error = deserializeJson(
            document, http.getString());
        http.end();
        if (error || !document["access_token"].is<const char*>()) {
            status_ = "Resposta OAuth invalida";
            return false;
        }
        accessToken_ = document["access_token"].as<String>();
        const uint32_t expiresIn = document["expires_in"] | 3600UL;
        tokenExpiresAt_ = millis() + (expiresIn > 60 ? expiresIn - 60 : 1) * 1000UL;
        return true;
    }

    bool fetchPlayback() {
        if (!ensureToken()) return false;
        for (uint8_t attempt = 0; attempt < 2; ++attempt) {
            WiFiClientSecure client;
            client.useBuiltinCACertBundle();
            HTTPClient http;
            http.setConnectTimeout(8000);
            http.setTimeout(8000);
            if (!http.begin(client, "https://api.spotify.com/v1/me/player")) {
                status_ = "Falha HTTPS Spotify";
                return false;
            }
            http.addHeader("Authorization", String("Bearer ") + accessToken_);
            const int code = http.GET();
            if (code == HTTP_CODE_NO_CONTENT) {
                http.end();
                clearTrack();
                status_ = "Nada tocando";
                return true;
            }
            if (code == 401 && attempt == 0) {
                http.end();
                accessToken_ = "";
                if (!refreshAccessToken()) return false;
                continue;
            }
            if (code != HTTP_CODE_OK) {
                http.end();
                status_ = code == 403 ? "Spotify Premium necessario"
                                      : String("Spotify HTTP ") + code;
                return false;
            }

            DynamicJsonDocument document(8192);
            const DeserializationError error = deserializeJson(
                document, http.getString());
            http.end();
            if (error) {
                status_ = "Resposta Spotify invalida";
                return false;
            }
            JsonObject item = document["item"].as<JsonObject>();
            if (item.isNull()) {
                clearTrack();
                status_ = "Nada tocando";
                return true;
            }

            const String uri = item["uri"] | "";
            trackName_ = item["name"] | "Faixa sem titulo";
            artistName_ = "";
            JsonArray artists = item["artists"].as<JsonArray>();
            for (JsonVariant artist : artists) {
                if (artistName_.length()) artistName_ += ", ";
                artistName_ += artist["name"] | "";
            }
            playing_ = document["is_playing"] | false;

            JsonArray images = item["album"]["images"].as<JsonArray>();
            String imageUrl;
            uint16_t smallestWidth = UINT16_MAX;
            for (JsonVariant image : images) {
                const uint16_t width = image["width"] | 0;
                const String candidate = image["url"] | "";
                if (candidate.length() && (width < smallestWidth || !imageUrl.length())) {
                    smallestWidth = width;
                    imageUrl = candidate;
                }
            }
            if (uri != trackUri_) {
                trackUri_ = uri;
                artworkUrl_ = imageUrl;
                artworkSize_ = 0;
                if (artworkUrl_.length()) downloadArtwork(artworkUrl_);
            }
            status_ = playing_ ? "Reproduzindo" : "Pausado";
            return true;
        }
        return false;
    }

    void clearTrack() {
        playing_ = false;
        trackUri_ = "";
        trackName_ = "";
        artistName_ = "";
        artworkUrl_ = "";
        artworkSize_ = 0;
    }

    void downloadArtwork(const String& url) {
        WiFiClientSecure client;
        client.useBuiltinCACertBundle();
        HTTPClient http;
        http.setConnectTimeout(8000);
        http.setTimeout(8000);
        if (!http.begin(client, url)) return;
        const int code = http.GET();
        const int length = http.getSize();
        if (code != HTTP_CODE_OK || length <= 0 ||
            static_cast<size_t>(length) > MAX_ARTWORK_SIZE) {
            http.end();
            return;
        }
        WiFiClient* stream = http.getStreamPtr();
        const size_t received = stream->readBytes(
            reinterpret_cast<char*>(artwork_), static_cast<size_t>(length));
        http.end();
        if (received == static_cast<size_t>(length)) artworkSize_ = received;
    }
};

#endif