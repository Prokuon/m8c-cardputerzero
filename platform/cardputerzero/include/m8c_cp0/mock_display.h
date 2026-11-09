#ifndef M8C_CP0_MOCK_DISPLAY_H
#define M8C_CP0_MOCK_DISPLAY_H

#include <stddef.h>
#include <stdint.h>

#include "m8c_cp0/display_sink.h"

typedef struct m8c_cp0_mock_display {
  size_t present_calls;
  m8c_cp0_rect last_rect;
  size_t last_stride;
  uint32_t last_checksum;
  uint64_t total_pixels;
  bool rejected;
} m8c_cp0_mock_display;

void m8c_cp0_mock_display_init(
    m8c_cp0_mock_display *display,
    m8c_cp0_display_sink *sink);

#endif

