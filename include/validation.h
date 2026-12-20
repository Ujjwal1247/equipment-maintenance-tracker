#ifndef VALIDATION_H
#define VALIDATION_H

#include <stddef.h>
#include "result_codes.h"

#define MIN_SERVICE_INTERVAL 1
#define MAX_SERVICE_INTERVAL 365

#ifdef __cplusplus
extern "C" {
#endif

ResultCode validateEquipmentId(const char *id);
ResultCode validateEquipmentName(const char *name);
ResultCode validateServiceInterval(int days);

ResultCode parseInteger(const char *text, int *valueOut);
ResultCode readLine(char *buffer, size_t size);
ResultCode readInt(const char *prompt, int *valueOut);

#ifdef __cplusplus
}
#endif

#endif /* VALIDATION_H */
