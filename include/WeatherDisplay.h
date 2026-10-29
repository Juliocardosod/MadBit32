#ifndef MADBIT_WEATHER_DISPLAY_H
#define MADBIT_WEATHER_DISPLAY_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include "WeatherForecast.h"

class WeatherDisplay {
public:
    WeatherDisplay() : temperatureC_(NAN), lastAttempt_(0), attempted_(false),
                       icon_(WEATHER_ICON_UNKNOWN), isDay_(true),
                       forecastCount_(0),
                       coordinatesReady_(false), latitude_(0), longitude_(0),
                       internetStatusKnown_(false), internetReachable_(false),
                       internetCheckAt_(0) {}

    bool update(const String& city, bool connected, uint32_t now) {
        if (city != city_) {
            city_ = city;
            attempted_ = false;
            temperatureC_ = NAN;
            icon_ = WEATHER_ICON_UNKNOWN;
            forecastCount_ = 0;
            coordinatesReady_ = false;
            lastError_ = "";
        }
        if (!connected || !city.length()) return false;
        const uint32_t retryInterval = hasTemperature()
            ? 15UL * 60UL * 1000UL : 60000UL;
        if (attempted_ && now - lastAttempt_ < retryInterval) return false;
        attempted_ = true;
        lastAttempt_ = now;

        if (!coordinatesReady_) {
            if (!coordinates(city, latitude_, longitude_)) return true;
            coordinatesReady_ = true;
        }
        float temperature;
        uint8_t code;
        bool isDay;
        WeatherForecastDay forecast[WEATHER_FORECAST_DAYS];
        uint8_t forecastCount = 0;
        if (currentConditions(latitude_, longitude_, temperature, code, isDay,
                              forecast, forecastCount)) {
            temperatureC_ = temperature;
            icon_ = weatherIconForCode(code, isDay);
            isDay_ = isDay;
            forecastCount_ = forecastCount;
            for (uint8_t i = 0; i < forecastCount_; ++i) {
                forecast_[i] = forecast[i];
            }
        }
        return true;
    }

    bool hasTemperature() const { return !isnan(temperatureC_); }
    int temperature() const { return static_cast<int>(lroundf(temperatureC_)); }
    WeatherIcon icon() const { return icon_; }
    bool isDay() const { return isDay_; }
    uint8_t forecastCount() const { return forecastCount_; }
    const WeatherForecastDay* forecastDay(uint8_t index) const {
        return index < forecastCount_ ? &forecast_[index] : nullptr;
    }
    bool internetStatusKnown() const { return internetStatusKnown_; }
    bool internetReachable() const { return internetReachable_; }
    uint32_t internetCheckAt() const { return internetCheckAt_; }
    void refreshAfterReconnect() { attempted_ = false; }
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
    WeatherForecastDay forecast_[WEATHER_FORECAST_DAYS];
    uint8_t forecastCount_;
    bool coordinatesReady_;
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
        HTTPClient http;
        http.setConnectTimeout(10000);
        http.setTimeout(10000);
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

    bool currentConditions(float latitude, float longitude,
                           float& temperature, uint8_t& code, bool& isDay,
                           WeatherForecastDay forecast[],
                           uint8_t& forecastCount) {
        char lat[16], lon[16];
        snprintf(lat, sizeof(lat), "%.4f", latitude);
        snprintf(lon, sizeof(lon), "%.4f", longitude);
        DynamicJsonDocument document(2048);
        const String url = "https://api.open-meteo.com/v1/forecast?latitude=" +
                           String(lat) + "&longitude=" + String(lon) +
                           "&current=temperature_2m,weather_code,is_day" +
                           "&daily=weather_code,temperature_2m_max,temperature_2m_min" +
                           "&forecast_days=5&timezone=auto";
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
        if (!parseForecast(document["daily"].as<JsonObject>(), forecast,
                           forecastCount)) {
            forecastCount = 0;
            lastError_ = "Previsao diaria invalida";
            Serial.println("[clima] Resposta sem previsao diaria valida");
        }
        return true;
    }

    bool parseForecast(JsonObject daily, WeatherForecastDay forecast[],
                       uint8_t& forecastCount) {
        const JsonArray dates = daily["time"].as<JsonArray>();
        const JsonArray codes = daily["weather_code"].as<JsonArray>();
        const JsonArray maximums = daily["temperature_2m_max"].as<JsonArray>();
        const JsonArray minimums = daily["temperature_2m_min"].as<JsonArray>();
        if (dates.size() < WEATHER_FORECAST_DAYS ||
            codes.size() < WEATHER_FORECAST_DAYS ||
            maximums.size() < WEATHER_FORECAST_DAYS ||
            minimums.size() < WEATHER_FORECAST_DAYS) {
            return false;
        }

        WeatherForecastDay parsed[WEATHER_FORECAST_DAYS];
        for (uint8_t i = 0; i < WEATHER_FORECAST_DAYS; ++i) {
            const String date = dates[i].as<String>();
            const JsonVariant codeValue = codes[i];
            const JsonVariant maximumValue = maximums[i];
            const JsonVariant minimumValue = minimums[i];
            uint8_t weekday;
            if (!weatherWeekdayFromIsoDate(date.c_str(), weekday) ||
                !(codeValue.is<int>() || codeValue.is<unsigned int>()) ||
                !(maximumValue.is<float>() || maximumValue.is<int>()) ||
                !(minimumValue.is<float>() || minimumValue.is<int>())) {
                return false;
            }
            const int rawCode = codeValue.as<int>();
            if (rawCode < 0 || rawCode > 255) return false;

            parsed[i].maximumC = static_cast<int16_t>(
                lroundf(maximumValue.as<float>()));
            parsed[i].minimumC = static_cast<int16_t>(
                lroundf(minimumValue.as<float>()));
            parsed[i].icon = weatherIconForCode(
                static_cast<uint8_t>(rawCode), true);
            parsed[i].weekday = weekday;
        }

        for (uint8_t i = 0; i < WEATHER_FORECAST_DAYS; ++i) {
            forecast[i] = parsed[i];
        }
        forecastCount = WEATHER_FORECAST_DAYS;
        return true;
    }
};

#endif
