#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "equipment.h"
#include "file_handler.h"
#include "report.h"
#include "validation.h"

#define DATA_FILE "data/equipment.txt"

typedef enum {
    MENU_EXIT = 0,
    MENU_ADD,
    MENU_LIST_ALL,
    MENU_LIST_OVERDUE,
    MENU_SEARCH,
    MENU_RECORD_SERVICE,
    MENU_REMOVE
} MenuChoice;

typedef struct {
    EquipmentList list;
    bool saveEnabled;   /* false if the data file was unreadable at start-up */
} AppState;

/* ---------- helpers ---------- */

static const char *describeResult(ResultCode result)
{
    switch (result) {
    case RESULT_OK:
        return "Success.";
    case RESULT_NULL_POINTER:
        return "Internal error: missing data.";
    case RESULT_INVALID_INPUT:
        return "Invalid input.";
    case RESULT_DUPLICATE:
        return "An equipment record with that ID already exists.";
    case RESULT_NOT_FOUND:
        return "No equipment record with that ID.";
    case RESULT_STORAGE_FULL:
        return "Storage is full. Remove a record first.";
    case RESULT_FILE_OPEN_ERROR:
        return "Could not open the data file.";
    case RESULT_FILE_FORMAT_ERROR:
        return "The data file contains invalid data.";
    case RESULT_FILE_IO_ERROR:
        return "A file read or write error occurred.";
    default:
        return "Unknown error.";
    }
}

static bool fetchToday(Date *today)
{
    time_t now = time(NULL);
    struct tm *local = (now == (time_t)-1) ? NULL : localtime(&now);

    if (local == NULL) {
        printf("Error: cannot read the system date.\n");
        return false;
    }

    today->day = local->tm_mday;
    today->month = local->tm_mon + 1;
    today->year = local->tm_year + 1900;

    if (!isValidDate(*today)) {
        printf("Error: the system date is outside the supported range.\n");
        return false;
    }
    return true;
}

static ResultCode readEquipmentId(const char *prompt, char *id, size_t size)
{
    ResultCode result;

    printf("%s", prompt);
    fflush(stdout);

    result = readLine(id, size);
    if (result != RESULT_OK) {
        return result;
    }
    return validateEquipmentId(id);
}

static ResultCode readEquipmentName(char *name, size_t size)
{
    ResultCode result;

    printf("Equipment name: ");
    fflush(stdout);

    result = readLine(name, size);
    if (result != RESULT_OK) {
        return result;
    }
    return validateEquipmentName(name);
}

static ResultCode readDate(Date *date)
{
    ResultCode result = readInt("  Day (1-31): ", &date->day);

    if (result != RESULT_OK) {
        return result;
    }
    result = readInt("  Month (1-12): ", &date->month);
    if (result != RESULT_OK) {
        return result;
    }
    result = readInt("  Year (for example 2026): ", &date->year);
    if (result != RESULT_OK) {
        return result;
    }
    return isValidDate(*date) ? RESULT_OK : RESULT_INVALID_INPUT;
}

static bool confirm(const char *prompt)
{
    char answer[4];

    printf("%s", prompt);
    fflush(stdout);

    if (readLine(answer, sizeof answer) != RESULT_OK) {
        return false;
    }
    return answer[0] == 'y' || answer[0] == 'Y';
}

/* ---------- storage ---------- */

static void loadStoredData(AppState *app)
{
    ResultCode result = loadEquipmentFromFile(&app->list, DATA_FILE);

    if (result == RESULT_OK) {
        printf("Loaded %d equipment record(s) from %s.\n", app->list.count, DATA_FILE);
    } else if (result == RESULT_FILE_OPEN_ERROR) {
        printf("No data file found. Starting with an empty list.\n");
    } else {
        printf("Could not load %s: %s\n", DATA_FILE, describeResult(result));
        printf("Starting with an empty list. Changes will NOT be saved,\n");
        printf("so the existing file is not overwritten.\n");
        app->saveEnabled = false;
    }
}

static void saveChanges(const AppState *app)
{
    ResultCode result;

    if (!app->saveEnabled) {
        printf("Warning: changes are not being saved (the data file could not be read).\n");
        return;
    }

    result = saveEquipmentToFile(&app->list, DATA_FILE);
    if (result != RESULT_OK) {
        printf("Warning: could not save data: %s\n", describeResult(result));
    }
}

/* ---------- menu actions ---------- */

static void handleAddEquipment(AppState *app)
{
    Equipment item;
    int index;
    ResultCode result;

    memset(&item, 0, sizeof item);

    result = readEquipmentId("Equipment ID (letters, digits, '-'): ", item.id, sizeof item.id);
    if (result != RESULT_OK) {
        printf("Invalid ID. Use 1 to %d letters, digits or '-'.\n", ID_LENGTH - 1);
        return;
    }
    if (findEquipmentById(&app->list, item.id, &index) == RESULT_OK) {
        printf("%s\n", describeResult(RESULT_DUPLICATE));
        return;
    }

    result = readEquipmentName(item.name, sizeof item.name);
    if (result != RESULT_OK) {
        printf("Invalid name. Use 1 to %d characters, without '|'.\n", NAME_LENGTH - 1);
        return;
    }

    printf("Last service date:\n");
    result = readDate(&item.lastServiceDate);
    if (result != RESULT_OK) {
        printf("Invalid date.\n");
        return;
    }

    result = readInt("Service interval in days (1-365): ", &item.serviceIntervalDays);
    if (result != RESULT_OK || validateServiceInterval(item.serviceIntervalDays) != RESULT_OK) {
        printf("Invalid interval. Enter a whole number from %d to %d.\n",
               MIN_SERVICE_INTERVAL, MAX_SERVICE_INTERVAL);
        return;
    }

    result = addEquipment(&app->list, &item);
    if (result != RESULT_OK) {
        printf("Could not add equipment: %s\n", describeResult(result));
        return;
    }

    printf("Equipment %s added.\n", item.id);
    saveChanges(app);
}

static void handleReport(const AppState *app, bool overdueOnly)
{
    Date today;
    ResultCode result;

    if (!fetchToday(&today)) {
        return;
    }

    printf("\nMaintenance status on %04d-%02d-%02d\n\n", today.year, today.month, today.day);
    result = printMaintenanceReport(stdout, &app->list, today, overdueOnly);
    if (result != RESULT_OK) {
        printf("Could not generate the report: %s\n", describeResult(result));
    }
}

static void handleSearch(const AppState *app)
{
    char id[ID_LENGTH];
    int index;
    Date today;
    EquipmentList single;
    ResultCode result = readEquipmentId("Equipment ID to search: ", id, sizeof id);

    if (result != RESULT_OK) {
        printf("Invalid ID.\n");
        return;
    }
    result = findEquipmentById(&app->list, id, &index);
    if (result != RESULT_OK) {
        printf("%s\n", describeResult(result));
        return;
    }
    if (!fetchToday(&today)) {
        return;
    }

    initEquipmentList(&single);
    result = addEquipment(&single, &app->list.items[index]);
    if (result == RESULT_OK) {
        printf("\n");
        result = printMaintenanceReport(stdout, &single, today, false);
    }
    if (result != RESULT_OK) {
        printf("Could not show the record: %s\n", describeResult(result));
    }
}

static void handleRecordService(AppState *app)
{
    char id[ID_LENGTH];
    int index;
    Date serviceDate;
    ResultCode result = readEquipmentId("Equipment ID that was serviced: ", id, sizeof id);

    if (result != RESULT_OK) {
        printf("Invalid ID.\n");
        return;
    }
    result = findEquipmentById(&app->list, id, &index);
    if (result != RESULT_OK) {
        printf("%s\n", describeResult(result));
        return;
    }

    printf("Service date:\n");
    result = readDate(&serviceDate);
    if (result != RESULT_OK) {
        printf("Invalid date.\n");
        return;
    }

    result = recordService(&app->list, id, serviceDate);
    if (result == RESULT_INVALID_INPUT) {
        printf("The service date cannot be earlier than the last recorded service.\n");
        return;
    }
    if (result != RESULT_OK) {
        printf("Could not record the service: %s\n", describeResult(result));
        return;
    }

    printf("Service recorded for %s.\n", id);
    saveChanges(app);
}

static void handleRemoveEquipment(AppState *app)
{
    char id[ID_LENGTH];
    int index;
    ResultCode result = readEquipmentId("Equipment ID to remove: ", id, sizeof id);

    if (result != RESULT_OK) {
        printf("Invalid ID.\n");
        return;
    }
    result = findEquipmentById(&app->list, id, &index);
    if (result != RESULT_OK) {
        printf("%s\n", describeResult(result));
        return;
    }

    printf("Remove %s (%s)?\n", id, app->list.items[index].name);
    if (!confirm("Type y to confirm, anything else cancels: ")) {
        printf("Removal cancelled.\n");
        return;
    }

    result = removeEquipment(&app->list, id);
    if (result != RESULT_OK) {
        printf("Could not remove equipment: %s\n", describeResult(result));
        return;
    }

    printf("Equipment %s removed.\n", id);
    saveChanges(app);
}

static void printMenu(void)
{
    printf("\n=== Equipment Maintenance Tracker ===\n");
    printf("1. Add equipment\n");
    printf("2. List all equipment with status\n");
    printf("3. Show overdue equipment\n");
    printf("4. Search equipment by ID\n");
    printf("5. Record a completed service\n");
    printf("6. Remove equipment\n");
    printf("0. Exit\n");
}

/* ---------- entry point ---------- */

int main(void)
{
    AppState app;
    bool running = true;

    initEquipmentList(&app.list);
    app.saveEnabled = true;
    loadStoredData(&app);

    while (running) {
        int choice = -1;
        ResultCode result;

        printMenu();
        result = readInt("Enter your choice: ", &choice);
        if (result != RESULT_OK) {
            if (feof(stdin)) {
                running = false;
            } else {
                printf("Invalid choice. Please enter a number from the menu.\n");
            }
            continue;
        }

        switch (choice) {
        case MENU_ADD:
            handleAddEquipment(&app);
            break;
        case MENU_LIST_ALL:
            handleReport(&app, false);
            break;
        case MENU_LIST_OVERDUE:
            handleReport(&app, true);
            break;
        case MENU_SEARCH:
            handleSearch(&app);
            break;
        case MENU_RECORD_SERVICE:
            handleRecordService(&app);
            break;
        case MENU_REMOVE:
            handleRemoveEquipment(&app);
            break;
        case MENU_EXIT:
            running = false;
            break;
        default:
            printf("Invalid choice. Please enter a number from the menu.\n");
            break;
        }
    }

    printf("Goodbye.\n");
    return EXIT_SUCCESS;
}