# equipment-maintenance-tracker# Factory Equipment Maintenance Tracker with Overdue Status Reporting

A menu-driven C application that tracks factory machines, calculates when each one is next due for service, and reports which machines are **OK**, **DUE SOON** or **OVERDUE**.

## Engineering Domain

Manufacturing and equipment maintenance.

## Problem Statement

Factories service machines at fixed intervals, such as every 90 days. Many plants track this on paper or in scattered spreadsheets, so due dates are calculated by hand and overdue machines are noticed late. A missed service can cause a breakdown, which means downtime, repair cost and safety risk.

## Proposed Solution

A console application that stores each machine's ID, name, last service date and service interval. It validates all input, calculates the next due date and days remaining, classifies every machine by status, and prints a report. Records are saved to a text file after every change and loaded again at the next start.

## Features

- Add, search and remove equipment records
- Record a completed service
- Validation of IDs, names, dates (including leap years) and intervals
- Duplicate-ID and storage-full detection
- Next-due-date and days-remaining calculation
- Status classification: OK, DUE SOON (7 days or fewer) or OVERDUE
- Full status report with a summary, and an overdue-only report
- Automatic saving after every change
- Protection against corrupt data files: existing data is never overwritten by a failed load
- Safe input handling that never crashes on bad input

## Functional Requirements Summary

| Group | Requirements |
|---|---|
| Records | FR-01 add, FR-06 reject duplicate ID, FR-07 reject when full, FR-08 search, FR-09 record service, FR-10 remove |
| Validation | FR-02 ID, FR-03 name, FR-04 dates, FR-05 interval, FR-18 menu and input handling |
| Calculation and reports | FR-11 next due date and days remaining, FR-12 status, FR-13 full report, FR-14 overdue-only report |
| Storage | FR-15 save after changes, FR-16 load at start-up, FR-17 reject corrupt files safely |

The full list is in `docs/project_proposal.md`.

## Software Architecture

`main.c` handles only the menu and workflow. All logic is in separate modules, and no global variables are used.
![Architecture diagram](docs/architecture.png)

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

## Module Descriptions

| Module | Files | Responsibility |
|---|---|---|
| Main | `src/main.c` | Menu, prompts, messages, loading at start, saving after changes |
| Date utilities | `date_utils.c/.h` | Leap years, date validation, day numbers, date arithmetic |
| Validation | `validation.c/.h` | ID, name and interval rules, integer parsing, safe line reading |
| Equipment | `equipment.c/.h` | The record list: add, find, remove, record a service |
| Report | `report.c/.h` | Days remaining, status classification, counts, report printing |
| File storage | `file_handler.c/.h` | Saving and loading the list as text |

## Folder Structure

```
equipment-maintenance-tracker/
|-- src/
|   |-- main.c
|   |-- date_utils.c
|   |-- validation.c
|   |-- equipment.c
|   |-- report.c
|   `-- file_handler.c
|-- include/
|   |-- result_codes.h
|   |-- date_utils.h
|   |-- validation.h
|   |-- equipment.h
|   |-- report.h
|   `-- file_handler.h
|-- tests/
|   |-- test_sanity.cpp
|   |-- test_date_utils.cpp
|   |-- test_validation.cpp
|   |-- test_equipment.cpp
|   |-- test_report.cpp
|   `-- test_file_handler.cpp
|-- data/
|   `-- sample_data.txt
|-- docs/
|   |-- project_proposal.md
|   |-- detailed_design.md
|   `-- test_plan.md
|-- Makefile
|-- README.md
`-- .gitignore
```

## C Concepts Used

| Concept | Where it is used |
|---|---|
| Structures | `Date`, `Equipment`, `EquipmentList` |
| Enumerations | `MaintenanceStatus`, `ResultCode`, menu choices |
| Arrays | Fixed array of up to 100 records |
| Strings | IDs and names, with bounded buffers and `snprintf` |
| Pointers | Passing the list to functions, output parameters |
| Constants | `MAX_EQUIPMENT`, `DUE_SOON_DAYS` and other named limits |
| File handling | `fopen`, `fgets`, `fprintf`, `fclose`, `ferror`, with every result checked |
| Status codes | One `ResultCode` type returned by every function that can fail |
| `static` functions | Private helpers inside modules |

## Coding Standards Followed

- Meaningful names: verbs for functions (`addEquipment`, `findEquipmentById`), uppercase constants
- Four-space indentation, no tabs in C files, one statement per line
- Header guards on every header, with `extern "C"` so the C++ test files can include them
- Pointer arguments checked, and return values never ignored
- No global variables, no `gets` or unbounded `scanf`
- Comments describe purpose, assumptions, preconditions and errors
- Compiled with `-Wall -Wextra -Wpedantic -std=c11` with no warnings

## Prerequisites

- Linux, macOS, WSL2 on Windows, or GitHub Codespaces
- `gcc`, `g++`, `make`, `git`
- Google Test

On Ubuntu or Debian:

```bash
sudo apt update
sudo apt install build-essential make git libgtest-dev
```

If `make test` reports `cannot find -lgtest`, build the libraries once:

```bash
cd /usr/src/googletest && sudo cmake . && sudo make && sudo cp lib/*.a /usr/lib
```

## Build Instructions

```bash
git clone [Your repository link]
cd equipment-maintenance-tracker
make all
```

The program is built as `build/maintenance_tracker`.

## Run Instructions

The working data file `data/equipment.txt` is not stored in Git, so create it from the sample data first:

```bash
cp data/sample_data.txt data/equipment.txt
make run
```

If no data file exists, the program starts with an empty list.

## Test Instructions

```bash
make test
```

This builds and runs all Google Test tests. The expected last line is `[  PASSED  ] 155 tests.` Remove build files with `make clean`.

## Sample Input

`data/sample_data.txt`, one record per line as `ID|Name|Year|Month|Day|Interval`:

```
CNC-01|CNC Lathe|2026|9|10|90
CMP-02|Air Compressor|2026|10|20|62
CNV-03|Conveyor Belt|2026|11|30|90
PMP-04|Hydraulic Pump|2026|12|15|30
PRS-05|Hydraulic Press|2026|3|1|180
```

Adding a record through the menu (option 1):

| Prompt | Example input |
|---|---|
| Equipment ID | `TST-01` |
| Equipment name | `Test Pump` |
| Day, Month, Year | `1`, `12`, `2026` |
| Service interval in days | `30` |

## Sample Output

Menu:

```
=== Equipment Maintenance Tracker ===
1. Add equipment
2. List all equipment with status
3. Show overdue equipment
4. Search equipment by ID
5. Record a completed service
6. Remove equipment
0. Exit
Enter your choice:
```

Option 2 with the sample data, run on 20 December 2026. Statuses change as the real date moves on.

```text
Maintenance status on 2026-12-20

ID         NAME                     LAST SERVICE NEXT DUE     STATUS
CNC-01     CNC Lathe                2026-09-10   2026-12-09   OVERDUE (11 days late)
CMP-02     Air Compressor           2026-10-20   2026-12-21   DUE SOON (1 day left)
CNV-03     Conveyor Belt            2026-11-30   2027-02-28   OK (70 days left)
PMP-04     Hydraulic Pump           2026-12-15   2027-01-14   OK (25 days left)
PRS-05     Hydraulic Press          2026-03-01   2026-08-28   OVERDUE (114 days late)

Total: 5 | Overdue: 2 | Due soon: 1 | OK: 2
```

Invalid input is rejected without crashing:

```text
Equipment ID (letters, digits, '-'): BAD ID
Invalid ID. Use 1 to 9 letters, digits or '-'.
```

## Unit-Testing Summary

155 automated tests with positive, negative and boundary cases. The full list is in `docs/test_plan.md`.

| Module | Tests | Examples |
|---|---|---|
| `date_utils` | 28 | Leap days, year ends, invalid dates |
| `validation` | 31 | ID length 9 and 10, interval 0, 1, 365 and 366, overflow |
| `equipment` | 31 | Duplicate ID, 100th and 101st record, earlier service date |
| `report` | 32 | Exactly 7 and 8 days remaining, due today, one day late |
| `file_handler` | 32 | Corrupt lines, duplicate IDs, 101 records, round trip |
| Setup check | 1 | Confirms Google Test works |

Tests are independent and repeatable. Report tests use a fixed date, and file tests use temporary files deleted after each test.

## Error-Handling Summary

- Every function that can fail returns a `ResultCode`, and callers check it.
- Invalid input shows a message and returns to the menu, and nothing is changed.
- A missing data file means a first run, so the program starts empty.
- A corrupt data file is reported, the program starts empty, and saving is disabled so the existing file is not overwritten.
- Loading reads into a temporary list and replaces the real list only if the whole file is valid.
- Closed keyboard input ends the program cleanly instead of looping.

## Student Information

| Item | Details |
|---|---|
| Name | [Your name] |
| Roll number | [Your roll number] |
|
