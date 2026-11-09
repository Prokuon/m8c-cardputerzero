#include "m8c_cp0/system_telemetry.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool m8c_cp0_parse_first_int(const char *text, int *value) {
  if (text == NULL || value == NULL) {
    return false;
  }
  char *end = NULL;
  errno = 0;
  const long parsed = strtol(text, &end, 10);
  if (errno != 0 || end == text || parsed < -2147483647L ||
      parsed > 2147483647L) {
    return false;
  }
  *value = (int)parsed;
  return true;
}

bool m8c_cp0_parse_thermal_millidegrees(
    const char *text,
    int *temperature_c) {
  int millidegrees;
  if (!m8c_cp0_parse_first_int(text, &millidegrees)) {
    return false;
  }
  if (millidegrees >= 0) {
    *temperature_c = (millidegrees + 500) / 1000;
  } else {
    *temperature_c = (millidegrees - 500) / 1000;
  }
  return true;
}

bool m8c_cp0_parse_mem_available_mb(
    const char *meminfo,
    unsigned *available_mb) {
  if (meminfo == NULL || available_mb == NULL) {
    return false;
  }
  const char *line = strstr(meminfo, "MemAvailable:");
  if (line == NULL) {
    return false;
  }
  line += strlen("MemAvailable:");
  while (*line != '\0' && isspace((unsigned char)*line)) {
    ++line;
  }
  char *end = NULL;
  errno = 0;
  const unsigned long kb = strtoul(line, &end, 10);
  if (errno != 0 || end == line) {
    return false;
  }
  *available_mb = (unsigned)(kb / 1024u);
  return true;
}

static bool read_text_file(
    const char *path,
    char *buffer,
    size_t buffer_size) {
  if (path == NULL || buffer == NULL || buffer_size == 0) {
    return false;
  }
  FILE *file = fopen(path, "r");
  if (file == NULL) {
    return false;
  }
  size_t offset = 0;
  while (offset + 1 < buffer_size) {
    const size_t count =
        fread(buffer + offset, 1, buffer_size - offset - 1, file);
    offset += count;
    if (count == 0) {
      break;
    }
  }
  buffer[offset] = '\0';
  const bool ok = !ferror(file);
  fclose(file);
  return ok;
}

bool m8c_cp0_read_first_int(
    const char *path,
    int *value) {
  char text[64];
  return read_text_file(path, text, sizeof(text)) &&
         m8c_cp0_parse_first_int(text, value);
}

bool m8c_cp0_read_thermal_file(
    const char *path,
    int *temperature_c) {
  char text[64];
  return read_text_file(path, text, sizeof(text)) &&
         m8c_cp0_parse_thermal_millidegrees(text, temperature_c);
}

bool m8c_cp0_read_mem_available_mb(
    const char *path,
    unsigned *available_mb) {
  char text[8192];
  return read_text_file(path, text, sizeof(text)) &&
         m8c_cp0_parse_mem_available_mb(text, available_mb);
}

