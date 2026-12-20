#ifndef REPORT_H
#define REPORT_H

#include <stdbool.h>
#include <stdio.h>
#include "equipment.h"

#define DUE_SOON_DAYS 7

typedef enum {
    STATUS_OK,
    STATUS_DUE_SOON,
    STATUS_OVERDUE
} MaintenanceStatus;

#ifdef __cplusplus
extern "C" {
#endif

ResultCode        calculateDaysRemaining(const Equipment *item, Date today, int *daysOut);
MaintenanceStatus determineStatus(int daysRemaining);
const char       *statusToString(MaintenanceStatus status);
int               countByStatus(const EquipmentList *list, Date today, MaintenanceStatus status);
ResultCode        printMaintenanceReport(FILE *out, const EquipmentList *list,
                                         Date today, bool overdueOnly);

#ifdef __cplusplus
}
#endif

#endif /* REPORT_H */
