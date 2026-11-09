#ifndef M8C_CP0_SYSTEM_TELEMETRY_H
#define M8C_CP0_SYSTEM_TELEMETRY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

bool m8c_cp0_parse_first_int(const char *text, int *value);
bool m8c_cp0_parse_thermal_millidegrees(
    const char *text,
    int *temperature_c);
bool m8c_cp0_parse_mem_available_mb(
    const char *meminfo,
    unsigned *available_mb);

bool m8c_cp0_read_first_int(
    const char *path,
    int *value);
bool m8c_cp0_read_thermal_file(
    const char *path,
    int *temperature_c);
bool m8c_cp0_read_mem_available_mb(
    const char *path,
    unsigned *available_mb);

#endif

