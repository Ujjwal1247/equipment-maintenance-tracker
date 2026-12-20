#ifndef REPORT_H
#define REPORT_H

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

int               calculateDaysRemaining(const Equipment *item, Date today);
MaintenanceStatus determineStatus(int daysRemaining);
int               countByStatus(const EquipmentList *list, Date today, MaintenanceStatus status);

#ifdef __cplusplus
}
#endif

#endif /* REPORT_H */
