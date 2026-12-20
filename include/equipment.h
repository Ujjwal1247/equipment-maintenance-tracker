#ifndef EQUIPMENT_H
#define EQUIPMENT_H

#include "date_utils.h"
#include "result_codes.h"

#define MAX_EQUIPMENT 100
#define ID_LENGTH     10   /* includes the terminating '\0' */
#define NAME_LENGTH   50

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

#ifdef __cplusplus
extern "C" {
#endif

void       initEquipmentList(EquipmentList *list);
ResultCode addEquipment(EquipmentList *list, const Equipment *item);
ResultCode findEquipmentById(const EquipmentList *list, const char *id, int *indexOut);
ResultCode removeEquipment(EquipmentList *list, const char *id);
ResultCode recordService(EquipmentList *list, const char *id, Date serviceDate);

#ifdef __cplusplus
}
#endif

#endif /* EQUIPMENT_H */
