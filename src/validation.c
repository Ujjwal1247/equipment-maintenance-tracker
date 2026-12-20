#include "validation.h"
#include "equipment.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INPUT_BUFFER_SIZE 32

/* ID rules: 1 to (ID_LENGTH - 1) characters; letters, digits and '-' only. */
ResultCode validateEquipmentId(const char *id)
{
    size_t length;

    if (id == NULL) {
        return RESULT_NULL_POINTER;
    }

    length = strlen(id);
    if (length == 0 || length >= ID_LENGTH) {
        return RESULT_INVALID_INPUT;
    }

    for (size_t i = 0; i < length; i++) {
        unsigned char c = (unsigned char)id[i];
        if (!isalnum(c) && c != '-') {
            return RESULT_INVALID_INPUT;
        }
    }
    return RESULT_OK;
}

/* Name rules: 1 to (NAME_LENGTH - 1) characters, at least one non-space
 * character, and no '|' because that is the file field separator. */
ResultCode validateEquipmentName(const char *name)
{
    size_t length;
    int hasVisibleCharacter = 0;

    if (name == NULL) {
        return RESULT_NULL_POINTER;
    }

    length = strlen(name);
    if (length == 0 || length >= NAME_LENGTH) {
        return RESULT_INVALID_INPUT;
    }

    for (size_t i = 0; i < length; i++) {
        unsigned char c = (unsigned char)name[i];
        if (c == '|') {
            return RESULT_INVALID_INPUT;
        }
        if (!isspace(c)) {
            hasVisibleCharacter = 1;
        }
    }
    return hasVisibleCharacter ? RESULT_OK : RESULT_INVALID_INPUT;
}

ResultCode validateServiceInterval(int days)
{
    if (days < MIN_SERVICE_INTERVAL || days > MAX_SERVICE_INTERVAL) {
        return RESULT_INVALID_INPUT;
    }
    return RESULT_OK;
}

/* Converts text such as "42" to an int. Rejects empty text, letters,
 * trailing garbage ("12abc"), decimals and numbers too big for an int. */
ResultCode parseInteger(const char *text, int *valueOut)
{
    char *end;
    long value;

    if (text == NULL || valueOut == NULL) {
        return RESULT_NULL_POINTER;
    }
    if (text[0] == '\0') {
        return RESULT_INVALID_INPUT;
    }

    errno = 0;
    value = strtol(text, &end, 10);

    if (end == text || *end != '\0' || errno == ERANGE ||
        value < INT_MIN || value > INT_MAX) {
        return RESULT_INVALID_INPUT;
    }

    *valueOut = (int)value;
    return RESULT_OK;
}

/* Reads one line from the keyboard into buffer without the newline.
 * If the line is too long, the rest is discarded and INVALID_INPUT returned. */
ResultCode readLine(char *buffer, size_t size)
{
    size_t length;
    int ch;

    if (buffer == NULL) {
        return RESULT_NULL_POINTER;
    }
    if (size < 2) {
        return RESULT_INVALID_INPUT;
    }

    if (fgets(buffer, (int)size, stdin) == NULL) {
        buffer[0] = '\0';
        return RESULT_INVALID_INPUT;   /* end of input */
    }

    length = strlen(buffer);
    if (length > 0 && buffer[length - 1] == '\n') {
        buffer[length - 1] = '\0';
        return RESULT_OK;
    }

    if (length == size - 1) {
        /* Buffer is full and there was no newline. Either the line fits
         * exactly, or there is more text waiting to be thrown away. */
        ch = getchar();
        if (ch == '\n' || ch == EOF) {
            return RESULT_OK;
        }
        while (ch != '\n' && ch != EOF) {
            ch = getchar();
        }
        return RESULT_INVALID_INPUT;
    }

    return RESULT_OK;   /* last line of input had no newline */
}

ResultCode readInt(const char *prompt, int *valueOut)
{
    char buffer[INPUT_BUFFER_SIZE];
    ResultCode result;

    if (valueOut == NULL) {
        return RESULT_NULL_POINTER;
    }
    if (prompt != NULL) {
        printf("%s", prompt);
        fflush(stdout);
    }

    result = readLine(buffer, sizeof buffer);
    if (result != RESULT_OK) {
        return result;
    }
    return parseInteger(buffer, valueOut);
}
