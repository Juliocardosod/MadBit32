#include <cassert>
#include <cstring>
#include "WeatherForecast.h"

int main() {
    assert(WEATHER_FORECAST_DAYS == 5);
    assert(weatherIconForCode(0, true) == WEATHER_ICON_SUN);
    assert(weatherIconForCode(0, false) == WEATHER_ICON_MOON);
    assert(weatherIconForCode(2, true) == WEATHER_ICON_PARTLY_CLOUDY);
    assert(weatherIconForCode(45, true) == WEATHER_ICON_FOG);
    assert(weatherIconForCode(61, true) == WEATHER_ICON_RAIN);
    assert(weatherIconForCode(71, true) == WEATHER_ICON_SNOW);
    assert(weatherIconForCode(95, true) == WEATHER_ICON_THUNDER);
    assert(weatherIconForCode(99, true) == WEATHER_ICON_THUNDER);
    assert(weatherIconForCode(4, true) == WEATHER_ICON_UNKNOWN);

    uint8_t weekday = 255;
    assert(weatherWeekdayFromIsoDate("2026-10-29", weekday));
    assert(weekday == 4);
    assert(strcmp(weatherWeekdayLabel(weekday), "QUI") == 0);
    assert(weatherWeekdayFromIsoDate("2027-01-01", weekday));
    assert(weekday == 5);
    assert(strcmp(weatherWeekdayLabel(weekday), "SEX") == 0);
    assert(weatherWeekdayFromIsoDate("2024-02-29", weekday));
    assert(weekday == 4);
    assert(!weatherWeekdayFromIsoDate("2025-02-29", weekday));
    assert(!weatherWeekdayFromIsoDate("2026-13-01", weekday));
    assert(!weatherWeekdayFromIsoDate("2026/10/29", weekday));
    assert(!weatherWeekdayFromIsoDate("", weekday));
    assert(!weatherWeekdayFromIsoDate(nullptr, weekday));
    assert(strcmp(weatherWeekdayLabel(7), "---") == 0);

    assert(strcmp(weatherDescriptionPt(WEATHER_ICON_RAIN), "Chuva") == 0);
    assert(strcmp(weatherDescriptionPt(WEATHER_ICON_UNKNOWN), "Sem dados") == 0);
}
