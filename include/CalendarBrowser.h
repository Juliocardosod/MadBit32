#ifndef MADBIT_CALENDAR_BROWSER_H
#define MADBIT_CALENDAR_BROWSER_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <string.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <time.h>
#include "CalendarDate.h"

class CalendarBrowser {
public:
    enum View { MONTH_VIEW, DAY_VIEW };

    struct Event {
        String title;
        String time;
        String endTime;
        int64_t start;
        int64_t end;
        bool allDay;
    };

    static const uint8_t MAX_EVENTS = 16;

    CalendarBrowser()
        : view_(MONTH_VIEW), selected_{1970, 1, 1}, initialized_(false),
          monthRequestPending_(false), dayRequestPending_(false),
          monthCacheValid_(false), monthCacheYear_(0), monthCacheMonth_(0),
          dayCacheValid_(false), dayCacheYear_(0), dayCacheMonth_(0),
          dayCacheDay_(0), eventCount_(0), firstEvent_(0) {
        for (uint8_t i = 0; i < 32; ++i) eventDays_[i] = 0;
    }

    void open() {
        view_ = MONTH_VIEW;
        firstEvent_ = 0;
        if (!readClock()) {
            initialized_ = false;
            monthRequestPending_ = false;
            status_ = "Aguardando horario NTP";
            return;
        }
        initialized_ = true;
        monthRequestPending_ = true;
        dayRequestPending_ = false;
        dayCacheValid_ = false;
        status_ = "Aguardando mes";
    }

    bool update(const String& endpoint, const String& key, bool connected) {
        if (!initialized_) {
            if (!readClock()) return setStatus("Aguardando horario NTP");
            initialized_ = true;
            monthRequestPending_ = true;
            dayCacheValid_ = false;
            status_ = "Aguardando mes";
            return true;
        }
        if (!endpoint.length() || !key.length()) {
            return setStatus("Faltam credenciais da Agenda");
        }
        if (!connected) return setStatus("Wi-Fi desconectado");

        if (view_ == MONTH_VIEW && monthRequestPending_) {
            monthRequestPending_ = false;
            return fetchMonth(endpoint, key);
        }
        if (view_ == DAY_VIEW && dayRequestPending_) {
            dayRequestPending_ = false;
            return fetchDay(endpoint, key);
        }
        return false;
    }

    bool moveSelectedBy(int dayOffset) {
        CalendarDate next = selected_;
        if (!calendarAddDays(next, dayOffset)) return false;
        selected_ = next;
        firstEvent_ = 0;
        updateSelectionStatus();
        return true;
    }

    bool moveSelectedMonth(int monthOffset) {
        CalendarDate next = selected_;
        if (!calendarAddMonths(next, monthOffset)) return false;
        selected_ = next;
        firstEvent_ = 0;
        updateSelectionStatus();
        return true;
    }

    void enterDayView() {
        view_ = DAY_VIEW;
        firstEvent_ = 0;
        dayRequestPending_ = !hasDay(selected_);
        status_ = dayRequestPending_ ? "Aguardando eventos" : "Eventos em cache";
    }

    void leaveDayView() {
        view_ = MONTH_VIEW;
        firstEvent_ = 0;
        monthRequestPending_ = !hasMonth(selected_.year, selected_.month);
        status_ = monthRequestPending_ ? "Aguardando mes" : "Mes em cache";
    }

    void scrollEvents(int direction) {
        if (view_ != DAY_VIEW || !hasDay(selected_)) return;
        if (direction < 0 && firstEvent_ > 0) --firstEvent_;
        if (direction > 0 && firstEvent_ + 4 < eventCount_) ++firstEvent_;
    }

    void requestRefresh() {
        if (view_ == MONTH_VIEW) {
            monthRequestPending_ = true;
            status_ = "Atualizando mes";
        } else {
            dayRequestPending_ = true;
            status_ = "Atualizando eventos";
        }
    }

    void refreshAfterReconnect() { requestRefresh(); }

    bool networkRequestPending() const {
        return !initialized_ ||
               ((view_ == MONTH_VIEW && monthRequestPending_) ||
                (view_ == DAY_VIEW && dayRequestPending_));
    }

    void mergeNetworkCache(const CalendarBrowser& source) {
        if (!initialized_ && source.initialized_) {
            initialized_ = true;
            selected_ = source.selected_;
            view_ = source.view_;
        }
        if (source.monthCacheValid_) {
            monthCacheValid_ = true;
            monthCacheYear_ = source.monthCacheYear_;
            monthCacheMonth_ = source.monthCacheMonth_;
            memcpy(eventDays_, source.eventDays_, sizeof(eventDays_));
        }
        if (source.dayCacheValid_) {
            dayCacheValid_ = true;
            dayCacheYear_ = source.dayCacheYear_;
            dayCacheMonth_ = source.dayCacheMonth_;
            dayCacheDay_ = source.dayCacheDay_;
            eventCount_ = source.eventCount_;
            for (uint8_t i = 0; i < eventCount_; ++i) {
                events_[i] = source.events_[i];
            }
            if (firstEvent_ + 4 >= eventCount_) {
                firstEvent_ = eventCount_ > 4 ? eventCount_ - 4 : 0;
            }
        }
        const bool sameSelection = view_ == source.view_ &&
            selected_.year == source.selected_.year &&
            selected_.month == source.selected_.month &&
            selected_.day == source.selected_.day;
        if (sameSelection) {
            monthRequestPending_ = source.monthRequestPending_;
            dayRequestPending_ = source.dayRequestPending_;
            status_ = source.status_;
        } else {
            updateSelectionStatus();
        }
    }

    View view() const { return view_; }
    const CalendarDate& selectedDate() const { return selected_; }
    const String& status() const { return status_; }
    bool monthLoaded() const { return hasMonth(selected_.year, selected_.month); }
    bool dayLoaded() const { return hasDay(selected_); }
    uint8_t eventCountForDay(uint8_t day) const {
        return monthLoaded() && day >= 1 && day <= 31 ? eventDays_[day] : 0;
    }
    uint8_t eventCount() const { return hasDay(selected_) ? eventCount_ : 0; }
    uint8_t firstEvent() const { return firstEvent_; }
    const Event* eventAt(uint8_t index) const {
        return hasDay(selected_) && index < eventCount_ ? &events_[index] : nullptr;
    }

private:
    View view_;
    CalendarDate selected_;
    bool initialized_;
    bool monthRequestPending_;
    bool dayRequestPending_;
    bool monthCacheValid_;
    uint16_t monthCacheYear_;
    uint8_t monthCacheMonth_;
    uint8_t eventDays_[32];
    bool dayCacheValid_;
    uint16_t dayCacheYear_;
    uint8_t dayCacheMonth_;
    uint8_t dayCacheDay_;
    Event events_[MAX_EVENTS];
    uint8_t eventCount_;
    uint8_t firstEvent_;
    String status_;

    void updateSelectionStatus() {
        if (view_ == MONTH_VIEW && !hasMonth(selected_.year, selected_.month)) {
            monthRequestPending_ = true;
            status_ = "Aguardando mes";
        } else if (view_ == DAY_VIEW && !hasDay(selected_)) {
            dayRequestPending_ = true;
            status_ = "Aguardando eventos";
        } else if (view_ == MONTH_VIEW) {
            status_ = "Mes em cache";
        } else {
            status_ = "Eventos em cache";
        }
    }

    bool readClock() {
        const time_t now = time(nullptr);
        struct tm local;
        if (now < 1700000000 || !localtime_r(&now, &local)) return false;
        CalendarDate date = {
            static_cast<uint16_t>(local.tm_year + 1900),
            static_cast<uint8_t>(local.tm_mon + 1),
            static_cast<uint8_t>(local.tm_mday)
        };
        if (!calendarDateIsValid(date)) return false;
        selected_ = date;
        return true;
    }

    bool hasMonth(uint16_t year, uint8_t month) const {
        return monthCacheValid_ && monthCacheYear_ == year &&
               monthCacheMonth_ == month;
    }

    bool hasDay(const CalendarDate& date) const {
        return dayCacheValid_ && dayCacheYear_ == date.year &&
               dayCacheMonth_ == date.month && dayCacheDay_ == date.day;
    }

    bool setStatus(const String& next) {
        if (status_ == next) return false;
        status_ = next;
        return true;
    }

    static String monthKey(uint16_t year, uint8_t month) {
        char value[8];
        snprintf(value, sizeof(value), "%04u-%02u",
                 static_cast<unsigned int>(year),
                 static_cast<unsigned int>(month));
        return String(value);
    }

    static String dateKey(const CalendarDate& date) {
        char value[11];
        snprintf(value, sizeof(value), "%04u-%02u-%02u",
                 static_cast<unsigned int>(date.year),
                 static_cast<unsigned int>(date.month),
                 static_cast<unsigned int>(date.day));
        return String(value);
    }

    String requestUrl(const String& endpoint, const String& key,
                      const String& query) const {
        String url = endpoint;
        url += endpoint.indexOf('?') >= 0 ? "&" : "?";
        url += "key=" + key + "&" + query;
        return url;
    }

    bool requestJson(const String& url, DynamicJsonDocument& document) {
        WiFiClientSecure client;
        client.useBuiltinCACertBundle();
        HTTPClient http;
        http.setConnectTimeout(10000);
        http.setTimeout(10000);
        http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
        if (!http.begin(client, url)) {
            status_ = "URL da Agenda invalida";
            return false;
        }
        const int code = http.GET();
        if (code != HTTP_CODE_OK) {
            status_ = String("HTTP ") + String(code);
            http.end();
            return false;
        }
        const String payload = http.getString();
        http.end();
        const DeserializationError error = deserializeJson(document, payload);
        if (error) {
            status_ = "Resposta JSON invalida";
            return false;
        }
        if (!(document["ok"] | false)) {
            status_ = String("Apps Script: ") +
                      String(document["error"] | "resposta recusada");
            return false;
        }
        if ((document["version"] | 0) != 4) {
            status_ = "Atualize e reimplante Code.gs";
            return false;
        }
        return true;
    }

    bool fetchMonth(const String& endpoint, const String& key) {
        DynamicJsonDocument document(4096);
        const String wantedMonth = monthKey(selected_.year, selected_.month);
        if (!requestJson(requestUrl(endpoint, key, "month=" + wantedMonth),
                         document)) return true;
        if (String(document["mode"] | "") != "month" ||
            String(document["month"] | "") != wantedMonth ||
            !document["days"].is<JsonArray>()) {
            status_ = "Resposta de mes invalida";
            return true;
        }
        for (uint8_t i = 0; i < 32; ++i) eventDays_[i] = 0;
        JsonArray days = document["days"].as<JsonArray>();
        for (JsonObject source : days) {
            const uint8_t day = source["day"] | 0;
            const uint16_t count = source["count"] | 0;
            if (day >= 1 && day <= calendarDaysInMonth(selected_.year,
                                                       selected_.month)) {
                eventDays_[day] = count > 255 ? 255 : count;
            }
        }
        monthCacheYear_ = selected_.year;
        monthCacheMonth_ = selected_.month;
        monthCacheValid_ = true;
        status_ = "Mes carregado";
        return true;
    }

    bool fetchDay(const String& endpoint, const String& key) {
        DynamicJsonDocument document(8192);
        const String wantedDate = dateKey(selected_);
        if (!requestJson(requestUrl(endpoint, key, "date=" + wantedDate),
                         document)) return true;
        if (String(document["mode"] | "") != "day" ||
            String(document["date"] | "") != wantedDate ||
            !document["events"].is<JsonArray>()) {
            status_ = "Resposta de dia invalida";
            return true;
        }
        eventCount_ = 0;
        JsonArray sourceEvents = document["events"].as<JsonArray>();
        for (JsonObject source : sourceEvents) {
            if (eventCount_ >= MAX_EVENTS) break;
            Event& event = events_[eventCount_++];
            event.title = source["title"] | "Evento sem titulo";
            event.time = source["time"] | "--:--";
            event.endTime = source["endTime"] | "--:--";
            event.start = source["start"] | static_cast<int64_t>(0);
            event.end = source["end"] | event.start;
            event.allDay = source["allDay"] | false;
        }
        dayCacheYear_ = selected_.year;
        dayCacheMonth_ = selected_.month;
        dayCacheDay_ = selected_.day;
        dayCacheValid_ = true;
        firstEvent_ = 0;
        status_ = eventCount_ ? "Eventos carregados" : "Nenhum evento";
        return true;
    }
};

#endif
