# Detailed Software Design: Factory Equipment Maintenance Tracker

## 1. Software Architecture

The application is a layered C program. `main.c` handles the user interface and workflow only. All logic lives in five modules.

| Layer | Module | Responsibility |
|---|---|---|
| User interface | `main.c` | Menu, prompts, messages, workflow control |
| Business logic | `report.c` | Days remaining, status classification, report output |
| Data management | `equipment.c` | Add, find, remove and update records in memory |
| Validation | `validation.c` | Field rules and safe input reading |
| Utility | `date_utils.c` | Calendar rules and date arithmetic |
| File storage | `file_handler.c` | Save and load records |

```mermaid
flowchart TD
    U[User] --> M[main.c: menu and workflow]
    M --> E[equipment]
    M --> R[report]
    M --> F[file_handler]
    M --> V[validation]
    E --> V
    E --> D[date_utils]
    R --> E
    R --> V
    R --> D
    F --> E
    F --> V
    F --> S[(data/equipment.txt)]
    R --> O[Status report on screen]
```

**Design principles**
- **No global variables.** The record list is held in a struct and passed by pointer.
- **Today's date is an input.** `main.c` reads the clock and passes the date to the logic, so the logic is testable with fixed dates.
- **One status code type.** Every function that can fail returns a `ResultCode`.
- **Validate once.** Rules live in `validation.c` and `date_utils.c` and are reused by other modules.

## 2. Module Design

| Module | Source / header | Purpose | Depends on | Status codes returned |
|---|---|---|---|---|
| Main | `src/main.c` | Menu, user messages, load on start, save after changes | all modules | none (exits with 0) |
| Date utilities | `date_utils.c/.h` | Leap years, date validation, day numbers, date arithmetic | none | none (returns values) |
| Validation | `validation.c/.h` | ID, name and interval rules; integer parsing; line reading | `equipment.h` (size constants only) | OK, NULL_POINTER, INVALID_INPUT |
| Equipment | `equipment.c/.h` | The record list and its operations | validation, date_utils | OK, NULL_POINTER, INVALID_INPUT, DUPLICATE, NOT_FOUND, STORAGE_FULL |
| Report | `report.c/.h` | Status calculation and report printing | equipment, validation, date_utils | OK, NULL_POINTER, INVALID_INPUT |
| File storage | `file_handler.c/.h` | Save and load the list as text | equipment, validation | OK, NULL_POINTER, FILE_OPEN_ERROR, FILE_FORMAT_ERROR, FILE_IO_ERROR, STORAGE_FULL |

## 3. Data Design

### 3.1 Constants

| Constant | Value | Defined in | Meaning |
|---|---|---|---|
| `MAX_EQUIPMENT` | 100 | `equipment.h` | Maximum records held |
| `ID_LENGTH` | 10 | `equipment.h` | ID buffer size (9 characters plus terminator) |
| `NAME_LENGTH` | 50 | `equipment.h` | Name buffer size (49 characters plus terminator) |
| `MIN_SERVICE_INTERVAL` | 1 | `validation.h` | Shortest allowed interval, in days |
| `MAX_SERVICE_INTERVAL` | 365 | `validation.h` | Longest allowed interval, in days |
| `DUE_SOON_DAYS` | 7 | `report.h` | Machines due within this many days are DUE SOON |
| `MIN_YEAR` / `MAX_YEAR` | 2000 / 2100 | `date_utils.c` | Supported year range |
| `LINE_BUFFER_SIZE` | 256 | `file_handler.c` | Longest line read from the data file |
| `DATA_FILE` | `data/equipment.txt` | `main.c` | Relative path of the data file |

### 3.2 Structures and enumerations

```c
typedef struct { int day; int month; int year; } Date;

typedef struct {
    char id[ID_LENGTH];
    char name[NAME_LENGTH];
    Date lastServiceDate;
    int  serviceIntervalDays;
} Equipment;

typedef struct {
    Equipment items[MAX_EQUIPMENT];
    int count;
} EquipmentList;

typedef enum { STATUS_OK, STATUS_DUE_SOON, STATUS_OVERDUE } MaintenanceStatus;
```

`ResultCode` values:

| Code | Meaning |
|---|---|
| `RESULT_OK` | Success |
| `RESULT_NULL_POINTER` | A required pointer argument was NULL |
| `RESULT_INVALID_INPUT` | A value failed validation |
| `RESULT_DUPLICATE` | A record with this ID already exists |
| `RESULT_NOT_FOUND` | No record with this ID |
| `RESULT_STORAGE_FULL` | The list already holds 100 records |
| `RESULT_FILE_OPEN_ERROR` | The file could not be opened |
| `RESULT_FILE_FORMAT_ERROR` | The file contains invalid data |
| `RESULT_FILE_IO_ERROR` | A read or write failed |

### 3.3 Data dictionary

| Data item | C type | Valid range or size | Description | Validation rule |
|---|---|---|---|---|
| `id` | `char[10]` | 1 to 9 characters | Unique machine identifier | Letters, digits and `-` only; unique in the list; case-sensitive |
| `name` | `char[50]` | 1 to 49 characters | Machine description | Not empty, not only spaces, no `\|` character |
| `lastServiceDate.day` | `int` | 1 to days in month | Day of last service | Must form a real date |
| `lastServiceDate.month` | `int` | 1 to 12 | Month of last service | Must form a real date |
| `lastServiceDate.year` | `int` | 2000 to 2100 | Year of last service | Must form a real date |
| `serviceIntervalDays` | `int` | 1 to 365 | Days between services | Whole number in range |
| `count` | `int` | 0 to 100 | Number of stored records | Maintained by add and remove |
| `daysRemaining` (calculated) | `int` | any | Next due date minus today; negative means late | Calculated, not stored |

**Relationships:** one `EquipmentList` holds up to 100 `Equipment` records. Each record contains one `Date`. Next due date and status are calculated from the stored fields and are never stored.

## 4. Function Design

**Common rules:** pointer arguments are checked for NULL where noted, and return values are never ignored.

### 4.1 `date_utils`

| Function | Purpose | Parameters | Returns | Preconditions and errors |
|---|---|---|---|---|
| `bool isLeapYear(int year)` | Leap-year rule | year | true or false | none |
| `int daysInMonth(int month, int year)` | Days in a month | month, year | 28 to 31, or 0 for a bad month | none |
| `bool isValidDate(Date date)` | Check a real date in 2000 to 2100 | date | true or false | none |
| `long dateToDayNumber(Date date)` | Days since 1 Jan 2000 | date | day number | date is valid |
| `int daysBetween(Date from, Date to)` | Days from one date to another | from, to | positive if `to` is later, negative if earlier | both dates valid |
| `Date addDaysToDate(Date start, int days)` | Add days to a date | start, days | resulting date | start valid, days >= 0 |

### 4.2 `validation`

| Function | Purpose | Parameters | Returns | Errors |
|---|---|---|---|---|
| `validateEquipmentId` | Check ID rules | `const char *id` | OK or error | NULL_POINTER; INVALID_INPUT (empty, too long, illegal character) |
| `validateEquipmentName` | Check name rules | `const char *name` | OK or error | NULL_POINTER; INVALID_INPUT (empty, too long, only spaces, contains `\|`) |
| `validateServiceInterval` | Check interval range | `int days` | OK or error | INVALID_INPUT outside 1 to 365 |
| `parseInteger` | Convert text to int | text; output `int *valueOut` | OK or error | NULL_POINTER; INVALID_INPUT (empty, letters, trailing junk, decimal, overflow) |
| `readLine` | Read one line safely from the keyboard | buffer, size | OK or error | NULL_POINTER; INVALID_INPUT (size under 2, end of input, line too long; the rest of the line is discarded) |
| `readInt` | Prompt and read an integer | prompt; output `valueOut` | OK or error | NULL_POINTER; errors from `readLine` and `parseInteger` |

### 4.3 `equipment`

| Function | Purpose | Parameters | Returns | Preconditions, postconditions, errors |
|---|---|---|---|---|
| `void initEquipmentList` | Make the list empty | list | none | Postcondition: count is 0 |
| `ResultCode addEquipment` | Add a validated record | list, `const Equipment *item` | OK or error | Checks in order: NULL, ID, name, interval, date, duplicate, full. Postcondition: count rises by 1 only on OK |
| `ResultCode findEquipmentById` | Search by exact ID | `const EquipmentList *`, id; output `int *indexOut` | OK or error | NULL_POINTER; NOT_FOUND. Does not modify the list |
| `ResultCode removeEquipment` | Delete a record | list, id | OK or error | NULL_POINTER; NOT_FOUND. Later records shift up; count falls by 1 |
| `ResultCode recordService` | Update the last service date | list, id, `Date serviceDate` | OK or error | NULL_POINTER; INVALID_INPUT (bad date, or earlier than the current last service); NOT_FOUND. The same date is allowed |

### 4.4 `report`

| Function | Purpose | Parameters | Returns | Errors |
|---|---|---|---|---|
| `calculateDaysRemaining` | Days until the next service | item, `Date today`; output `int *daysOut` | OK or error | NULL_POINTER; INVALID_INPUT (bad today, bad stored date, bad interval) |
| `determineStatus` | Classify by days remaining | `int daysRemaining` | status | none. Below 0: OVERDUE. 0 to 7: DUE SOON. Above 7: OK |
| `statusToString` | Status name as text | status | `"OK"`, `"DUE SOON"`, `"OVERDUE"` or `"UNKNOWN"` | none |
| `countByStatus` | Count machines with a status | list, today, status | count | Returns 0 for a NULL list; skips records that cannot be calculated |
| `printMaintenanceReport` | Print the status table and summary | `FILE *out`, list, today, `bool overdueOnly` | OK or error | NULL_POINTER; INVALID_INPUT (bad today). The summary always counts the whole list |

### 4.5 `file_handler`

| Function | Purpose | Parameters | Returns | Errors |
|---|---|---|---|---|
| `saveEquipmentToFile` | Write all records, one per line | list, path | OK or error | NULL_POINTER; FILE_OPEN_ERROR; FILE_IO_ERROR (write or close failed) |
| `loadEquipmentFromFile` | Read records into the list | list, path | OK or error | NULL_POINTER; FILE_OPEN_ERROR; FILE_FORMAT_ERROR; STORAGE_FULL; FILE_IO_ERROR. The list is replaced only if the entire file is valid |

Private helpers in `file_handler.c`: `splitFields`, `parseRecord`, `loadLine`.

## 5. Input-Validation Plan

| Input | Where checked | Rule | On failure |
|---|---|---|---|
| Menu choice | `readInt` in `main.c` | Whole number | Message and menu shown again |
| Unsupported menu number | `main.c` switch | Must be 0 to 6 | Message and menu shown again |
| Equipment ID | `validateEquipmentId` | 1 to 9 letters, digits or `-` | Message, record not created |
| Duplicate ID | `findEquipmentById` | Must not already exist | Message, record not created |
| Name | `validateEquipmentName` | 1 to 49 characters, not blank, no `\|` | Message, record not created |
| Day, month, year | `readInt` then `isValidDate` | Real calendar date, 2000 to 2100 | Message, record not changed |
| Service interval | `validateServiceInterval` | Whole number, 1 to 365 | Message, record not created |
| New service date | `recordService` | Valid, and not earlier than the last service | Message, record not changed |
| Empty input | `readLine`, `parseInteger` | Rejected | Message |
| Over-long input | `readLine` | Rejected and the rest discarded | Message |
| Confirmation | `confirm` in `main.c` | Only `y` or `Y` confirms | Treated as cancel |
| File: field count | `splitFields` | Exactly 6 fields | FILE_FORMAT_ERROR |
| File: numbers | `parseInteger` | Valid integers | FILE_FORMAT_ERROR |
| File: field sizes | `parseRecord` | ID under 10, name under 50 characters | FILE_FORMAT_ERROR |
| File: values | `addEquipment` | Same rules as keyboard input | FILE_FORMAT_ERROR |
| File: duplicate IDs | `addEquipment` | Unique | FILE_FORMAT_ERROR |
| File: line length | `loadLine` | Under 255 characters | FILE_FORMAT_ERROR |
| File: record count | `addEquipment` | At most 100 | STORAGE_FULL |

## 6. File-Handling Plan

| Item | Detail |
|---|---|
| File | `data/equipment.txt` (working data, not committed to Git) |
| Sample file | `data/sample_data.txt` (committed; copy it to create the working file) |
| Format | Text, one record per line: `ID\|Name\|Year\|Month\|Day\|Interval` |
| Example | `CNC-01\|CNC Lathe\|2026\|9\|10\|90` |
| Created | On the first save after a change |
| Read | Once at start-up |
| Updated | Rewritten completely after every add, record-service or remove |
| Functions used | `fopen`, `fgets`, `fprintf`, `fclose`, `ferror` |
| Missing file | Treated as a first run: start empty |
| Unreadable or corrupt file | Start empty, tell the user, and disable saving so the file is not overwritten |
| Write failure | Return FILE_IO_ERROR and show a warning |
| Blank lines and Windows line endings | Accepted |

Every `fopen` result is checked, and the result of `fclose` is checked after writing because buffered data may only fail at that point.

## 7. Error-Handling Strategy

- Every function that can fail returns a `ResultCode`, and callers check it.
- `main.c` translates codes into plain messages through one function, `describeResult`.
- A failed operation never leaves partial changes: `addEquipment` validates before storing, and `loadEquipmentFromFile` builds a temporary list and copies it only on success.

| Situation | Handling |
|---|---|
| Invalid argument or NULL pointer | NULL_POINTER or INVALID_INPUT returned |
| Duplicate record | DUPLICATE, nothing added |
| Missing record | NOT_FOUND, nothing changed |
| Empty list | Reports print "No equipment records." |
| Maximum capacity | STORAGE_FULL, list unchanged |
| File open failure | FILE_OPEN_ERROR |
| File read or write failure | FILE_IO_ERROR |
| Invalid file content | FILE_FORMAT_ERROR, existing data untouched, saving disabled |
| Closed keyboard input | Program leaves the menu loop and exits |
| Dynamic memory | Not used, so no allocation failures |

## 8. Application Flow

```mermaid
flowchart TD
    A[Start] --> B[Initialise empty list]
    B --> C[Load data file]
    C --> D{Load result}
    D -->|OK| F[Show menu]
    D -->|File not found| E1[Start empty] --> F
    D -->|Corrupt or unreadable| E2[Warn, start empty, disable saving] --> F
    F --> G[Read choice]
    G --> H{Valid number 0 to 6?}
    H -->|No| I[Show error] --> F
    H -->|Yes| J{Choice}
    J -->|1 Add| K[Read and validate fields, then add]
    J -->|5 Record service| L[Read ID and date, then update]
    J -->|6 Remove| M[Ask for confirmation, then remove]
    J -->|2, 3, 4 View| N[Read system date, calculate status, print]
    J -->|0 Exit| Q[Goodbye, end]
    K --> R{Success?}
    L --> R
    M --> R
    R -->|No| S[Show error message] --> F
    R -->|Yes| T[Save to file] --> F
    N --> F
```

### Status calculation

```mermaid
flowchart TD
    A[Machine record and today's date] --> B[Next due = last service + interval]
    B --> C[Days remaining = next due minus today]
    C --> D{Days remaining}
    D -->|below 0| E[OVERDUE]
    D -->|0 to 7| F[DUE SOON]
    D -->|above 7| G[OK]
```

## 9. Unit-Test Plan

The full list of automated tests (154 module tests plus one setup check, 155 in total), with positive, negative and boundary cases and expected results, is in `docs/test_plan.md`.

| Module | Functions tested | Tests | Positive | Negative | Boundary |
|---|---|---|---|---|---|
| `date_utils` | `isLeapYear`, `daysInMonth`, `isValidDate`, `daysBetween`, `addDaysToDate` | 28 | Normal dates and ranges | Invalid dates and months, reversed dates | Leap days, year ends, 2000 and 2100 limits |
| `validation` | ID, name and interval checks, `parseInteger` | 31 | Typical values | Empty, NULL, illegal characters, junk text | 1, 9, 10 characters; interval 0, 1, 365, 366; overflow |
| `equipment` | add, find, remove, record service | 31 | Add, find, remove, update | Duplicates, missing IDs, NULL arguments | 100th and 101st record, same-day service |
| `report` | days remaining, status, counts, report | 32 | Report content and counts | NULL arguments, invalid dates | Exactly 7 and 8 days, due today, one day late |
| `file_handler` | save, load | 32 | Round trip, valid files | Corrupt lines, duplicates, missing file | Empty file, 100 and 101 records, long lines |

Tests are independent and repeatable. Report tests use a fixed date, and file tests use temporary files that are deleted after each test.