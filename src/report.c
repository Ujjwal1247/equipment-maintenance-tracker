#include "report.h"
#include "validation.h"

#include <stdio.h>

#define TEXT_BUFFER_SIZE 32
#define STATUS_TEXT_SIZE 48

/* Next due date = last service date + service interval.
 * Precondition: the item has a valid date and interval. */
static Date nextDueDate(const Equipment *item)
{
    return addDaysToDate(item->lastServiceDate, item->serviceIntervalDays);
}

static void formatDate(Date date, char *buffer, size_t size)
{
    snprintf(buffer, size, "%04d-%02d-%02d", date.year, date.month, date.day);
}

/* Builds text such as "OVERDUE (11 days late)" or "DUE SOON (1 day left)". */
static void formatStatusText(MaintenanceStatus status, int daysRemaining,
                             char *buffer, size_t size)
{
    int days = (status == STATUS_OVERDUE) ? -daysRemaining : daysRemaining;
    const char *unit = (days == 1) ? "day" : "days";
    const char *suffix = (status == STATUS_OVERDUE) ? "late" : "left";

    snprintf(buffer, size, "%s (%d %s %s)", statusToString(status), days, unit, suffix);
}

/* Positive: days until the next service. Zero: due today.
 * Negative: days past due. */
ResultCode calculateDaysRemaining(const Equipment *item, Date today, int *daysOut)
{
    if (item == NULL || daysOut == NULL) {
        return RESULT_NULL_POINTER;
    }
    if (!isValidDate(today) || !isValidDate(item->lastServiceDate) ||
        validateServiceInterval(item->serviceIntervalDays) != RESULT_OK) {
        return RESULT_INVALID_INPUT;
    }

    *daysOut = daysBetween(today, nextDueDate(item));
    return RESULT_OK;
}

MaintenanceStatus determineStatus(int daysRemaining)
{
    if (daysRemaining < 0) {
        return STATUS_OVERDUE;
    }
    if (daysRemaining <= DUE_SOON_DAYS) {
        return STATUS_DUE_SOON;
    }
    return STATUS_OK;
}

const char *statusToString(MaintenanceStatus status)
{
    switch (status) {
    case STATUS_OK:
        return "OK";
    case STATUS_DUE_SOON:
        return "DUE SOON";
    case STATUS_OVERDUE:
        return "OVERDUE";
    default:
        return "UNKNOWN";
    }
}

/* Returns 0 for a NULL or empty list, or if 'today' is invalid. */
int countByStatus(const EquipmentList *list, Date today, MaintenanceStatus status)
{
    int count = 0;

    if (list == NULL) {
        return 0;
    }

    for (int i = 0; i < list->count; i++) {
        int daysRemaining;

        if (calculateDaysRemaining(&list->items[i], today, &daysRemaining) == RESULT_OK &&
            determineStatus(daysRemaining) == status) {
            count++;
        }
    }
    return count;
}

/* Prints one row per machine (or only overdue machines) and a summary of the
 * whole list. */
ResultCode printMaintenanceReport(FILE *out, const EquipmentList *list,
                                  Date today, bool overdueOnly)
{
    int printed = 0;

    if (out == NULL || list == NULL) {
        return RESULT_NULL_POINTER;
    }
    if (!isValidDate(today)) {
        return RESULT_INVALID_INPUT;
    }
    if (list->count == 0) {
        fprintf(out, "No equipment records.\n");
        return RESULT_OK;
    }

    fprintf(out, "%-10s %-24s %-12s %-12s %s\n",
            "ID", "NAME", "LAST SERVICE", "NEXT DUE", "STATUS");

    for (int i = 0; i < list->count; i++) {
        const Equipment *item = &list->items[i];
        char lastText[TEXT_BUFFER_SIZE];
        char dueText[TEXT_BUFFER_SIZE];
        char statusText[STATUS_TEXT_SIZE];
        int daysRemaining;
        MaintenanceStatus status;
        ResultCode result = calculateDaysRemaining(item, today, &daysRemaining);

        if (result != RESULT_OK) {
            return result;
        }

        status = determineStatus(daysRemaining);
        if (overdueOnly && status != STATUS_OVERDUE) {
            continue;
        }

        formatDate(item->lastServiceDate, lastText, sizeof lastText);
        formatDate(nextDueDate(item), dueText, sizeof dueText);
        formatStatusText(status, daysRemaining, statusText, sizeof statusText);

        fprintf(out, "%-10s %-24.24s %-12s %-12s %s\n",
                item->id, item->name, lastText, dueText, statusText);
        printed++;
    }

    if (printed == 0) {
        fprintf(out, "No machines to display.\n");
    }

    fprintf(out, "\nTotal: %d | Overdue: %d | Due soon: %d | OK: %d\n",
            list->count,
            countByStatus(list, today, STATUS_OVERDUE),
            countByStatus(list, today, STATUS_DUE_SOON),
            countByStatus(list, today, STATUS_OK));
    return RESULT_OK;
}
