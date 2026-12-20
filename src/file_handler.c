#include "file_handler.h"
#include "validation.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define LINE_BUFFER_SIZE 256
#define FIELD_SEPARATOR  '|'

/* Order of the fields in one saved line: ID|Name|Year|Month|Day|Interval */
enum {
    FIELD_ID,
    FIELD_NAME,
    FIELD_YEAR,
    FIELD_MONTH,
    FIELD_DAY,
    FIELD_INTERVAL,
    FIELD_COUNT
};

/* Splits 'line' in place at every '|' and stores a pointer to each field.
 * Unlike strtok(), empty fields are kept, so "A||B" is three fields.
 * Returns false unless there are exactly 'expected' fields. */
static bool splitFields(char *line, char *fields[], int expected)
{
    int count = 0;
    char *cursor;

    fields[count++] = line;
    for (cursor = line; *cursor != '\0'; cursor++) {
        if (*cursor == FIELD_SEPARATOR) {
            if (count >= expected) {
                return false;
            }
            *cursor = '\0';
            fields[count++] = cursor + 1;
        }
    }
    return count == expected;
}

/* Converts one text line into an Equipment record. Only the file structure
 * is checked here (field count, text sizes, numbers). The values themselves
 * are validated later by addEquipment(). */
static ResultCode parseRecord(char *line, Equipment *item)
{
    char *fields[FIELD_COUNT];
    int year;
    int month;
    int day;
    int interval;

    if (!splitFields(line, fields, FIELD_COUNT)) {
        return RESULT_FILE_FORMAT_ERROR;
    }
    if (strlen(fields[FIELD_ID]) >= sizeof item->id ||
        strlen(fields[FIELD_NAME]) >= sizeof item->name) {
        return RESULT_FILE_FORMAT_ERROR;
    }
    if (parseInteger(fields[FIELD_YEAR], &year) != RESULT_OK ||
        parseInteger(fields[FIELD_MONTH], &month) != RESULT_OK ||
        parseInteger(fields[FIELD_DAY], &day) != RESULT_OK ||
        parseInteger(fields[FIELD_INTERVAL], &interval) != RESULT_OK) {
        return RESULT_FILE_FORMAT_ERROR;
    }

    memset(item, 0, sizeof *item);
    snprintf(item->id, sizeof item->id, "%s", fields[FIELD_ID]);
    snprintf(item->name, sizeof item->name, "%s", fields[FIELD_NAME]);
    item->lastServiceDate.year = year;
    item->lastServiceDate.month = month;
    item->lastServiceDate.day = day;
    item->serviceIntervalDays = interval;
    return RESULT_OK;
}

/* Handles one line read by fgets(): strips the line ending, skips blank
 * lines, and adds the record to 'loaded'. */
static ResultCode loadLine(EquipmentList *loaded, char *line)
{
    size_t length = strlen(line);
    Equipment item;
    ResultCode result;

    if (length > 0 && line[length - 1] == '\n') {
        length--;
    } else if (length == LINE_BUFFER_SIZE - 1) {
        return RESULT_FILE_FORMAT_ERROR;   /* too long to be a valid record */
    }
    if (length > 0 && line[length - 1] == '\r') {
        length--;
    }
    line[length] = '\0';

    if (length == 0) {
        return RESULT_OK;                  /* blank line */
    }

    result = parseRecord(line, &item);
    if (result != RESULT_OK) {
        return result;
    }

    result = addEquipment(loaded, &item);
    if (result == RESULT_OK || result == RESULT_STORAGE_FULL) {
        return result;
    }
    return RESULT_FILE_FORMAT_ERROR;       /* bad value or duplicate ID */
}

ResultCode saveEquipmentToFile(const EquipmentList *list, const char *path)
{
    FILE *file;
    ResultCode result = RESULT_OK;

    if (list == NULL || path == NULL) {
        return RESULT_NULL_POINTER;
    }

    file = fopen(path, "w");
    if (file == NULL) {
        return RESULT_FILE_OPEN_ERROR;
    }

    for (int i = 0; i < list->count && result == RESULT_OK; i++) {
        const Equipment *item = &list->items[i];
        int written = fprintf(file, "%s|%s|%d|%d|%d|%d\n",
                              item->id, item->name,
                              item->lastServiceDate.year,
                              item->lastServiceDate.month,
                              item->lastServiceDate.day,
                              item->serviceIntervalDays);
        if (written < 0) {
            result = RESULT_FILE_IO_ERROR;
        }
    }

    /* Buffered data is written at fclose(), so its result must be checked. */
    if (fclose(file) != 0 && result == RESULT_OK) {
        result = RESULT_FILE_IO_ERROR;
    }
    return result;
}

/* Replaces the contents of 'list' only if the whole file is valid. */
ResultCode loadEquipmentFromFile(EquipmentList *list, const char *path)
{
    EquipmentList loaded;
    char line[LINE_BUFFER_SIZE];
    ResultCode result = RESULT_OK;
    FILE *file;

    if (list == NULL || path == NULL) {
        return RESULT_NULL_POINTER;
    }

    file = fopen(path, "r");
    if (file == NULL) {
        return RESULT_FILE_OPEN_ERROR;
    }

    initEquipmentList(&loaded);

    while (result == RESULT_OK && fgets(line, (int)sizeof line, file) != NULL) {
        result = loadLine(&loaded, line);
    }
    if (result == RESULT_OK && ferror(file)) {
        result = RESULT_FILE_IO_ERROR;
    }
    fclose(file);

    if (result == RESULT_OK) {
        *list = loaded;
    }
    return result;
}