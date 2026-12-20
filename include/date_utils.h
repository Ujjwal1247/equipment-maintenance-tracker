#ifndef DATE_UTILS_H
#define DATE_UTILS_H

#include <stdbool.h>

typedef struct {
    int day;
    int month;
    int year;
} Date;

#ifdef __cplusplus
extern "C" {
#endif

bool isLeapYear(int year);
int  daysInMonth(int month, int year);
bool isValidDate(Date date);
long dateToDayNumber(Date date);
int  daysBetween(Date from, Date to);
Date addDaysToDate(Date start, int days);

#ifdef __cplusplus
}
#endif

#endif /* DATE_UTILS_H */
