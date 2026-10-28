#ifndef MADBIT_GOOGLE_CALENDAR_H
#define MADBIT_GOOGLE_CALENDAR_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <time.h>

// Certificado raiz publico do Google Trust Services usado para validar o
// HTTPS do Apps Script. Nao e uma credencial privada.
static const char GOOGLE_CALENDAR_ROOT_CA[] =
    "-----BEGIN CERTIFICATE-----\n"
    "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\n"
    "bP6MvPJwNQzcmRk13NfIRmPVNnGuV/u3gm3c\n"
    "-----END CERTIFICATE-----\n";

class GoogleCalendar {
public:
    struct Event {
        String title;
        String time;
        String endTime;
        int64_t start;
        int64_t end;
        bool allDay;
    };

    static const uint8_t MAX_EVENTS = 16;

    GoogleCalendar() : lastPoll_(0), lastAttempt_(0), lastClockAttempt_(0),
                       eventCount_(0),
                       clockRequested_(false), fetched_(false),
                       revision_(0), eventDayKey_(-1),
                       internetStatusKnown_(false), internetReachable_(false),
                       internetCheckAt_(0) {}

    void update(const String& endpoint, const String& key,
                bool enabled, bool connected, uint8_t intervalMinutes,
                uint32_t nowMs) {
        activeEventMessage_ = "";
        if (!enabled || !endpoint.length() || !key.length()) return;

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

        if (now < 1700000000) return;
        const int64_t nowEpochMs = static_cast<int64_t>(now) * 1000LL;
        for (uint8_t i = 0; i < eventCount_; ++i) {
            const Event& event = events_[i];
            if (event.start <= nowEpochMs && event.end > nowEpochMs) {
                activeEventMessage_ = event.allDay
                    ? String("Dia todo: ") + event.title
                    : event.time + "-" + event.endTime + " " + event.title;
                break;
            }
        }
    }

    const String& activeEventMessage() const { return activeEventMessage_; }
    uint8_t eventCount() const { return eventCount_; }
    const Event& eventAt(uint8_t index) const { return events_[index]; }
    bool fetched() const { return fetched_; }
    bool hasRelevantEvents() const {
        if (!fetched_) return false;
        const time_t now = time(nullptr);
        if (now < 1700000000) return false;
        const int64_t nowEpochMs = static_cast<int64_t>(now) * 1000LL;
        for (uint8_t i = 0; i < eventCount_; ++i) {
            if (events_[i].end > nowEpochMs) return true;
        }
        return false;
    }
    bool hasEventsToday() const {
        const time_t now = time(nullptr);
        if (now < 1700000000) return false;
        struct tm today;
        if (!localtime_r(&now, &today)) return false;
        for (uint8_t i = 0; i < eventCount_; ++i) {
            time_t start = static_cast<time_t>(events_[i].start / 1000LL);
            struct tm eventDay;
            if (localtime_r(&start, &eventDay) &&
                eventDay.tm_year == today.tm_year &&
                eventDay.tm_yday == today.tm_yday) {
                return true;
            }
        }
        return false;
    }
    const Event* nextEventWithin(uint8_t minutes) const {
        const time_t now = time(nullptr);
        if (now < 1700000000) return nullptr;
        const int64_t nowEpochMs = static_cast<int64_t>(now) * 1000LL;
        const int64_t windowMs = static_cast<int64_t>(minutes) * 60000LL;
        const Event* next = nullptr;
        for (uint8_t i = 0; i < eventCount_; ++i) {
            const Event& event = events_[i];
            if (event.allDay || event.start <= nowEpochMs ||
                event.start - nowEpochMs > windowMs) {
                continue;
            }
            if (!next || event.start < next->start) next = &event;
        }
        return next;
    }
    uint32_t lastPoll() const { return lastPoll_; }
    uint32_t revision() const { return revision_; }
    bool internetStatusKnown() const { return internetStatusKnown_; }
    bool internetReachable() const { return internetReachable_; }
    uint32_t internetCheckAt() const { return internetCheckAt_; }
    void requestRefresh() {
        fetched_ = false;
        lastPoll_ = 0;
        lastAttempt_ = 0;
        lastError_ = "Atualizando agenda...";
    }
    void refreshAfterReconnect() {
        lastPoll_ = 0;
        lastAttempt_ = 0;
    }
    String statusMessage(bool enabled, bool connected, bool configured) const {
        if (!configured) return "Falta URL/chave na configuracao do build";
        if (!enabled) return "Agenda desativada no menu";
        if (!connected) return "Wi-Fi desconectado";
        if (fetched_) return "Agenda sincronizada; veja Eventos de hoje";
        return lastError_.length() ? lastError_ : String("Conectando a agenda...");
    }

private:
    uint32_t lastPoll_;
    uint32_t lastAttempt_;
    uint32_t lastClockAttempt_;
    Event events_[MAX_EVENTS];
    String activeEventMessage_;
    uint8_t eventCount_;
    bool clockRequested_;
    bool fetched_;
    uint32_t revision_;
    int32_t eventDayKey_;
    String lastError_;
    bool internetStatusKnown_;
    bool internetReachable_;
    uint32_t internetCheckAt_;

    void recordInternetCheck(bool reachable) {
        internetStatusKnown_ = true;
        internetReachable_ = reachable;
        internetCheckAt_ = millis();
    }

    bool poll(const String& endpoint, const String& key) {
        String url = endpoint;
        url += endpoint.indexOf('?') >= 0 ? "&key=" : "?key=";
        url += key;

        WiFiClientSecure client;
        client.setCACert(GOOGLE_CALENDAR_ROOT_CA);
        client.setTimeout(1500);
        HTTPClient http;
        http.setConnectTimeout(1500);
        http.setTimeout(1500);
        http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
        if (!http.begin(client, url)) {
            lastError_ = "URL da Agenda invalida";
            return false;
        }
        const int status = http.GET();
        // Qualquer resposta HTTP confirma acesso à internet, mesmo que o
        // Apps Script responda com erro de configuração ou autorização.
        recordInternetCheck(status > 0);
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
        if ((document["version"] | 0) != 3) {
            lastError_ = "Atualize e reimplante Code.gs";
            Serial.println("[agenda] Implantacao antiga: API v3 necessaria");
            return false;
        }

        eventCount_ = 0;
        JsonArray events = document["events"].as<JsonArray>();
        for (JsonObject source : events) {
            if (eventCount_ >= MAX_EVENTS) break;
            Event& event = events_[eventCount_++];
            event.title = source["title"] | "Evento sem titulo";
            event.time = source["time"] | "--:--";
            event.endTime = source["endTime"] | "--:--";
            event.start = source["start"] | static_cast<int64_t>(0);
            event.end = source["end"] | event.start;
            event.allDay = source["allDay"] | false;
        }
        lastError_ = "";
        ++revision_;
        return true;
    }
};

#endif
