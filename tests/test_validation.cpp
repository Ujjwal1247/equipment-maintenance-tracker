#include <gtest/gtest.h>
#include <string>
#include "validation.h"
#include "equipment.h"

/* ---- validateEquipmentId ---- */
TEST(IdTest, TypicalIdIsValid)        { EXPECT_EQ(RESULT_OK, validateEquipmentId("CNC-01")); }
TEST(IdTest, SingleCharacterIsValid)  { EXPECT_EQ(RESULT_OK, validateEquipmentId("A")); }
TEST(IdTest, NineCharactersIsMaximum) { EXPECT_EQ(RESULT_OK, validateEquipmentId("ABCDEFGH1")); }
TEST(IdTest, TenCharactersTooLong)    { EXPECT_EQ(RESULT_INVALID_INPUT, validateEquipmentId("ABCDEFGHI1")); }
TEST(IdTest, EmptyIdRejected)         { EXPECT_EQ(RESULT_INVALID_INPUT, validateEquipmentId("")); }
TEST(IdTest, NullIdRejected)          { EXPECT_EQ(RESULT_NULL_POINTER, validateEquipmentId(NULL)); }
TEST(IdTest, SpaceRejected)           { EXPECT_EQ(RESULT_INVALID_INPUT, validateEquipmentId("CNC 01")); }
TEST(IdTest, UnderscoreRejected)      { EXPECT_EQ(RESULT_INVALID_INPUT, validateEquipmentId("CNC_01")); }
TEST(IdTest, PipeRejected)            { EXPECT_EQ(RESULT_INVALID_INPUT, validateEquipmentId("CNC|01")); }

/* ---- validateEquipmentName ---- */
TEST(NameTest, TypicalNameIsValid)    { EXPECT_EQ(RESULT_OK, validateEquipmentName("CNC Lathe")); }
TEST(NameTest, MaxLengthIsValid) {
    std::string name(NAME_LENGTH - 1, 'A');
    EXPECT_EQ(RESULT_OK, validateEquipmentName(name.c_str()));
}
TEST(NameTest, TooLongRejected) {
    std::string name(NAME_LENGTH, 'A');
    EXPECT_EQ(RESULT_INVALID_INPUT, validateEquipmentName(name.c_str()));
}
TEST(NameTest, EmptyNameRejected)     { EXPECT_EQ(RESULT_INVALID_INPUT, validateEquipmentName("")); }
TEST(NameTest, OnlySpacesRejected)    { EXPECT_EQ(RESULT_INVALID_INPUT, validateEquipmentName("   ")); }
TEST(NameTest, PipeRejected)          { EXPECT_EQ(RESULT_INVALID_INPUT, validateEquipmentName("Pump|2")); }

/* ---- validateServiceInterval ---- */
TEST(IntervalTest, OneDayIsMinimum)   { EXPECT_EQ(RESULT_OK, validateServiceInterval(1)); }
TEST(IntervalTest, NinetyDaysIsValid) { EXPECT_EQ(RESULT_OK, validateServiceInterval(90)); }
TEST(IntervalTest, Year365IsMaximum)  { EXPECT_EQ(RESULT_OK, validateServiceInterval(365)); }
TEST(IntervalTest, ZeroRejected)      { EXPECT_EQ(RESULT_INVALID_INPUT, validateServiceInterval(0)); }
TEST(IntervalTest, NegativeRejected)  { EXPECT_EQ(RESULT_INVALID_INPUT, validateServiceInterval(-5)); }
TEST(IntervalTest, Day366Rejected)    { EXPECT_EQ(RESULT_INVALID_INPUT, validateServiceInterval(366)); }

/* ---- parseInteger ---- */
TEST(ParseIntegerTest, ValidNumber) {
    int value = 0;
    EXPECT_EQ(RESULT_OK, parseInteger("42", &value));
    EXPECT_EQ(42, value);
}
TEST(ParseIntegerTest, NegativeNumber) {
    int value = 0;
    EXPECT_EQ(RESULT_OK, parseInteger("-7", &value));
    EXPECT_EQ(-7, value);
}
TEST(ParseIntegerTest, Zero) {
    int value = 99;
    EXPECT_EQ(RESULT_OK, parseInteger("0", &value));
    EXPECT_EQ(0, value);
}
TEST(ParseIntegerTest, EmptyRejected) {
    int value = 0;
    EXPECT_EQ(RESULT_INVALID_INPUT, parseInteger("", &value));
}
TEST(ParseIntegerTest, LettersRejected) {
    int value = 0;
    EXPECT_EQ(RESULT_INVALID_INPUT, parseInteger("abc", &value));
}
TEST(ParseIntegerTest, TrailingJunkRejected) {
    int value = 0;
    EXPECT_EQ(RESULT_INVALID_INPUT, parseInteger("12abc", &value));
}
TEST(ParseIntegerTest, DecimalRejected) {
    int value = 0;
    EXPECT_EQ(RESULT_INVALID_INPUT, parseInteger("3.5", &value));
}
TEST(ParseIntegerTest, OverflowRejected) {
    int value = 0;
    EXPECT_EQ(RESULT_INVALID_INPUT, parseInteger("99999999999", &value));
}
TEST(ParseIntegerTest, NullTextRejected) {
    int value = 0;
    EXPECT_EQ(RESULT_NULL_POINTER, parseInteger(NULL, &value));
}
TEST(ParseIntegerTest, NullOutputRejected) {
    EXPECT_EQ(RESULT_NULL_POINTER, parseInteger("5", NULL));
}
