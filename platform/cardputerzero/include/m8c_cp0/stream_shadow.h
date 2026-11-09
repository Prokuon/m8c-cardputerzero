#ifndef M8C_CP0_STREAM_SHADOW_H
#define M8C_CP0_STREAM_SHADOW_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "m8c_cp0/rect.h"

typedef struct m8c_cp0_stream_shadow {
  uint64_t packets;
  uint64_t rectangles;
  uint64_t characters;
  uint64_t waveforms;
  uint64_t joypad_reports;
  uint64_t system_info_reports;
  uint64_t invalid_packets;
  bool system_info_valid;
  uint8_t hardware_type;
  uint8_t firmware_major;
  uint8_t firmware_minor;
  uint8_t firmware_build;
  uint8_t font_mode;
  uint16_t last_waveform_points;
  bool draw_bounds_valid;
  m8c_cp0_rect draw_bounds;
} m8c_cp0_stream_shadow;

void m8c_cp0_stream_shadow_init(m8c_cp0_stream_shadow *shadow);
bool m8c_cp0_stream_shadow_process(
    m8c_cp0_stream_shadow *shadow,
    const uint8_t *packet,
    size_t size);

#endif

