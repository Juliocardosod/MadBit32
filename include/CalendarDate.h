#ifndef MADBIT_CALENDAR_DATE_H
#define MADBIT_CALENDAR_DATE_H

#include <stdint.h>

struct CalendarDate {
    uint16_t year;
    uint8_t month;
    uint8_t day;
};

inline bool calendarIsLeapYear(uint16_t year) {
    return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

inline uint8_t calendarDaysInMonth(uint16_t year, uint8_t month) {
    static const uint8_t days[] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    if (month < 1 || month > 12) return 0;
    if (month == 2 && calendarIsLeapYear(year)) return 29;
    return days[month - 1];
}

inline bool calendarDateIsValid(const CalendarDate& date) {
    return date.year >= 1970 && date.year <= 9998 &&
           date.month >= 1 && date.month <= 12 &&
           date.day >= 1 && date.day <= calendarDaysInMonth(date.year, date.month);
}

// Weekday numbering follows tm_wday: Sunday is 0 and Saturday is 6.
inline uint8_t calendarWeekday(uint16_t year, uint8_t month, uint8_t day) {
    static const uint8_t offsets[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    if (month < 1 || month > 12 || day < 1 ||
        day > calendarDaysInMonth(year, month)) return 0;
    int adjustedYear = year;
    if (month < 3) --adjustedYear;
    return static_cast<uint8_t>(
        (adjustedYear + adjustedYear / 4 - adjustedYear / 100 +
         adjustedYear / 400 + offsets[month - 1] + day) % 7);
}

inline bool calendarAddDays(CalendarDate& date, int offset) {
    if (!calendarDateIsValid(date)) return false;
    CalendarDate next = date;
    while (offset > 0) {
        if (next.day < calendarDaysInMonth(next.year, next.month)) {
            ++next.day;
        } else {
            next.day = 1;
            if (next.month == 12) {
                if (next.year >= 9998) return false;
                ++next.year;
                next.month = 1;
            } else {
                ++next.month;
            }
        }
        --offset;
    }
    while (offset < 0) {
        if (next.day > 1) {
            --next.day;
        } else if (next.month > 1) {
            --next.month;
            next.day = calendarDaysInMonth(next.year, next.month);
        } else {
            if (next.year <= 1970) return false;
            --next.year;
            next.month = 12;
            next.day = 31;
        }
        ++offset;
    }
    date = next;
    return true;
}

inline bool calendarAddMonths(CalendarDate& date, int offset) {
    if (!calendarDateIsValid(date)) return false;
    const int64_t current = static_cast<int64_t>(date.year) * 12 +
                            static_cast<int64_t>(date.month) - 1;
    const int64_t target = current + offset;
    const int64_t minimum = 1970LL * 12;
    const int64_t maximum = 9998LL * 12 + 11;
    if (target < minimum || target > maximum) return false;

    CalendarDate next = {
        static_cast<uint16_t>(target / 12),
        static_cast<uint8_t>(target % 12 + 1),
        date.day
    };
    const uint8_t lastDay = calendarDaysInMonth(next.year, next.month);
    if (next.day > lastDay) next.day = lastDay;
    date = next;
    return true;
}

#endif
