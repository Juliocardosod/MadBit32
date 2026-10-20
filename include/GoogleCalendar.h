#ifndef MADBIT_GOOGLE_CALENDAR_H
#define MADBIT_GOOGLE_CALENDAR_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <time.h>

class GoogleCalendar {
public:
    struct Event {
        String title;
        String time;
        int64_t start;
        int64_t end;
        bool allDay;
    };

    static const uint8_t MAX_EVENTS = 16;

    GoogleCalendar() : lastPoll_(0), lastAttempt_(0), lastClockAttempt_(0),
                       lastNotifiedStart_(0), eventCount_(0),
                       clockRequested_(false), fetched_(false),
                       revision_(0), eventDayKey_(-1) {}

    String update(const String& endpoint, const String& key,
                  bool enabled, bool connected, uint8_t intervalMinutes,
                  uint32_t nowMs) {
        activeEventTitle_ = "";
        if (!enabled || !endpoint.length() || !key.length()) return String();

        const time_t beforeSync = time(nullptr);
        if (connected && (!clockRequested_ ||
            (beforeSync < 1700000000 &&
             nowMs - lastClockAttempt_ >= 30000UL))) {
            configTzTime("BRT3", "pool.ntp.org", "time.google.com");
            clockRequested_ = true;
            lastClockAttempt_ = nowMs;
        }

        const time_t now = time(nullptr);
        int32_t todayKey = -1;
        if (now >= 1700000000) {
            struct tm localNow;
            if (localtime_r(&now, &localNow)) {
                todayKey = (localNow.tm_year + 1900) * 366 + localNow.tm_yday;
            }
        }
        const uint32_t intervalMs = static_cast<uint32_t>(intervalMinutes) * 60000UL;
        const bool pollDue = !fetched_ || nowMs - lastPoll_ >= intervalMs ||
                             (todayKey >= 0 && todayKey != eventDayKey_);
        const bool retryDue = !lastAttempt_ || nowMs - lastAttempt_ >= 15000UL;
        if (connected && pollDue && retryDue) {
            lastAttempt_ = nowMs;
            if (poll(endpoint, key)) {
                lastPoll_ = nowMs;
                fetched_ = true;
                eventDayKey_ = todayKey;
            }
        }

        if (now < 1700000000) return String();
        const int64_t nowEpochMs = static_cast<int64_t>(now) * 1000LL;
        for (uint8_t i = 0; i < eventCount_; ++i) {
            const Event& event = events_[i];
            if (event.start <= nowEpochMs && event.end > nowEpochMs) {
                activeEventTitle_ = event.title;
            }
            const int64_t delta = event.start - nowEpochMs;
            if (event.allDay || delta < -180000LL || delta > 600000LL ||
                event.start == lastNotifiedStart_) continue;
            lastNotifiedStart_ = event.start;
            return String("Agenda: ") + event.title;
        }
        return String();
    }

    const String& activeEventTitle() const { return activeEventTitle_; }
    uint8_t eventCount() const { return eventCount_; }
    const Event& eventAt(uint8_t index) const { return events_[index]; }
    bool fetched() const { return fetched_; }
    bool hasEventsToday() const { return fetched_ && eventCount_ > 0; }
    uint32_t lastPoll() const { return lastPoll_; }
    uint32_t revision() const { return revision_; }
    void requestRefresh() {
        fetched_ = false;
        lastPoll_ = 0;
        lastAttempt_ = 0;
        lastError_ = "Atualizando agenda...";
    }
    String statusMessage(bool enabled, bool connected, bool configured) const {
        if (!configured) return "Falta URL/chave em CalendarConfig.h";
        if (!enabled) return "Agenda desativada no menu";
        if (!connected) return "Wi-Fi desconectado";
        if (fetched_) return "Agenda sincronizada; veja Eventos de hoje";
        return lastError_.length() ? lastError_ : String("Conectando a agenda...");
    }

private:
    uint32_t lastPoll_;
    uint32_t lastAttempt_;
    uint32_t lastClockAttempt_;
    int64_t lastNotifiedStart_;
    Event events_[MAX_EVENTS];
    String activeEventTitle_;
    uint8_t eventCount_;
    bool clockRequested_;
    bool fetched_;
    uint32_t revision_;
    int32_t eventDayKey_;
    String lastError_;

    bool poll(const String& endpoint, const String& key) {
        String url = endpoint;
        url += endpoint.indexOf('?') >= 0 ? "&key=" : "?key=";
        url += key;

        WiFiClientSecure client;
        client.setInsecure();
        HTTPClient http;
        http.setTimeout(10000);
        http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
        if (!http.begin(client, url)) {
            lastError_ = "URL da Agenda invalida";
            return false;
        }
        const int status = http.GET();
        if (status != HTTP_CODE_OK) {
            Serial.printf("[agenda] HTTP %d\n", status);
            lastError_ = String("HTTP ") + String(status) + " " +
                         HTTPClient::errorToString(status);
            http.end();
            return false;
        }

        const String payload = http.getString();
        http.end();
        DynamicJsonDocument document(8192);
        const DeserializationError error = deserializeJson(document, payload);
        if (error) {
            lastError_ = "Resposta JSON invalida";
            Serial.println("[agenda] JSON invalido");
            return false;
        }
        if (!(document["ok"] | false)) {
            lastError_ = String("Apps Script: ") +
                         String(document["error"] | "resposta recusada");
            Serial.printf("[agenda] %s\n", lastError_.c_str());
            return false;
        }
        if ((document["version"] | 0) != 2) {
            lastError_ = "Atualize e reimplante Code.gs";
            Serial.println("[agenda] Implantacao antiga: API v2 necessaria");
            return false;
        }

        eventCount_ = 0;
        JsonArray events = document["events"].as<JsonArray>();
        for (JsonObject source : events) {
            if (eventCount_ >= MAX_EVENTS) break;
            Event& event = events_[eventCount_++];
            event.title = source["title"] | "Evento sem titulo";
            event.time = source["time"] | "--:--";
            event.start = source["start"] | static_cast<int64_t>(0);
            event.end = source["end"] | event.start;
            event.allDay = source["allDay"] | false;
        }
        Serial.printf("[agenda] %u evento(s) recebido(s)\n", eventCount_);
        lastError_ = "";
        ++revision_;
        return true;
    }
};

#endif
