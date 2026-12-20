#include <gtest/gtest.h>
#include <cstdio>
#include <cstring>
#include <string>
#include "report.h"

static Equipment makeEquipment(const char *id, const char *name,
                               Date lastService, int interval)
{
    Equipment e;
    std::memset(&e, 0, sizeof e);
    std::snprintf(e.id, sizeof e.id, "%s", id);
    std::snprintf(e.name, sizeof e.name, "%s", name);
    e.lastServiceDate = lastService;
    e.serviceIntervalDays = interval;
    return e;
}

static int remaining(const Equipment &item, Date today)
{
    int days = 0;
    EXPECT_EQ(RESULT_OK, calculateDaysRemaining(&item, today, &days));
    return days;
}

/* Runs printMaintenanceReport into a temporary file and returns the text. */
static std::string captureReport(const EquipmentList *list, Date today,
                                 bool overdueOnly, ResultCode *resultOut)
{
    std::string text;
    char buffer[256];
    std::FILE *tmp = std::tmpfile();

    if (tmp == NULL) {
        *resultOut = RESULT_FILE_OPEN_ERROR;
        return text;
    }

    *resultOut = printMaintenanceReport(tmp, list, today, overdueOnly);
    std::rewind(tmp);
    while (std::fgets(buffer, sizeof buffer, tmp) != NULL) {
        text += buffer;
    }
    std::fclose(tmp);
    return text;
}

/* ---- calculateDaysRemaining ---- */
/* Machine serviced 10 Sep 2026 with a 90-day interval is due on 9 Dec 2026. */
TEST(CalcDaysRemainingTest, DueTodayGivesZero)
{
    Equipment e = makeEquipment("CNC-01", "CNC Lathe", {10, 9, 2026}, 90);
    EXPECT_EQ(0, remaining(e, {9, 12, 2026}));
}

TEST(CalcDaysRemainingTest, OneDayBeforeDueGivesOne)
{
    Equipment e = makeEquipment("CNC-01", "CNC Lathe", {10, 9, 2026}, 90);
    EXPECT_EQ(1, remaining(e, {8, 12, 2026}));
}

TEST(CalcDaysRemainingTest, PastDueGivesNegative)
{
    Equipment e = makeEquipment("CNC-01", "CNC Lathe", {10, 9, 2026}, 90);
    EXPECT_EQ(-11, remaining(e, {20, 12, 2026}));
}

TEST(CalcDaysRemainingTest, ServiceDayGivesFullInterval)
{
    Equipment e = makeEquipment("CNC-01", "CNC Lathe", {10, 9, 2026}, 90);
    EXPECT_EQ(90, remaining(e, {10, 9, 2026}));
}

TEST(CalcDaysRemainingTest, LeapDayCountsAsOneDay)
{
    Equipment e = makeEquipment("LEAP-1", "Leap Test", {1, 2, 2028}, 30);
    EXPECT_EQ(1, remaining(e, {1, 3, 2028}));
}

TEST(CalcDaysRemainingTest, NullItemRejected)
{
    int days = 0;
    EXPECT_EQ(RESULT_NULL_POINTER, calculateDaysRemaining(NULL, {9, 12, 2026}, &days));
}

TEST(CalcDaysRemainingTest, NullOutputRejected)
{
    Equipment e = makeEquipment("CNC-01", "CNC Lathe", {10, 9, 2026}, 90);
    EXPECT_EQ(RESULT_NULL_POINTER, calculateDaysRemaining(&e, {9, 12, 2026}, NULL));
}

TEST(CalcDaysRemainingTest, InvalidTodayRejected)
{
    Equipment e = makeEquipment("CNC-01", "CNC Lathe", {10, 9, 2026}, 90);
    int days = 0;
    EXPECT_EQ(RESULT_INVALID_INPUT, calculateDaysRemaining(&e, {31, 4, 2026}, &days));
}

/* ---- determineStatus ---- */
TEST(DetermineStatusTest, OneDayLateIsOverdue)
{
    EXPECT_EQ(STATUS_OVERDUE, determineStatus(-1));
}

TEST(DetermineStatusTest, FarPastDueIsOverdue)
{
    EXPECT_EQ(STATUS_OVERDUE, determineStatus(-100));
}

TEST(DetermineStatusTest, DueTodayIsDueSoon)
{
    EXPECT_EQ(STATUS_DUE_SOON, determineStatus(0));
}

TEST(DetermineStatusTest, SevenDaysIsDueSoon)
{
    EXPECT_EQ(STATUS_DUE_SOON, determineStatus(7));
}

TEST(DetermineStatusTest, EightDaysIsOk)
{
    EXPECT_EQ(STATUS_OK, determineStatus(8));
}

TEST(DetermineStatusTest, FarFutureIsOk)
{
    EXPECT_EQ(STATUS_OK, determineStatus(90));
}

/* ---- statusToString ---- */
TEST(StatusNameTest, OkName)
{
    EXPECT_STREQ("OK", statusToString(STATUS_OK));
}

TEST(StatusNameTest, DueSoonName)
{
    EXPECT_STREQ("DUE SOON", statusToString(STATUS_DUE_SOON));
}

TEST(StatusNameTest, OverdueName)
{
    EXPECT_STREQ("OVERDUE", statusToString(STATUS_OVERDUE));
}

TEST(StatusNameTest, UnknownValueName)
{
    EXPECT_STREQ("UNKNOWN", statusToString(static_cast<MaintenanceStatus>(99)));
}

/* ---- fixture: four machines, today = 20 Dec 2026 ----
 *   OVR-1   due  9 Dec 2026  -> 11 days late
 *   OVR-2   due 31 Jan 2026  -> overdue
 *   SOON-1  due 21 Dec 2026  -> 1 day left
 *   GOOD-1  due 28 Feb 2027  -> 70 days left            */
class ReportListTest : public ::testing::Test {
protected:
    EquipmentList list;
    Date today;

    void SetUp() override
    {
        today = {20, 12, 2026};
        initEquipmentList(&list);
        addMachine("OVR-1", "CNC Lathe", {10, 9, 2026}, 90);
        addMachine("OVR-2", "Old Press", {1, 1, 2026}, 30);
        addMachine("SOON-1", "Air Compressor", {20, 10, 2026}, 62);
        addMachine("GOOD-1", "Conveyor Belt", {30, 11, 2026}, 90);
    }

    void addMachine(const char *id, const char *name, Date last, int interval)
    {
        Equipment e = makeEquipment(id, name, last, interval);
        ASSERT_EQ(RESULT_OK, addEquipment(&list, &e));
    }
};

/* ---- countByStatus ---- */
TEST_F(ReportListTest, CountsOverdue)
{
    EXPECT_EQ(2, countByStatus(&list, today, STATUS_OVERDUE));
}

TEST_F(ReportListTest, CountsDueSoon)
{
    EXPECT_EQ(1, countByStatus(&list, today, STATUS_DUE_SOON));
}

TEST_F(ReportListTest, CountsOk)
{
    EXPECT_EQ(1, countByStatus(&list, today, STATUS_OK));
}

TEST_F(ReportListTest, EmptyListGivesZero)
{
    EquipmentList empty;
    initEquipmentList(&empty);
    EXPECT_EQ(0, countByStatus(&empty, today, STATUS_OVERDUE));
}

TEST_F(ReportListTest, NullListGivesZero)
{
    EXPECT_EQ(0, countByStatus(NULL, today, STATUS_OVERDUE));
}

/* ---- printMaintenanceReport ---- */
TEST_F(ReportListTest, FullReportListsEveryMachine)
{
    ResultCode result = RESULT_INVALID_INPUT;
    std::string text = captureReport(&list, today, false, &result);

    EXPECT_EQ(RESULT_OK, result);
    EXPECT_NE(std::string::npos, text.find("OVR-1"));
    EXPECT_NE(std::string::npos, text.find("OVR-2"));
    EXPECT_NE(std::string::npos, text.find("SOON-1"));
    EXPECT_NE(std::string::npos, text.find("GOOD-1"));
}

TEST_F(ReportListTest, FullReportShowsStatusAndDays)
{
    ResultCode result = RESULT_INVALID_INPUT;
    std::string text = captureReport(&list, today, false, &result);

    EXPECT_NE(std::string::npos, text.find("OVERDUE (11 days late)"));
    EXPECT_NE(std::string::npos, text.find("DUE SOON (1 day left)"));
    EXPECT_NE(std::string::npos, text.find("OK (70 days left)"));
}

TEST_F(ReportListTest, FullReportShowsSummaryTotals)
{
    ResultCode result = RESULT_INVALID_INPUT;
    std::string text = captureReport(&list, today, false, &result);

    EXPECT_NE(std::string::npos,
              text.find("Total: 4 | Overdue: 2 | Due soon: 1 | OK: 1"));
}

TEST_F(ReportListTest, OverdueOnlyHidesOtherMachines)
{
    ResultCode result = RESULT_INVALID_INPUT;
    std::string text = captureReport(&list, today, true, &result);

    EXPECT_EQ(RESULT_OK, result);
    EXPECT_NE(std::string::npos, text.find("OVR-1"));
    EXPECT_NE(std::string::npos, text.find("OVR-2"));
    EXPECT_EQ(std::string::npos, text.find("SOON-1"));
    EXPECT_EQ(std::string::npos, text.find("GOOD-1"));
}

TEST_F(ReportListTest, OverdueOnlyKeepsSummaryOfWholeList)
{
    ResultCode result = RESULT_INVALID_INPUT;
    std::string text = captureReport(&list, today, true, &result);

    EXPECT_NE(std::string::npos,
              text.find("Total: 4 | Overdue: 2 | Due soon: 1 | OK: 1"));
}

TEST_F(ReportListTest, EmptyListPrintsNotice)
{
    EquipmentList empty;
    initEquipmentList(&empty);
    ResultCode result = RESULT_INVALID_INPUT;
    std::string text = captureReport(&empty, today, false, &result);

    EXPECT_EQ(RESULT_OK, result);
    EXPECT_NE(std::string::npos, text.find("No equipment records."));
}

TEST_F(ReportListTest, NullOutputRejected)
{
    EXPECT_EQ(RESULT_NULL_POINTER, printMaintenanceReport(NULL, &list, today, false));
}

TEST_F(ReportListTest, NullListRejected)
{
    EXPECT_EQ(RESULT_NULL_POINTER, printMaintenanceReport(stdout, NULL, today, false));
}

TEST_F(ReportListTest, InvalidTodayRejected)
{
    ResultCode result = RESULT_OK;
    Date bad = {31, 4, 2026};
    captureReport(&list, bad, false, &result);

    EXPECT_EQ(RESULT_INVALID_INPUT, result);
}
