# Test Plan: Factory Equipment Maintenance Tracker

**Type key:** P = positive, N = negative, B = boundary.
Automated tests run with `make test`. Every test is independent and repeatable. File tests use their own temporary files, which are deleted afterwards.

## Part A: Automated unit tests (Google Test)

### A1. Date utilities (`date_utils`), 28 tests

| ID | Test case | Type | Expected result |
|---|---|---|---|
| DU-01 | `isLeapYear(2028)` | P | true |
| DU-02 | `isLeapYear(2100)` (century year) | B | false |
| DU-03 | `isLeapYear(2000)` (divisible by 400) | B | true |
| DU-04 | `isLeapYear(2027)` | P | false |
| DU-05 | `daysInMonth(2, 2028)` | B | 29 |
| DU-06 | `daysInMonth(2, 2027)` | B | 28 |
| DU-07 | `daysInMonth(12, 2026)` | P | 31 |
| DU-08 | `daysInMonth(13, 2026)` | N | 0 |
| DU-09 | `isValidDate` 15/6/2026 | P | true |
| DU-10 | `isValidDate` 29/2/2028 (leap day) | B | true |
| DU-11 | `isValidDate` 29/2/2027 | N | false |
| DU-12 | `isValidDate` 31/4/2026 | N | false |
| DU-13 | `isValidDate` day 0 | B | false |
| DU-14 | `isValidDate` month 13 | N | false |
| DU-15 | `isValidDate` year 1999 | B | false |
| DU-16 | `isValidDate` year 2101 | B | false |
| DU-17 | `daysBetween` same date | B | 0 |
| DU-18 | `daysBetween` 1 Jan to 2 Jan 2026 | P | 1 |
| DU-19 | `daysBetween` 28 Feb to 1 Mar 2028 | B | 2 (leap day counted) |
| DU-20 | `daysBetween` 31 Dec 2026 to 1 Jan 2027 | B | 1 |
| DU-21 | `daysBetween` 1 Jan 2026 to 1 Jan 2027 | P | 365 |
| DU-22 | `daysBetween` 1 Jan 2028 to 1 Jan 2029 | B | 366 |
| DU-23 | `daysBetween` 2 Jan to 1 Jan 2026 (reversed) | N | -1 |
| DU-24 | `addDaysToDate` 10/9/2026 + 0 | B | 10/9/2026 |
| DU-25 | `addDaysToDate` 10/9/2026 + 90 | P | 9/12/2026 |
| DU-26 | `addDaysToDate` 31/12/2026 + 1 | B | 1/1/2027 |
| DU-27 | `addDaysToDate` 28/2/2028 + 1 | B | 29/2/2028 |
| DU-28 | `addDaysToDate` 28/2/2027 + 1 | B | 1/3/2027 |

### A2. Validation (`validation`), 31 tests

| ID | Test case | Type | Expected result |
|---|---|---|---|
| VA-01 | ID `CNC-01` | P | RESULT_OK |
| VA-02 | ID `A` (1 character) | B | RESULT_OK |
| VA-03 | ID of 9 characters (maximum) | B | RESULT_OK |
| VA-04 | ID of 10 characters | B | RESULT_INVALID_INPUT |
| VA-05 | Empty ID | N | RESULT_INVALID_INPUT |
| VA-06 | ID is NULL | N | RESULT_NULL_POINTER |
| VA-07 | ID `CNC 01` (space) | N | RESULT_INVALID_INPUT |
| VA-08 | ID `CNC_01` (underscore) | N | RESULT_INVALID_INPUT |
| VA-09 | ID `CNC\|01` (separator character) | N | RESULT_INVALID_INPUT |
| VA-10 | Name `CNC Lathe` | P | RESULT_OK |
| VA-11 | Name of 49 characters (maximum) | B | RESULT_OK |
| VA-12 | Name of 50 characters | B | RESULT_INVALID_INPUT |
| VA-13 | Empty name | N | RESULT_INVALID_INPUT |
| VA-14 | Name of only spaces | N | RESULT_INVALID_INPUT |
| VA-15 | Name `Pump\|2` | N | RESULT_INVALID_INPUT |
| VA-16 | Interval 1 (minimum) | B | RESULT_OK |
| VA-17 | Interval 90 | P | RESULT_OK |
| VA-18 | Interval 365 (maximum) | B | RESULT_OK |
| VA-19 | Interval 0 | B | RESULT_INVALID_INPUT |
| VA-20 | Interval -5 | N | RESULT_INVALID_INPUT |
| VA-21 | Interval 366 | B | RESULT_INVALID_INPUT |
| VA-22 | `parseInteger("42")` | P | OK, value 42 |
| VA-23 | `parseInteger("-7")` | P | OK, value -7 |
| VA-24 | `parseInteger("0")` | B | OK, value 0 |
| VA-25 | `parseInteger("")` | N | RESULT_INVALID_INPUT |
| VA-26 | `parseInteger("abc")` | N | RESULT_INVALID_INPUT |
| VA-27 | `parseInteger("12abc")` (trailing junk) | N | RESULT_INVALID_INPUT |
| VA-28 | `parseInteger("3.5")` | N | RESULT_INVALID_INPUT |
| VA-29 | `parseInteger("99999999999")` (overflow) | B | RESULT_INVALID_INPUT |
| VA-30 | `parseInteger` with NULL text | N | RESULT_NULL_POINTER |
| VA-31 | `parseInteger` with NULL output | N | RESULT_NULL_POINTER |

### A3. Equipment records (`equipment`), 31 tests

| ID | Test case | Type | Expected result |
|---|---|---|---|
| EQ-01 | `initEquipmentList` on a list with count 55 | P | count becomes 0 |
| EQ-02 | Add a valid record | P | OK, count 1 |
| EQ-03 | Add a record, then read it back | P | All fields stored correctly |
| EQ-04 | Add a record with an existing ID | N | RESULT_DUPLICATE, count unchanged |
| EQ-05 | Add a record with an invalid ID | N | RESULT_INVALID_INPUT, count 0 |
| EQ-06 | Add a record with name `Bad\|Name` | N | RESULT_INVALID_INPUT, count 0 |
| EQ-07 | Add a record with interval 0 | N | RESULT_INVALID_INPUT, count 0 |
| EQ-08 | Add a record with date 31/4/2026 | N | RESULT_INVALID_INPUT, count 0 |
| EQ-09 | Add with NULL list | N | RESULT_NULL_POINTER |
| EQ-10 | Add with NULL item | N | RESULT_NULL_POINTER |
| EQ-11 | Add the 100th record | B | OK, count 100 |
| EQ-12 | Add a 101st record | B | RESULT_STORAGE_FULL, count stays 100 |
| EQ-13 | Find an existing ID | P | OK, correct index |
| EQ-14 | Find a missing ID | N | RESULT_NOT_FOUND |
| EQ-15 | Find in an empty list | B | RESULT_NOT_FOUND |
| EQ-16 | Find with NULL list | N | RESULT_NULL_POINTER |
| EQ-17 | Find with NULL ID | N | RESULT_NULL_POINTER |
| EQ-18 | Find with NULL index output | N | RESULT_NULL_POINTER |
| EQ-19 | Find `cnc-01` when `CNC-01` is stored | N | RESULT_NOT_FOUND (IDs are case-sensitive) |
| EQ-20 | Remove the middle of three records | P | OK, later record moves up, count 2 |
| EQ-21 | Remove the only record | B | OK, count 0 |
| EQ-22 | Remove a missing ID | N | RESULT_NOT_FOUND, count unchanged |
| EQ-23 | Remove with NULL list | N | RESULT_NULL_POINTER |
| EQ-24 | Remove with NULL ID | N | RESULT_NULL_POINTER |
| EQ-25 | Record a service on a later date | P | OK, date updated |
| EQ-26 | Record a service, check other fields | P | Name and interval unchanged |
| EQ-27 | Record a service on the same date | B | OK |
| EQ-28 | Record a service one day earlier | B | RESULT_INVALID_INPUT, date unchanged |
| EQ-29 | Record a service on 30/2/2026 | N | RESULT_INVALID_INPUT |
| EQ-30 | Record a service for a missing ID | N | RESULT_NOT_FOUND |
| EQ-31 | Record a service with NULL list | N | RESULT_NULL_POINTER |

### A4. Reporting (`report`), 32 tests

Reference machine for RP-01 to RP-04: serviced 10 Sep 2026, interval 90 days, so due 9 Dec 2026.
Fixture for RP-19 to RP-32 (today = 20 Dec 2026): OVR-1 (due 9 Dec, 11 days late), OVR-2 (due 31 Jan 2026, overdue), SOON-1 (due 21 Dec, 1 day left), GOOD-1 (due 28 Feb 2027, 70 days left).

| ID | Test case | Type | Expected result |
|---|---|---|---|
| RP-01 | Days remaining, today = 9 Dec 2026 | B | 0 |
| RP-02 | Days remaining, today = 8 Dec 2026 | P | 1 |
| RP-03 | Days remaining, today = 20 Dec 2026 | P | -11 |
| RP-04 | Days remaining, today = 10 Sep 2026 | B | 90 |
| RP-05 | Serviced 1 Feb 2028, interval 30, today = 1 Mar 2028 | B | 1 (leap day counted) |
| RP-06 | Days remaining with NULL item | N | RESULT_NULL_POINTER |
| RP-07 | Days remaining with NULL output | N | RESULT_NULL_POINTER |
| RP-08 | Days remaining with invalid today (31/4/2026) | N | RESULT_INVALID_INPUT |
| RP-09 | `determineStatus(-1)` | B | OVERDUE |
| RP-10 | `determineStatus(-100)` | P | OVERDUE |
| RP-11 | `determineStatus(0)` | B | DUE SOON |
| RP-12 | `determineStatus(7)` | B | DUE SOON |
| RP-13 | `determineStatus(8)` | B | OK |
| RP-14 | `determineStatus(90)` | P | OK |
| RP-15 | `statusToString(STATUS_OK)` | P | "OK" |
| RP-16 | `statusToString(STATUS_DUE_SOON)` | P | "DUE SOON" |
| RP-17 | `statusToString(STATUS_OVERDUE)` | P | "OVERDUE" |
| RP-18 | `statusToString` with value 99 | N | "UNKNOWN" |
| RP-19 | Count OVERDUE in fixture | P | 2 |
| RP-20 | Count DUE SOON in fixture | P | 1 |
| RP-21 | Count OK in fixture | P | 1 |
| RP-22 | Count in an empty list | B | 0 |
| RP-23 | Count with NULL list | N | 0 |
| RP-24 | Full report | P | Lists all four machines |
| RP-25 | Full report text | P | Contains `OVERDUE (11 days late)`, `DUE SOON (1 day left)`, `OK (70 days left)` |
| RP-26 | Full report summary | P | `Total: 4 \| Overdue: 2 \| Due soon: 1 \| OK: 1` |
| RP-27 | Overdue-only report | P | Shows OVR-1 and OVR-2 only |
| RP-28 | Overdue-only report summary | P | Still counts the whole list |
| RP-29 | Report on an empty list | B | `No equipment records.` |
| RP-30 | Report with NULL output | N | RESULT_NULL_POINTER |
| RP-31 | Report with NULL list | N | RESULT_NULL_POINTER |
| RP-32 | Report with invalid today | N | RESULT_INVALID_INPUT |

### A5. File storage (`file_handler`), 32 tests

| ID | Test case | Type | Expected result |
|---|---|---|---|
| FH-01 | Save two records | P | File holds two lines in the format `ID\|Name\|Year\|Month\|Day\|Interval` |
| FH-02 | Save an empty list | B | OK, empty file |
| FH-03 | Save over a file with old content | P | Old content replaced |
| FH-04 | Save with NULL list | N | RESULT_NULL_POINTER |
| FH-05 | Save with NULL path | N | RESULT_NULL_POINTER |
| FH-06 | Save into a folder that does not exist | N | RESULT_FILE_OPEN_ERROR |
| FH-07 | Load a file with two valid lines | P | OK, 2 records |
| FH-08 | Load one line, check each field | P | All fields parsed correctly |
| FH-09 | Load an empty file | B | OK, 0 records |
| FH-10 | Load a file with blank lines between records | B | Blank lines ignored, 2 records |
| FH-11 | Load a file whose last line has no newline | B | OK, 1 record |
| FH-12 | Load a file with Windows line endings (CRLF) | B | OK, values parsed correctly |
| FH-13 | Load a record with a 9-character ID and 49-character name | B | OK |
| FH-14 | Load exactly 100 records | B | OK, count 100 |
| FH-15 | Load into a list that already has data | P | Old data replaced by file data |
| FH-16 | Load a file that does not exist | N | RESULT_FILE_OPEN_ERROR |
| FH-17 | Load with NULL list | N | RESULT_NULL_POINTER |
| FH-18 | Load with NULL path | N |