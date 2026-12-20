#include <gtest/gtest.h>
#include "date_utils.h"

static void expectDate(Date actual, int day, int month, int year)
{
    EXPECT_EQ(day, actual.day);
    EXPECT_EQ(month, actual.month);
    EXPECT_EQ(year, actual.year);
}

/* ---- isLeapYear ---- */
TEST(LeapYearTest, DivisibleByFourIsLeap)        { EXPECT_TRUE(isLeapYear(2028)); }
TEST(LeapYearTest, CenturyYearIsNotLeap)         { EXPECT_FALSE(isLeapYear(2100)); }
TEST(LeapYearTest, DivisibleBy400IsLeap)         { EXPECT_TRUE(isLeapYear(2000)); }
TEST(LeapYearTest, OrdinaryYearIsNotLeap)        { EXPECT_FALSE(isLeapYear(2027)); }

/* ---- daysInMonth ---- */
TEST(DaysInMonthTest, FebruaryInLeapYear)        { EXPECT_EQ(29, daysInMonth(2, 2028)); }
TEST(DaysInMonthTest, FebruaryInNormalYear)      { EXPECT_EQ(28, daysInMonth(2, 2027)); }
TEST(DaysInMonthTest, ThirtyOneDayMonth)         { EXPECT_EQ(31, daysInMonth(12, 2026)); }
TEST(DaysInMonthTest, InvalidMonthReturnsZero)   { EXPECT_EQ(0, daysInMonth(13, 2026)); }

/* ---- isValidDate ---- */
TEST(ValidDateTest, NormalDateIsValid)           { EXPECT_TRUE(isValidDate({15, 6, 2026})); }
TEST(ValidDateTest, LeapDayInLeapYearIsValid)    { EXPECT_TRUE(isValidDate({29, 2, 2028})); }
TEST(ValidDateTest, LeapDayInNormalYearInvalid)  { EXPECT_FALSE(isValidDate({29, 2, 2027})); }
TEST(ValidDateTest, DayTooLargeForMonthInvalid)  { EXPECT_FALSE(isValidDate({31, 4, 2026})); }
TEST(ValidDateTest, ZeroDayInvalid)              { EXPECT_FALSE(isValidDate({0, 1, 2026})); }
TEST(ValidDateTest, MonthThirteenInvalid)        { EXPECT_FALSE(isValidDate({1, 13, 2026})); }
TEST(ValidDateTest, YearBeforeRangeInvalid)      { EXPECT_FALSE(isValidDate({1, 1, 1999})); }
TEST(ValidDateTest, YearAfterRangeInvalid)       { EXPECT_FALSE(isValidDate({1, 1, 2101})); }

/* ---- daysBetween ---- */
TEST(DaysBetweenTest, SameDateIsZero)            { EXPECT_EQ(0, daysBetween({1, 1, 2026}, {1, 1, 2026})); }
TEST(DaysBetweenTest, NextDayIsOne)              { EXPECT_EQ(1, daysBetween({1, 1, 2026}, {2, 1, 2026})); }
TEST(DaysBetweenTest, AcrossLeapDay)             { EXPECT_EQ(2, daysBetween({28, 2, 2028}, {1, 3, 2028})); }
TEST(DaysBetweenTest, AcrossYearEnd)             { EXPECT_EQ(1, daysBetween({31, 12, 2026}, {1, 1, 2027})); }
TEST(DaysBetweenTest, WholeNormalYear)           { EXPECT_EQ(365, daysBetween({1, 1, 2026}, {1, 1, 2027})); }
TEST(DaysBetweenTest, WholeLeapYear)             { EXPECT_EQ(366, daysBetween({1, 1, 2028}, {1, 1, 2029})); }
TEST(DaysBetweenTest, EarlierMinusLaterIsNegative) { EXPECT_EQ(-1, daysBetween({2, 1, 2026}, {1, 1, 2026})); }

/* ---- addDaysToDate ---- */
TEST(AddDaysTest, ZeroDaysReturnsSameDate)       { expectDate(addDaysToDate({10, 9, 2026}, 0), 10, 9, 2026); }
TEST(AddDaysTest, NinetyDaysIntoNextMonths)      { expectDate(addDaysToDate({10, 9, 2026}, 90), 9, 12, 2026); }
TEST(AddDaysTest, RollsOverYearEnd)              { expectDate(addDaysToDate({31, 12, 2026}, 1), 1, 1, 2027); }
TEST(AddDaysTest, LandsOnLeapDay)                { expectDate(addDaysToDate({28, 2, 2028}, 1), 29, 2, 2028); }
TEST(AddDaysTest, SkipsFeb29InNormalYear)        { expectDate(addDaysToDate({28, 2, 2027}, 1), 1, 3, 2027); }
