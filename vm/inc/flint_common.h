
#ifndef __FLINT_COMMON_H
#define __FLINT_COMMON_H

#include "flint_std.h"

#define FLINT_VERSION_MAJOR         2
#define FLINT_VERSION_MINOR         7
#define FLINT_VERSION_PATCH         0

#define LENGTH(_array)              (sizeof(_array) / sizeof(_array[0]))

#define KILO_BYTE(_value)           ((_value) * 1024)
#define MEGA_BYTE(_value)           ((_value) * KILO_BYTE(1024))

constexpr uint32_t Hash(const char *txt, uint16_t length = 0xFFFF, uint32_t initValue = 0) {
    uint16_t index = 0;
    uint32_t h = initValue;
    while (txt[index] && index < length) {
        h = 31 * h + (uint8_t)txt[index];
        index++;
    }
    return h;
}

uint16_t Crc16(const uint8_t *data, uint32_t length, uint16_t initValue = 0xFFFF);

int64_t UnixTime(uint16_t year, uint8_t month, uint8_t day, uint8_t hour, uint8_t minute, uint8_t second);

const char *GetNextArgName(const char *desc);
uint16_t GetArgNameLength(const char *desc);
uint8_t GetArgCount(const char *desc);
uint8_t GetArgSlotCount(const char *desc);

#endif /* __FLINT_COMMON_H */
