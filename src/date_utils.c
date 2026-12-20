#include "date_utils.h"

#define MIN_YEAR 2000
#define MAX_YEAR 2100

bool isLeapYear(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int daysInMonth(int month, int year)
{
    static const int days[] = {31, 28, 31, 30, 31, 30,
                               31, 31, 30, 31, 30, 31};

    if (month < 1 || month > 12) {
        return 0;
    }
    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    return days[month - 1];
}

bool isValidDate(Date date)
{
    if (date.year < MIN_YEAR || date.year > MAX_YEAR) {
        return false;
    }
    if (date.month < 1 || date.month > 12) {
        return false;
    }
    return date.day >= 1 && date.day <= daysInMonth(date.month, date.year);
}

/* Days since 1 Jan 2000 (which is day 0).
 * Precondition: isValidDate(date) is true. */
long dateToDayNumber(Date date)
{
    long total = 0;

    for (int y = MIN_YEAR; y < date.year; y++) {
        total += isLeapYear(y) ? 366 : 365;
    }
    for (int m = 1; m < date.month; m++) {
        total += daysInMonth(m, date.year);
    }
    total += date.day - 1;

    return total;
}

/* Positive if 'to' is after 'from', negative if before.
 * Precondition: both dates are valid. */
int daysBetween(Date from, Date to)
{
    return (int)(dateToDayNumber(to) - dateToDayNumber(from));
}

/* Steps forward one day at a time, rolling over months and years.
 * Preconditions: start is valid and days >= 0. */
Date addDaysToDate(Date start, int days)
{
    Date result = start;

    while (days > 0) {
        result.day++;
        if (result.day > daysInMonth(result.month, result.year)) {
            result.day = 1;
            result.month++;
            if (result.month > 12) {
                result.month = 1;
                result.year++;
            }
        }
        days--;
    }
    return result;
}
