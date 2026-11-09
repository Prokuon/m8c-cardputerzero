#include <stdlib.h>

#include "m8c_cp0/stream_renderer.h"
#include "test_assert.h"

int main(void) {
  const size_t width = 320;
  const size_t height = 240;
  uint16_t *pixels = calloc(width * height, sizeof(*pixels));
  CHECK_TRUE(pixels != NULL);

  m8c_cp0_stream_renderer renderer;
  CHECK_TRUE(m8c_cp0_stream_renderer_init(
      &renderer, pixels, width * height, width, height, width));
  CHECK_TRUE(m8c_cp0_stream_renderer_has_dirty(&renderer));

  m8c_cp0_rect dirty;
  CHECK_TRUE(m8c_cp0_stream_renderer_take_dirty_rect(
      &renderer, &dirty));
  CHECK_EQ_U32(0, dirty.x);
  CHECK_EQ_U32(0, dirty.y);
  CHECK_EQ_U32(width, dirty.w);
  CHECK_EQ_U32(height, dirty.h);

  const uint8_t background[] = {
      0xFE, 0x00, 0x00, 0x00, 0x00,
      0x40, 0x01, 0xF0, 0x00,
      0x00, 0x00, 0x00,
  };
  CHECK_TRUE(m8c_cp0_stream_renderer_process_packet(
      &renderer, background, sizeof(background)));
  CHECK_TRUE(m8c_cp0_stream_renderer_take_dirty_rect(
      &renderer, &dirty));
  CHECK_EQ_U32(width, dirty.w);
  CHECK_EQ_U32(height, dirty.h);
  CHECK_EQ_U32(0, pixels[0]);

  const uint8_t character[] = {
      0xFD, 'A', 0x00, 0x00, 0x00, 0x00,
      0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00,
  };
  CHECK_TRUE(m8c_cp0_stream_renderer_process_packet(
      &renderer, character, sizeof(character)));
  CHECK_TRUE(m8c_cp0_stream_renderer_take_dirty_rect(
      &renderer, &dirty));
  CHECK_EQ_U32(0, dirty.x);
  CHECK_EQ_U32(3, dirty.y);
  CHECK_EQ_U32(5, dirty.w);
  CHECK_EQ_U32(7, dirty.h);
  CHECK_EQ_U32(0xFFFF, pixels[3 * width + 1]);

  m8c_cp0_stream_renderer_invalidate_all(&renderer);
  CHECK_TRUE(m8c_cp0_stream_renderer_take_dirty_rect(
      &renderer, &dirty));
  CHECK_EQ_U32(width, dirty.w);
  CHECK_EQ_U32(height, dirty.h);

  const uint8_t system_info[] = {
      0xFF, 0x00, 0x06, 0x02, 0x01, 0x00,
  };
  CHECK_TRUE(m8c_cp0_stream_renderer_process_packet(
      &renderer, system_info, sizeof(system_info)));
  CHECK_TRUE(renderer.font_mode_valid);
  CHECK_TRUE(renderer.system_info_valid);
  CHECK_EQ_U32(0, renderer.hardware_type);
  CHECK_EQ_U32(6, renderer.firmware_major);
  CHECK_EQ_U32(2, renderer.firmware_minor);
  CHECK_EQ_U32(1, renderer.firmware_build);
  CHECK_EQ_U32(0, renderer.font_mode);

  const uint8_t invalid[] = {0x01};
  CHECK_FALSE(m8c_cp0_stream_renderer_process_packet(
      &renderer, invalid, sizeof(invalid)));
  CHECK_EQ_U32(1, renderer.invalid_packets);
  CHECK_EQ_U32(1, renderer.rectangles);
  CHECK_EQ_U32(1, renderer.characters);
  CHECK_EQ_U32(4, renderer.packets);

  m8c_cp0_stream_renderer_set_content_y_offset(&renderer, -1);
  CHECK_TRUE(m8c_cp0_stream_renderer_take_dirty_rect(
      &renderer, &dirty));
  const uint8_t shifted_character[] = {
      0xFD, 'B', 0x10, 0x00, 0x14, 0x00,
      0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00,
  };
  CHECK_TRUE(m8c_cp0_stream_renderer_process_packet(
      &renderer, shifted_character, sizeof(shifted_character)));
  CHECK_TRUE(m8c_cp0_stream_renderer_take_dirty_rect(
      &renderer, &dirty));
  CHECK_EQ_U32(16, dirty.x);
  CHECK_EQ_U32(22, dirty.y);
  CHECK_EQ_U32(5, dirty.w);
  CHECK_EQ_U32(7, dirty.h);

  free(pixels);
  return 0;
}
