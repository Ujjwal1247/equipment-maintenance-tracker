# Project Proposal: Factory Equipment Maintenance Tracker with Overdue Status Reporting

## 1. Project Title

Factory Equipment Maintenance Tracker with Overdue Status Reporting (in C)

## 2. Student Information

| Item | Details |
|---|---|
| Student name | [Ujjwal] |
| Roll number | [39] |
| Division / batch | [B] |
| Project title | Factory Equipment Maintenance Tracker with Overdue Status Reporting |
| GitHub repository | [https://github.com/Ujjwal1247/equipment-maintenance-tracker] |

## 3. Engineering Scenario

**Domain:** Manufacturing and equipment maintenance.

A factory runs many machines, such as CNC lathes, compressors, conveyors and pumps. Each machine must be serviced at a fixed interval, for example every 90 days. The maintenance supervisor is responsible for making sure no machine goes past its service date.

In many plants this is tracked in paper registers or scattered spreadsheets. A missed service can cause an unexpected breakdown, which means production downtime, repair cost and safety risk. A software tool that calculates due dates automatically and highlights overdue machines helps prevent this.

## 4. Problem Statement

**Existing problem:** Service due dates are tracked manually, so overdue machines are noticed late or not at all.

**Limitations of the current approach:**
- Due dates must be calculated by hand from the last service date and interval.
- Nothing warns the supervisor that a service is approaching or overdue.
- Records are easy to duplicate, mistype or lose.

**Information to be managed:** For each machine: a unique ID, a name, the date of the last service, and the service interval in days.

**Expected result:** The user can see at any time which machines are OK, due soon or overdue, with the number of days remaining or late.

## 5. Proposed Solution

A menu-driven C console application that stores equipment records in a text file. It will:
- Add, search, remove and update equipment records.
- Validate all input, including real calendar dates with leap years.
- Calculate each machine's next due date and days remaining.
- Classify each machine as **OK**, **DUE SOON** (7 days or fewer) or **OVERDUE**.
- Print a status report with a summary, or an overdue-only report.
- Save changes automatically and reload them on the next start.

## 6. Target Users

| User | How they use the system |
|---|---|
| Maintenance supervisor | Reviews the status report daily and plans services for overdue and due-soon machines |
| Maintenance technician | Records completed services and looks up a machine by ID |
| Plant manager | Checks the summary counts to monitor maintenance discipline |

## 7. Project Scope

**In scope**
- Add, search, remove equipment records
- Record a completed service
- Input validation and duplicate-ID detection
- Next-due-date and status calculation
- Full status report and overdue-only report
- File storage and loading, with protection against corrupt files
- Unit tests, Makefile and documentation

**Out of scope**
- Graphical or web interface
- Multiple users or network access
- Email or SMS alerts
- Sorting the report by due date (planned as a future enhancement)
- Maintenance cost tracking and spare-parts inventory

## 8. Functional Requirements

| ID | Requirement |
|---|---|
| FR-01 | The system shall add a new equipment record. |
| FR-02 | The system shall validate the equipment ID (1 to 9 letters, digits or hyphens). |
| FR-03 | The system shall validate the equipment name (1 to 49 characters, no `\|` character). |
| FR-04 | The system shall validate dates as real calendar dates between 2000 and 2100, including leap years. |
| FR-05 | The system shall validate the service interval as a whole number from 1 to 365 days. |
| FR-06 | The system shall reject a new record whose ID already exists. |
| FR-07 | The system shall reject a new record when storage holds 100 records. |
| FR-08 | The system shall search for equipment by its ID. |
| FR-09 | The system shall record a completed service and reject a date earlier than the last service. |
| FR-10 | The system shall remove an equipment record after user confirmation. |
| FR-11 | The system shall calculate the next due date and the days remaining or days late. |
| FR-12 | The system shall classify each machine as OK, DUE SOON or OVERDUE. |
| FR-13 | The system shall list all equipment with status and a summary of counts. |
| FR-14 | The system shall list only overdue equipment. |
| FR-15 | The system shall save the records to a file after every change. |
| FR-16 | The system shall load records at start-up and start empty if no data file exists. |
| FR-17 | The system shall reject a corrupt data file without losing or overwriting the existing data. |
| FR-18 | The system shall handle invalid menu choices and input without crashing. |

## 9. Non-Functional Requirements

| Area | Requirement |
|---|---|
| Code readability | Meaningful names, consistent four-space formatting, comments on purpose and assumptions |
| Modular design | Separate modules for dates, validation, records, reporting and file storage |
| Input validation | Every user and file input is validated before use |
| Error handling | Functions return status codes, and return values are checked |
| Warning-free compilation | Builds with `-Wall -Wextra -Wpedantic` and no warnings |
| Automated testing | Google Test suite run by `make test` |
| Build automation | Makefile with `all`, `run`, `test` and `clean` targets |
| Documentation | Proposal, detailed design and README |
| Version control | Git with meaningful commits, published on GitHub |

## 10. Initial Modules

| Module | Files | Responsibility |
|---|---|---|
| Main application | `main.c` | Menu, workflow, loading and saving, user messages |
| Date utilities | `date_utils.c/.h` | Leap years, date validation, date arithmetic |
| Validation | `validation.c/.h` | ID, name and interval rules, safe input reading |
| Equipment records | `equipment.c/.h` | Add, find, remove and update records |
| Reporting | `report.c/.h` | Days remaining, status, counts, report printing |
| File storage | `file_handler.c/.h` | Save and load records safely |

## 11. Initial Architecture Diagram

```mermaid
flowchart TD
    U[User] --> M[main.c: menu and workflow]
    M --> E[equipment: add, find, remove, update]
    M --> R[report: status and reports]
    M --> F[file_handler: save and load]
    M --> V[validation: input rules]
    E --> V
    E --> D[date_utils: dates]
    R --> D
    R --> E
    F --> E
    F --> V
    F --> S[(data/equipment.txt)]
    R --> O[Status report on screen]
```

## 12. High-Level Workflow

```mermaid
flowchart TD
    A[Start] --> B[Load data file]
    B --> C[Show menu]
    C --> D[Read and validate choice]
    D --> E{Choice}
    E -->|Add / Record service / Remove| F[Update records]
    F --> G[Save to file]
    G --> C
    E -->|List / Overdue / Search| H[Calculate status and print report]
    H --> C
    E -->|Exit| I[Goodbye and end]
```

## 13. Planned C Concepts

| Concept | Why it is needed |
|---|---|
| Structures | `Equipment`, `Date` and `EquipmentList` group related data |
| Enumerations | `MaintenanceStatus` and `ResultCode` give clear named values |
| Arrays | A fixed array of up to 100 equipment records |
| Strings | IDs and names, with bounded buffers and safe functions |
| Pointers | Passing the list and records to functions without copying; output parameters |
| Constants | Named limits (`MAX_EQUIPMENT`, `DUE_SOON_DAYS`) instead of magic numbers |
| File handling | `fopen`, `fgets`, `fprintf`, `fclose` with every result checked |
| Status codes | Consistent error reporting across all modules |
| Header guards and `static` functions | Clean module interfaces with private helpers |

Dynamic memory allocation is not used. A fixed maximum of 100 records is sufficient for the scope and avoids allocation failures.