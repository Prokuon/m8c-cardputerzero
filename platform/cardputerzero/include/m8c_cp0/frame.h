#ifndef M8C_CP0_FRAME_H
#define M8C_CP0_FRAME_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "m8c_cp0/dirty_rects.h"
#include "m8c_cp0/display_sink.h"

typedef struct m8c_cp0_frame {
  uint16_t *pixels;
  size_t pixel_count;
  size_t stride;
  m8c_cp0_dirty_rects dirty;
} m8c_cp0_frame;

bool m8c_cp0_frame_init(
    m8c_cp0_frame *frame,
    uint16_t *pixels,
    size_t pixel_count,
    size_t stride);
uint16_t m8c_cp0_rgb565(uint8_t r, uint8_t g, uint8_t b);
void m8c_cp0_frame_invalidate_all(m8c_cp0_frame *frame);
bool m8c_cp0_frame_fill(m8c_cp0_frame *frame, uint16_t color);
bool m8c_cp0_frame_fill_rect(
    m8c_cp0_frame *frame,
    m8c_cp0_rect rect,
    uint16_t color);
bool m8c_cp0_frame_set_pixel(
    m8c_cp0_frame *frame,
    uint16_t x,
    uint16_t y,
    uint16_t color);
bool m8c_cp0_frame_present(
    m8c_cp0_frame *frame,
    const m8c_cp0_display_sink *sink);

#endif

