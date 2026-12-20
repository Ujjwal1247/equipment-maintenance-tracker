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
