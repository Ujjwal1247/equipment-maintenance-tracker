#ifndef FILE_HANDLER_H
#define FILE_HANDLER_H

#include "equipment.h"

#ifdef __cplusplus
extern "C" {
#endif

ResultCode saveEquipmentToFile(const EquipmentList *list, const char *path);
ResultCode loadEquipmentFromFile(EquipmentList *list, const char *path);

#ifdef __cplusplus
}
#endif

#endif /* FILE_HANDLER_H */
