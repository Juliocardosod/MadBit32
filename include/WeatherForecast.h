#ifndef MADBIT_WEATHER_FORECAST_H
#define MADBIT_WEATHER_FORECAST_H

#include <stdint.h>
#include <string.h>

static const uint8_t WEATHER_FORECAST_DAYS = 5;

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

struct WeatherForecastDay {
    int16_t maximumC;
    int16_t minimumC;
    WeatherIcon icon;
    uint8_t weekday;
};

inline WeatherIcon weatherIconForCode(uint8_t code, bool isDay) {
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

inline bool weatherWeekdayFromIsoDate(const char* date, uint8_t& weekday) {
    if (!date || strlen(date) != 10 || date[4] != '-' || date[7] != '-') {
        return false;
    }
    for (uint8_t i = 0; i < 10; ++i) {
        if (i != 4 && i != 7 && (date[i] < '0' || date[i] > '9')) {
            return false;
        }
    }

    const int year = (date[0] - '0') * 1000 + (date[1] - '0') * 100 +
                     (date[2] - '0') * 10 + (date[3] - '0');
    const int month = (date[5] - '0') * 10 + (date[6] - '0');
    const int day = (date[8] - '0') * 10 + (date[9] - '0');
    if (year < 1 || month < 1 || month > 12) return false;

    static const uint8_t daysInMonth[] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    int maximumDay = daysInMonth[month - 1];
    const bool leapYear = year % 4 == 0 &&
                          (year % 100 != 0 || year % 400 == 0);
    if (month == 2 && leapYear) ++maximumDay;
    if (day < 1 || day > maximumDay) return false;

    static const uint8_t monthOffsets[] = {
        0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4
    };
    int adjustedYear = year;
    if (month < 3) --adjustedYear;
    weekday = static_cast<uint8_t>(
        (adjustedYear + adjustedYear / 4 - adjustedYear / 100 +
         adjustedYear / 400 + monthOffsets[month - 1] + day) % 7);
    return true;
}

inline const char* weatherWeekdayLabel(uint8_t weekday) {
    static const char* labels[] = {
        "DOM", "SEG", "TER", "QUA", "QUI", "SEX", "SAB"
    };
    return weekday < 7 ? labels[weekday] : "---";
}

inline const char* weatherDescriptionPt(WeatherIcon icon) {
    switch (icon) {
        case WEATHER_ICON_SUN: return "Ensolarado";
        case WEATHER_ICON_MOON: return "Ceu limpo";
        case WEATHER_ICON_PARTLY_CLOUDY: return "Parcialmente nublado";
        case WEATHER_ICON_CLOUD: return "Nublado";
        case WEATHER_ICON_FOG: return "Neblina";
        case WEATHER_ICON_RAIN: return "Chuva";
        case WEATHER_ICON_SNOW: return "Neve";
        case WEATHER_ICON_THUNDER: return "Tempestade";
        default: return "Sem dados";
    }
}

#endif
