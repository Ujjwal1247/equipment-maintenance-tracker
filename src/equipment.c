#include "equipment.h"
#include "validation.h"

#include <string.h>

void initEquipmentList(EquipmentList *list)
{
    if (list != NULL) {
        list->count = 0;
    }
}

/* Searches by exact (case-sensitive) ID. On success, *indexOut holds the
 * position in list->items. */
ResultCode findEquipmentById(const EquipmentList *list, const char *id, int *indexOut)
{
    if (list == NULL || id == NULL || indexOut == NULL) {
        return RESULT_NULL_POINTER;
    }

    for (int i = 0; i < list->count; i++) {
        if (strcmp(list->items[i].id, id) == 0) {
            *indexOut = i;
            return RESULT_OK;
        }
    }
    return RESULT_NOT_FOUND;
}

/* Preconditions: item->id and item->name are null-terminated strings. */
ResultCode addEquipment(EquipmentList *list, const Equipment *item)
{
    ResultCode result;
    int existingIndex;

    if (list == NULL || item == NULL) {
        return RESULT_NULL_POINTER;
    }

    result = validateEquipmentId(item->id);
    if (result != RESULT_OK) {
        return result;
    }
    result = validateEquipmentName(item->name);
    if (result != RESULT_OK) {
        return result;
    }
    result = validateServiceInterval(item->serviceIntervalDays);
    if (result != RESULT_OK) {
        return result;
    }
    if (!isValidDate(item->lastServiceDate)) {
        return RESULT_INVALID_INPUT;
    }

    if (findEquipmentById(list, item->id, &existingIndex) == RESULT_OK) {
        return RESULT_DUPLICATE;
    }
    if (list->count >= MAX_EQUIPMENT) {
        return RESULT_STORAGE_FULL;
    }

    list->items[list->count] = *item;
    list->count++;
    return RESULT_OK;
}

/* Removes the record and shifts later records up to close the gap. */
ResultCode removeEquipment(EquipmentList *list, const char *id)
{
    int index;
    ResultCode result;

    if (list == NULL || id == NULL) {
        return RESULT_NULL_POINTER;
    }

    result = findEquipmentById(list, id, &index);
    if (result != RESULT_OK) {
        return result;
    }

    for (int i = index; i < list->count - 1; i++) {
        list->items[i] = list->items[i + 1];
    }
    list->count--;
    return RESULT_OK;
}

/* Updates the last service date. The new date must be valid and must not be
 * earlier than the current last service date. */
ResultCode recordService(EquipmentList *list, const char *id, Date serviceDate)
{
    int index;
    ResultCode result;

    if (list == NULL || id == NULL) {
        return RESULT_NULL_POINTER;
    }
    if (!isValidDate(serviceDate)) {
        return RESULT_INVALID_INPUT;
    }

    result = findEquipmentById(list, id, &index);
    if (result != RESULT_OK) {
        return result;
    }

    if (daysBetween(list->items[index].lastServiceDate, serviceDate) < 0) {
        return RESULT_INVALID_INPUT;
    }

    list->items[index].lastServiceDate = serviceDate;
    return RESULT_OK;
}
