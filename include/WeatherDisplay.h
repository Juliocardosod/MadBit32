#ifndef MADBIT_WEATHER_DISPLAY_H
#define MADBIT_WEATHER_DISPLAY_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

enum WeatherIcon {
    WEATHER_ICON_UNKNOWN,
    WEATHER_ICON_SUN,
    WEATHER_ICON_MOON,
    WEATHER_ICON_PARTLY_CLOUDY,
    WEATHER_ICON_CLOUD,
    WEATHER_ICON_FOG,
    WEATHER_ICON_RAIN,
    WEATHER_ICON_SNOW,
    WEATHER_ICON_THUNDER
};

class WeatherDisplay {
public:
    WeatherDisplay() : temperatureC_(NAN), lastAttempt_(0), attempted_(false),
                       icon_(WEATHER_ICON_UNKNOWN), isDay_(true),
                       coordinatesReady_(false), conditionsPending_(false),
                       latitude_(0), longitude_(0),
                       internetStatusKnown_(false), internetReachable_(false),
                       internetCheckAt_(0) {}

    bool update(const String& city, bool connected, uint32_t now) {
        if (city != city_) {
            city_ = city;
            attempted_ = false;
            temperatureC_ = NAN;
            icon_ = WEATHER_ICON_UNKNOWN;
            coordinatesReady_ = false;
            conditionsPending_ = false;
            lastError_ = "";
        }
        if (!connected || !city.length()) return false;
        const uint32_t retryInterval = hasTemperature()
            ? 15UL * 60UL * 1000UL : 60000UL;
        if (!coordinatesReady_) {
            if (attempted_ && now - lastAttempt_ < retryInterval) return false;
            attempted_ = true;
            lastAttempt_ = now;
            if (!coordinates(city, latitude_, longitude_)) return true;
            coordinatesReady_ = true;
            conditionsPending_ = true;
            return false;
        }
        if (!conditionsPending_ && attempted_ &&
            now - lastAttempt_ < retryInterval) return false;
        attempted_ = true;
        lastAttempt_ = now;
        conditionsPending_ = false;
        float temperature;
        uint8_t code;
        bool isDay;
        if (currentConditions(latitude_, longitude_, temperature, code, isDay)) {
            temperatureC_ = temperature;
            icon_ = iconForCode(code, isDay);
            isDay_ = isDay;
        }
        return true;
    }

    bool hasTemperature() const { return !isnan(temperatureC_); }
    int temperature() const { return static_cast<int>(lroundf(temperatureC_)); }
    WeatherIcon icon() const { return icon_; }
    bool isDay() const { return isDay_; }
    bool internetStatusKnown() const { return internetStatusKnown_; }
    bool internetReachable() const { return internetReachable_; }
    uint32_t internetCheckAt() const { return internetCheckAt_; }
    void refreshAfterReconnect() {
        attempted_ = false;
        conditionsPending_ = coordinatesReady_;
    }
    String statusText(bool connected) const {
        if (!connected) return "Wi-Fi desconectado";
        if (hasTemperature()) return "Atualizado";
        return lastError_.length() ? lastError_ : String("Aguardando clima");
    }

private:
    float temperatureC_;
    uint32_t lastAttempt_;
    bool attempted_;
    String city_;
    WeatherIcon icon_;
    bool isDay_;
    bool coordinatesReady_;
    bool conditionsPending_;
    float latitude_;
    float longitude_;
    String lastError_;
    bool internetStatusKnown_;
    bool internetReachable_;
    uint32_t internetCheckAt_;

    void recordInternetCheck(bool reachable) {
        internetStatusKnown_ = true;
        internetReachable_ = reachable;
        internetCheckAt_ = millis();
    }

    static String encode(const String& value) {
        String result;
        const char hex[] = "0123456789ABCDEF";
        for (size_t i = 0; i < value.length(); ++i) {
            const uint8_t c = static_cast<uint8_t>(value[i]);
            if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.') {
                result += static_cast<char>(c);
            } else if (c == ' ') {
                result += "%20";
            } else {
                result += '%';
                result += hex[c >> 4];
                result += hex[c & 0x0F];
            }
        }
        return result;
    }

    bool getJson(const String& url, DynamicJsonDocument& document) {
        WiFiClientSecure client;
        client.setInsecure();
        client.setTimeout(1500);
        HTTPClient http;
        http.setConnectTimeout(1500);
        http.setTimeout(1500);
        http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
        if (!http.begin(client, url)) {
            Serial.println("[clima] Nao foi possivel iniciar HTTPS");
            lastError_ = "Falha ao iniciar HTTPS";
            return false;
        }
        const int code = http.GET();
        recordInternetCheck(code > 0);
        bool ok = false;
        if (code == HTTP_CODE_OK) {
            const String payload = http.getString();
            const DeserializationError error = deserializeJson(document, payload);
            ok = !error;
            if (error) {
                lastError_ = "Resposta JSON invalida";
                Serial.printf("[clima] JSON invalido: %s\n", error.c_str());
            }
        } else {
            Serial.printf("[clima] HTTP GET falhou: %d\n", code);
            lastError_ = String("HTTP ") + String(code) + " " +
                         HTTPClient::errorToString(code);
        }
        http.end();
        return ok;
    }

    bool coordinates(const String& city, float& latitude, float& longitude) {
        String normalized = city;
        normalized.trim();
        if (normalized.equalsIgnoreCase("São Paulo, SP") ||
            normalized.equalsIgnoreCase("Sao Paulo, SP") ||
            normalized.equalsIgnoreCase("São Paulo")) {
            // Coordenadas fixas evitam geocodificacao no padrao do projeto.
            latitude = -23.5505f;
            longitude = -46.6333f;
            return true;
        }
        DynamicJsonDocument document(1536);
        const String url = "https://geocoding-api.open-meteo.com/v1/search?name=" +
                           encode(city) + "&count=1&language=pt&format=json";
        if (!getJson(url, document)) return false;
        JsonArray results = document["results"].as<JsonArray>();
        if (results.isNull() || results.size() == 0) {
            Serial.println("[clima] Cidade nao encontrada na geocodificacao");
            lastError_ = "Cidade nao encontrada";
            return false;
        }
        latitude = results[0]["latitude"] | NAN;
        longitude = results[0]["longitude"] | NAN;
        const bool valid = !isnan(latitude) && !isnan(longitude);
        if (!valid) lastError_ = "Coordenadas invalidas";
        return valid;
    }

    static WeatherIcon iconForCode(uint8_t code, bool isDay) {
        if (code == 0) return isDay ? WEATHER_ICON_SUN : WEATHER_ICON_MOON;
        if (code == 1 || code == 2) return WEATHER_ICON_PARTLY_CLOUDY;
        if (code == 3) return WEATHER_ICON_CLOUD;
        if (code == 45 || code == 48) return WEATHER_ICON_FOG;
        if ((code >= 51 && code <= 67) || (code >= 80 && code <= 82)) {
            return WEATHER_ICON_RAIN;
        }
        if ((code >= 71 && code <= 77) || code == 85 || code == 86) {
            return WEATHER_ICON_SNOW;
        }
        if (code >= 95) return WEATHER_ICON_THUNDER;
        return WEATHER_ICON_UNKNOWN;
    }

    bool currentConditions(float latitude, float longitude,
                           float& temperature, uint8_t& code, bool& isDay) {
        char lat[16], lon[16];
        snprintf(lat, sizeof(lat), "%.4f", latitude);
        snprintf(lon, sizeof(lon), "%.4f", longitude);
        DynamicJsonDocument document(768);
        const String url = "https://api.open-meteo.com/v1/forecast?latitude=" +
                           String(lat) + "&longitude=" + String(lon) +
                           "&current=temperature_2m,weather_code,is_day&timezone=auto";
        if (!getJson(url, document)) return false;
        JsonObject current = document["current"].as<JsonObject>();
        const JsonVariant temperatureValue = current["temperature_2m"];
        const JsonVariant codeValue = current["weather_code"];
        const bool temperatureIsNumber = temperatureValue.is<float>() ||
                                         temperatureValue.is<int>() ||
                                         temperatureValue.is<unsigned int>();
        const bool codeIsNumber = codeValue.is<int>() || codeValue.is<unsigned int>();
        if (current.isNull() || !temperatureIsNumber || !codeIsNumber) {
            Serial.println("[clima] Resposta sem condicoes atuais validas");
            lastError_ = "Resposta sem temperatura atual";
            return false;
        }
        temperature = current["temperature_2m"].as<float>();
        const int rawCode = current["weather_code"].as<int>();
        if (rawCode < 0 || rawCode > 255) return false;
        code = static_cast<uint8_t>(rawCode);
        isDay = current["is_day"] | true;
        lastError_ = "";
        return true;
    }
};

#endif
