#include <cassert>
#include "CalendarDate.h"

int main() {
    assert(calendarIsLeapYear(2000));
    assert(!calendarIsLeapYear(1900));
    assert(calendarDaysInMonth(2024, 2) == 29);
    assert(calendarDaysInMonth(2025, 2) == 28);
    assert(calendarDaysInMonth(2025, 13) == 0);

    // 2024-01-01 was Monday; weekdays use Sunday = 0.
    assert(calendarWeekday(2024, 1, 1) == 1);
    assert(calendarWeekday(2024, 2, 29) == 4);
    assert(calendarWeekday(2024, 13, 1) == 0);

    CalendarDate date = {2024, 2, 29};
    assert(calendarAddDays(date, 1));
    assert(date.year == 2024 && date.month == 3 && date.day == 1);
    assert(calendarAddDays(date, -1));
    assert(date.year == 2024 && date.month == 2 && date.day == 29);

    assert(calendarAddMonths(date, 1));
    assert(date.year == 2024 && date.month == 3 && date.day == 29);
    date = {2025, 1, 31};
    assert(calendarAddMonths(date, 1));
    assert(date.year == 2025 && date.month == 2 && date.day == 28);
    assert(calendarAddMonths(date, -1));
    assert(date.year == 2025 && date.month == 1 && date.day == 28);

    date = {1970, 1, 1};
    assert(!calendarAddDays(date, -1));
    assert(date.year == 1970 && date.month == 1 && date.day == 1);
    assert(!calendarAddMonths(date, -1));
    assert(date.year == 1970 && date.month == 1 && date.day == 1);

    date = {9998, 12, 31};
    assert(!calendarAddDays(date, 1));
    assert(date.year == 9998 && date.month == 12 && date.day == 31);
    assert(!calendarAddMonths(date, 1));
    assert(date.year == 9998 && date.month == 12 && date.day == 31);
}
