#include <gtest/gtest.h>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <stdlib.h>
#include <unistd.h>
#include "file_handler.h"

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

static void writeTextFile(const std::string &path, const std::string &text)
{
    std::ofstream out(path.c_str(), std::ios::binary);
    out << text;
}

static std::string readTextFile(const std::string &path)
{
    std::ifstream in(path.c_str(), std::ios::binary);
    std::stringstream buffer;
    buffer << in.rdbuf();
    return buffer.str();
}

/* Builds "howMany" valid lines with unique IDs: E-0000, E-0001, ... */
static std::string buildRecords(int howMany)
{
    std::string text;
    char line[64];

    for (int i = 0; i < howMany; i++) {
        std::snprintf(line, sizeof line, "E-%04d|Machine|2026|9|10|90\n", i);
        text += line;
    }
    return text;
}

/* Each test gets its own empty temporary file, deleted afterwards. */
class FileHandlerTest : public ::testing::Test {
protected:
    std::string path_;
    EquipmentList list;

    void SetUp() override
    {
        char pattern[] = "build/test_data_XXXXXX";
        int descriptor = mkstemp(pattern);
        ASSERT_NE(-1, descriptor);
        close(descriptor);
        path_ = pattern;
        initEquipmentList(&list);
    }

    void TearDown() override
    {
        std::remove(path_.c_str());
    }

    void addMachine(const char *id, const char *name, Date last, int interval)
    {
        Equipment e = makeEquipment(id, name, last, interval);
        ASSERT_EQ(RESULT_OK, addEquipment(&list, &e));
    }

    /* Writes 'text' to the temporary file and loads it into 'list'. */
    ResultCode loadText(const std::string &text)
    {
        writeTextFile(path_, text);
        return loadEquipmentFromFile(&list, path_.c_str());
    }
};

/* ---- saveEquipmentToFile ---- */
TEST_F(FileHandlerTest, SaveWritesOneLinePerRecord)
{
    addMachine("CNC-01", "CNC Lathe", {10, 9, 2026}, 90);
    addMachine("AIR-02", "Air Compressor", {20, 10, 2026}, 60);

    ASSERT_EQ(RESULT_OK, saveEquipmentToFile(&list, path_.c_str()));

    std::string expected = "CNC-01|CNC Lathe|2026|9|10|90\n"
                           "AIR-02|Air Compressor|2026|10|20|60\n";
    EXPECT_EQ(expected, readTextFile(path_));
}

TEST_F(FileHandlerTest, SaveEmptyListCreatesEmptyFile)
{
    ASSERT_EQ(RESULT_OK, saveEquipmentToFile(&list, path_.c_str()));
    EXPECT_EQ("", readTextFile(path_));
}

TEST_F(FileHandlerTest, SaveReplacesPreviousFileContents)
{
    writeTextFile(path_, "old junk line\n");
    addMachine("CNC-01", "CNC Lathe", {10, 9, 2026}, 90);

    ASSERT_EQ(RESULT_OK, saveEquipmentToFile(&list, path_.c_str()));

    std::string expected = "CNC-01|CNC Lathe|2026|9|10|90\n";
    EXPECT_EQ(expected, readTextFile(path_));
}

TEST_F(FileHandlerTest, SaveRejectsNullList)
{
    EXPECT_EQ(RESULT_NULL_POINTER, saveEquipmentToFile(NULL, path_.c_str()));
}

TEST_F(FileHandlerTest, SaveRejectsNullPath)
{
    EXPECT_EQ(RESULT_NULL_POINTER, saveEquipmentToFile(&list, NULL));
}

TEST_F(FileHandlerTest, SaveToMissingFolderReportsOpenError)
{
    EXPECT_EQ(RESULT_FILE_OPEN_ERROR,
              saveEquipmentToFile(&list, "build/no_such_folder/data.txt"));
}
/* ---- loadEquipmentFromFile: valid files ---- */
TEST_F(FileHandlerTest, LoadReadsAllRecords)
{
    EXPECT_EQ(RESULT_OK, loadText("CNC-01|CNC Lathe|2026|9|10|90\n"
                                  "AIR-02|Air Compressor|2026|10|20|60\n"));
    EXPECT_EQ(2, list.count);
}

TEST_F(FileHandlerTest, LoadParsesAllFields)
{
    ASSERT_EQ(RESULT_OK, loadText("CNC-01|CNC Lathe|2026|9|10|90\n"));
    ASSERT_EQ(1, list.count);

    EXPECT_STREQ("CNC-01", list.items[0].id);
    EXPECT_STREQ("CNC Lathe", list.items[0].name);
    EXPECT_EQ(2026, list.items[0].lastServiceDate.year);
    EXPECT_EQ(9, list.items[0].lastServiceDate.month);
    EXPECT_EQ(10, list.items[0].lastServiceDate.day);
    EXPECT_EQ(90, list.items[0].serviceIntervalDays);
}

TEST_F(FileHandlerTest, LoadEmptyFileGivesEmptyList)
{
    EXPECT_EQ(RESULT_OK, loadText(""));
    EXPECT_EQ(0, list.count);
}

TEST_F(FileHandlerTest, LoadIgnoresBlankLines)
{
    EXPECT_EQ(RESULT_OK, loadText("CNC-01|CNC Lathe|2026|9|10|90\n"
                                  "\n\n"
                                  "AIR-02|Air Compressor|2026|10|20|60\n"));
    EXPECT_EQ(2, list.count);
}

TEST_F(FileHandlerTest, LoadAcceptsLastLineWithoutNewline)
{
    EXPECT_EQ(RESULT_OK, loadText("CNC-01|CNC Lathe|2026|9|10|90"));
    EXPECT_EQ(1, list.count);
}

TEST_F(FileHandlerTest, LoadAcceptsWindowsLineEndings)
{
    ASSERT_EQ(RESULT_OK, loadText("CNC-01|CNC Lathe|2026|9|10|90\r\n"
                                  "AIR-02|Air Compressor|2026|10|20|60\r\n"));
    EXPECT_EQ(2, list.count);
    EXPECT_EQ(90, list.items[0].serviceIntervalDays);
}

TEST_F(FileHandlerTest, LoadAcceptsMaximumLengthIdAndName)
{
    std::string line = std::string(ID_LENGTH - 1, 'A') + "|" +
                       std::string(NAME_LENGTH - 1, 'N') + "|2026|9|10|90\n";

    EXPECT_EQ(RESULT_OK, loadText(line));
    EXPECT_EQ(1, list.count);
}

TEST_F(FileHandlerTest, LoadAcceptsExactlyMaxRecords)
{
    EXPECT_EQ(RESULT_OK, loadText(buildRecords(MAX_EQUIPMENT)));
    EXPECT_EQ(MAX_EQUIPMENT, list.count);
}

TEST_F(FileHandlerTest, LoadReplacesExistingContents)
{
    addMachine("OLD-01", "Old Machine", {1, 1, 2026}, 30);

    ASSERT_EQ(RESULT_OK, loadText("CNC-01|CNC Lathe|2026|9|10|90\n"
                                  "AIR-02|Air Compressor|2026|10|20|60\n"));
    EXPECT_EQ(2, list.count);
    EXPECT_STREQ("CNC-01", list.items[0].id);
}

/* ---- loadEquipmentFromFile: error cases ---- */
TEST_F(FileHandlerTest, LoadMissingFileReportsOpenError)
{
    EXPECT_EQ(RESULT_FILE_OPEN_ERROR,
              loadEquipmentFromFile(&list, "build/no_such_file.txt"));
}

TEST_F(FileHandlerTest, LoadRejectsNullList)
{
    EXPECT_EQ(RESULT_NULL_POINTER, loadEquipmentFromFile(NULL, path_.c_str()));
}

TEST_F(FileHandlerTest, LoadRejectsNullPath)
{
    EXPECT_EQ(RESULT_NULL_POINTER, loadEquipmentFromFile(&list, NULL));
}

TEST_F(FileHandlerTest, LoadRejectsTooFewFields)
{
    EXPECT_EQ(RESULT_FILE_FORMAT_ERROR, loadText("CNC-01|CNC Lathe|2026|9|10\n"));
}

TEST_F(FileHandlerTest, LoadRejectsTooManyFields)
{
    EXPECT_EQ(RESULT_FILE_FORMAT_ERROR,
              loadText("CNC-01|CNC Lathe|2026|9|10|90|extra\n"));
}

TEST_F(FileHandlerTest, LoadRejectsNonNumericYear)
{
    EXPECT_EQ(RESULT_FILE_FORMAT_ERROR,
              loadText("CNC-01|CNC Lathe|abc|9|10|90\n"));
}

TEST_F(FileHandlerTest, LoadRejectsInvalidDate)
{
    EXPECT_EQ(RESULT_FILE_FORMAT_ERROR,
              loadText("CNC-01|CNC Lathe|2026|4|31|90\n"));
}

TEST_F(FileHandlerTest, LoadRejectsInvalidInterval)
{
    EXPECT_EQ(RESULT_FILE_FORMAT_ERROR,
              loadText("CNC-01|CNC Lathe|2026|9|10|0\n"));
}

TEST_F(FileHandlerTest, LoadRejectsEmptyId)
{
    EXPECT_EQ(RESULT_FILE_FORMAT_ERROR,
              loadText("|CNC Lathe|2026|9|10|90\n"));
}

TEST_F(FileHandlerTest, LoadRejectsEmptyName)
{
    EXPECT_EQ(RESULT_FILE_FORMAT_ERROR,
              loadText("CNC-01||2026|9|10|90\n"));
}

TEST_F(FileHandlerTest, LoadRejectsTooLongId)
{
    std::string line = std::string(ID_LENGTH, 'A') + "|CNC Lathe|2026|9|10|90\n";

    EXPECT_EQ(RESULT_FILE_FORMAT_ERROR, loadText(line));
}

TEST_F(FileHandlerTest, LoadRejectsTooLongName)
{
    std::string line = "CNC-01|" + std::string(NAME_LENGTH, 'N') + "|2026|9|10|90\n";

    EXPECT_EQ(RESULT_FILE_FORMAT_ERROR, loadText(line));
}

TEST_F(FileHandlerTest, LoadRejectsDuplicateIds)
{
    EXPECT_EQ(RESULT_FILE_FORMAT_ERROR,
              loadText("CNC-01|CNC Lathe|2026|9|10|90\n"
                       "CNC-01|Other Machine|2026|10|20|60\n"));
}

TEST_F(FileHandlerTest, LoadRejectsOverlongLine)
{
    EXPECT_EQ(RESULT_FILE_FORMAT_ERROR, loadText(std::string(300, 'A') + "\n"));
}

TEST_F(FileHandlerTest, LoadRejectsMoreThanMaxRecords)
{
    EXPECT_EQ(RESULT_STORAGE_FULL, loadText(buildRecords(MAX_EQUIPMENT + 1)));
}

TEST_F(FileHandlerTest, LoadKeepsExistingListWhenFileInvalid)
{
    addMachine("KEEP-01", "Keep Me", {1, 1, 2026}, 30);

    EXPECT_EQ(RESULT_FILE_FORMAT_ERROR,
              loadText("CNC-01|CNC Lathe|2026|9|10|90\n"
                       "this line is broken\n"));

    ASSERT_EQ(1, list.count);
    EXPECT_STREQ("KEEP-01", list.items[0].id);
}

/* ---- round trip ---- */
TEST_F(FileHandlerTest, SaveThenLoadRestoresSameData)
{
    addMachine("CNC-01", "CNC Lathe", {10, 9, 2026}, 90);
    addMachine("AIR-02", "Air Compressor", {20, 10, 2026}, 60);
    ASSERT_EQ(RESULT_OK, saveEquipmentToFile(&list, path_.c_str()));

    EquipmentList loaded;
    initEquipmentList(&loaded);
    ASSERT_EQ(RESULT_OK, loadEquipmentFromFile(&loaded, path_.c_str()));

    ASSERT_EQ(list.count, loaded.count);
    for (int i = 0; i < list.count; i++) {
        EXPECT_STREQ(list.items[i].id, loaded.items[i].id);
        EXPECT_STREQ(list.items[i].name, loaded.items[i].name);
        EXPECT_EQ(list.items[i].lastServiceDate.year, loaded.items[i].lastServiceDate.year);
        EXPECT_EQ(list.items[i].lastServiceDate.month, loaded.items[i].lastServiceDate.month);
        EXPECT_EQ(list.items[i].lastServiceDate.day, loaded.items[i].lastServiceDate.day);
        EXPECT_EQ(list.items[i].serviceIntervalDays, loaded.items[i].serviceIntervalDays);
    }
}