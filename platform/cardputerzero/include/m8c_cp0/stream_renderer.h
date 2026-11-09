#ifndef M8C_CP0_STREAM_RENDERER_H
#define M8C_CP0_STREAM_RENDERER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "m8c_cp0/rect.h"

typedef struct m8c_cp0_stream_renderer {
  uint16_t *pixels;
  size_t width;
  size_t height;
  size_t stride;
  int content_y_offset;
  int text_offset_y;
  uint8_t foreground[3];
  uint8_t background[3];
  uint8_t glyphs[94 * 7];
  uint16_t previous_waveform_size;
  uint32_t packets;
  uint32_t rectangles;
  uint32_t characters;
  uint32_t waveforms;
  uint32_t invalid_packets;
  uint8_t hardware_type;
  uint8_t firmware_major;
  uint8_t firmware_minor;
  uint8_t firmware_build;
  uint8_t font_mode;
  bool system_info_valid;
  bool font_mode_valid;
  bool dirty;
  bool dirty_full;
  size_t dirty_x0;
  size_t dirty_y0;
  size_t dirty_x1;
  size_t dirty_y1;
} m8c_cp0_stream_renderer;

bool m8c_cp0_stream_renderer_init(
    m8c_cp0_stream_renderer *renderer,
    uint16_t *pixels,
    size_t pixel_count,
    size_t width,
    size_t height,
    size_t stride);
void m8c_cp0_stream_renderer_clear(
    m8c_cp0_stream_renderer *renderer);
bool m8c_cp0_stream_renderer_process_packet(
    m8c_cp0_stream_renderer *renderer,
    const uint8_t *packet,
    size_t length);
bool m8c_cp0_stream_renderer_has_dirty(
    const m8c_cp0_stream_renderer *renderer);
void m8c_cp0_stream_renderer_invalidate_all(
    m8c_cp0_stream_renderer *renderer);
bool m8c_cp0_stream_renderer_take_dirty_rect(
    m8c_cp0_stream_renderer *renderer,
    m8c_cp0_rect *rect);
void m8c_cp0_stream_renderer_set_content_y_offset(
    m8c_cp0_stream_renderer *renderer,
    int y_offset);

#endif
