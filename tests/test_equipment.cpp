#include <gtest/gtest.h>
#include <cstdio>
#include <cstring>
#include "equipment.h"

static Equipment makeEquipment(const char *id,
                               const char *name = "Test Machine",
                               Date lastService = {10, 9, 2026},
                               int interval = 90)
{
    Equipment e;
    std::memset(&e, 0, sizeof e);
    std::snprintf(e.id, sizeof e.id, "%s", id);
    std::snprintf(e.name, sizeof e.name, "%s", name);
    e.lastServiceDate = lastService;
    e.serviceIntervalDays = interval;
    return e;
}

class EquipmentListTest : public ::testing::Test {
protected:
    EquipmentList list;

    void SetUp() override { initEquipmentList(&list); }

    /* Adds machines E-0000, E-0001, ... */
    void fillWith(int howMany)
    {
        for (int i = 0; i < howMany; i++) {
            char id[16];
            std::snprintf(id, sizeof id, "E-%04d", i);
            Equipment e = makeEquipment(id);
            ASSERT_EQ(RESULT_OK, addEquipment(&list, &e));
        }
    }
};

/* ---- initEquipmentList ---- */
TEST_F(EquipmentListTest, InitSetsCountToZero)
{
    list.count = 55;
    initEquipmentList(&list);
    EXPECT_EQ(0, list.count);
}

/* ---- addEquipment ---- */
TEST_F(EquipmentListTest, AddAcceptsValidItem)
{
    Equipment e = makeEquipment("CNC-01");
    EXPECT_EQ(RESULT_OK, addEquipment(&list, &e));
    EXPECT_EQ(1, list.count);
}

TEST_F(EquipmentListTest, AddStoresAllFields)
{
    Equipment e = makeEquipment("CNC-01", "CNC Lathe", {5, 3, 2026}, 120);
    ASSERT_EQ(RESULT_OK, addEquipment(&list, &e));

    EXPECT_STREQ("CNC-01", list.items[0].id);
    EXPECT_STREQ("CNC Lathe", list.items[0].name);
    EXPECT_EQ(5, list.items[0].lastServiceDate.day);
    EXPECT_EQ(3, list.items[0].lastServiceDate.month);
    EXPECT_EQ(2026, list.items[0].lastServiceDate.year);
    EXPECT_EQ(120, list.items[0].serviceIntervalDays);
}

TEST_F(EquipmentListTest, AddRejectsDuplicateId)
{
    Equipment first = makeEquipment("CNC-01");
    Equipment second = makeEquipment("CNC-01", "Another Machine");
    ASSERT_EQ(RESULT_OK, addEquipment(&list, &first));

    EXPECT_EQ(RESULT_DUPLICATE, addEquipment(&list, &second));
    EXPECT_EQ(1, list.count);
}

TEST_F(EquipmentListTest, AddRejectsInvalidId)
{
    Equipment e = makeEquipment("BAD ID");
    EXPECT_EQ(RESULT_INVALID_INPUT, addEquipment(&list, &e));
    EXPECT_EQ(0, list.count);
}

TEST_F(EquipmentListTest, AddRejectsInvalidName)
{
    Equipment e = makeEquipment("CNC-01", "Bad|Name");
    EXPECT_EQ(RESULT_INVALID_INPUT, addEquipment(&list, &e));
    EXPECT_EQ(0, list.count);
}

TEST_F(EquipmentListTest, AddRejectsInvalidInterval)
{
    Equipment e = makeEquipment("CNC-01", "CNC Lathe", {10, 9, 2026}, 0);
    EXPECT_EQ(RESULT_INVALID_INPUT, addEquipment(&list, &e));
    EXPECT_EQ(0, list.count);
}

TEST_F(EquipmentListTest, AddRejectsInvalidDate)
{
    Equipment e = makeEquipment("CNC-01", "CNC Lathe", {31, 4, 2026}, 90);
    EXPECT_EQ(RESULT_INVALID_INPUT, addEquipment(&list, &e));
    EXPECT_EQ(0, list.count);
}

TEST_F(EquipmentListTest, AddRejectsNullList)
{
    Equipment e = makeEquipment("CNC-01");
    EXPECT_EQ(RESULT_NULL_POINTER, addEquipment(NULL, &e));
}

TEST_F(EquipmentListTest, AddRejectsNullItem)
{
    EXPECT_EQ(RESULT_NULL_POINTER, addEquipment(&list, NULL));
}

TEST_F(EquipmentListTest, AddAcceptsHundredthItem)
{
    fillWith(MAX_EQUIPMENT - 1);
    Equipment last = makeEquipment("LAST-01");
    EXPECT_EQ(RESULT_OK, addEquipment(&list, &last));
    EXPECT_EQ(MAX_EQUIPMENT, list.count);
}

TEST_F(EquipmentListTest, AddRejectsItemWhenStorageFull)
{
    fillWith(MAX_EQUIPMENT);
    Equipment extra = makeEquipment("EXTRA-01");
    EXPECT_EQ(RESULT_STORAGE_FULL, addEquipment(&list, &extra));
    EXPECT_EQ(MAX_EQUIPMENT, list.count);
}

/* ---- findEquipmentById ---- */
TEST_F(EquipmentListTest, FindLocatesExistingItem)
{
    fillWith(3);
    int index = -1;
    EXPECT_EQ(RESULT_OK, findEquipmentById(&list, "E-0001", &index));
    EXPECT_EQ(1, index);
}

TEST_F(EquipmentListTest, FindReportsMissingId)
{
    fillWith(3);
    int index = -1;
    EXPECT_EQ(RESULT_NOT_FOUND, findEquipmentById(&list, "NOPE-1", &index));
}

TEST_F(EquipmentListTest, FindInEmptyListReportsNotFound)
{
    int index = -1;
    EXPECT_EQ(RESULT_NOT_FOUND, findEquipmentById(&list, "CNC-01", &index));
}

TEST_F(EquipmentListTest, FindRejectsNullList)
{
    int index = -1;
    EXPECT_EQ(RESULT_NULL_POINTER, findEquipmentById(NULL, "CNC-01", &index));
}

TEST_F(EquipmentListTest, FindRejectsNullId)
{
    int index = -1;
    EXPECT_EQ(RESULT_NULL_POINTER, findEquipmentById(&list, NULL, &index));
}

TEST_F(EquipmentListTest, FindRejectsNullIndexOutput)
{
    EXPECT_EQ(RESULT_NULL_POINTER, findEquipmentById(&list, "CNC-01", NULL));
}

TEST_F(EquipmentListTest, FindIsCaseSensitive)
{
    Equipment e = makeEquipment("CNC-01");
    ASSERT_EQ(RESULT_OK, addEquipment(&list, &e));
    int index = -1;
    EXPECT_EQ(RESULT_NOT_FOUND, findEquipmentById(&list, "cnc-01", &index));
}

/* ---- removeEquipment ---- */
TEST_F(EquipmentListTest, RemoveMiddleItemShiftsOthersUp)
{
    fillWith(3);
    ASSERT_EQ(RESULT_OK, removeEquipment(&list, "E-0001"));

    EXPECT_EQ(2, list.count);
    EXPECT_STREQ("E-0000", list.items[0].id);
    EXPECT_STREQ("E-0002", list.items[1].id);
}

TEST_F(EquipmentListTest, RemoveOnlyItemLeavesEmptyList)
{
    fillWith(1);
    EXPECT_EQ(RESULT_OK, removeEquipment(&list, "E-0000"));
    EXPECT_EQ(0, list.count);
}

TEST_F(EquipmentListTest, RemoveReportsMissingId)
{
    fillWith(2);
    EXPECT_EQ(RESULT_NOT_FOUND, removeEquipment(&list, "NOPE-1"));
    EXPECT_EQ(2, list.count);
}

TEST_F(EquipmentListTest, RemoveRejectsNullList)
{
    EXPECT_EQ(RESULT_NULL_POINTER, removeEquipment(NULL, "CNC-01"));
}

TEST_F(EquipmentListTest, RemoveRejectsNullId)
{
    EXPECT_EQ(RESULT_NULL_POINTER, removeEquipment(&list, NULL));
}

/* ---- recordService ---- */
TEST_F(EquipmentListTest, RecordServiceUpdatesDate)
{
    Equipment e = makeEquipment("CNC-01", "CNC Lathe", {10, 9, 2026}, 90);
    ASSERT_EQ(RESULT_OK, addEquipment(&list, &e));

    Date newDate = {15, 12, 2026};
    EXPECT_EQ(RESULT_OK, recordService(&list, "CNC-01", newDate));
    EXPECT_EQ(15, list.items[0].lastServiceDate.day);
    EXPECT_EQ(12, list.items[0].lastServiceDate.month);
    EXPECT_EQ(2026, list.items[0].lastServiceDate.year);
}

TEST_F(EquipmentListTest, RecordServiceKeepsOtherFields)
{
    Equipment e = makeEquipment("CNC-01", "CNC Lathe", {10, 9, 2026}, 90);
    ASSERT_EQ(RESULT_OK, addEquipment(&list, &e));

    ASSERT_EQ(RESULT_OK, recordService(&list, "CNC-01", {15, 12, 2026}));
    EXPECT_STREQ("CNC Lathe", list.items[0].name);
    EXPECT_EQ(90, list.items[0].serviceIntervalDays);
}

TEST_F(EquipmentListTest, RecordServiceAcceptsSameDate)
{
    Equipment e = makeEquipment("CNC-01", "CNC Lathe", {10, 9, 2026}, 90);
    ASSERT_EQ(RESULT_OK, addEquipment(&list, &e));
    EXPECT_EQ(RESULT_OK, recordService(&list, "CNC-01", {10, 9, 2026}));
}

TEST_F(EquipmentListTest, RecordServiceRejectsEarlierDate)
{
    Equipment e = makeEquipment("CNC-01", "CNC Lathe", {10, 9, 2026}, 90);
    ASSERT_EQ(RESULT_OK, addEquipment(&list, &e));

    EXPECT_EQ(RESULT_INVALID_INPUT, recordService(&list, "CNC-01", {9, 9, 2026}));
    EXPECT_EQ(10, list.items[0].lastServiceDate.day);
}

TEST_F(EquipmentListTest, RecordServiceRejectsInvalidDate)
{
    Equipment e = makeEquipment("CNC-01");
    ASSERT_EQ(RESULT_OK, addEquipment(&list, &e));
    EXPECT_EQ(RESULT_INVALID_INPUT, recordService(&list, "CNC-01", {30, 2, 2026}));
}

TEST_F(EquipmentListTest, RecordServiceReportsMissingId)
{
    EXPECT_EQ(RESULT_NOT_FOUND, recordService(&list, "NOPE-1", {15, 12, 2026}));
}

TEST_F(EquipmentListTest, RecordServiceRejectsNullList)
{
    EXPECT_EQ(RESULT_NULL_POINTER, recordService(NULL, "CNC-01", {15, 12, 2026}));
}
