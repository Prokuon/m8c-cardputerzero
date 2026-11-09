#include <stdlib.h>

#include "m8c_cp0/frame.h"
#include "m8c_cp0/mock_display.h"
#include "test_assert.h"

int main(void) {
  const size_t pixels_count =
      M8C_CP0_DISPLAY_WIDTH * M8C_CP0_DISPLAY_HEIGHT;
  uint16_t *pixels = calloc(pixels_count, sizeof(uint16_t));
  CHECK_TRUE(pixels != NULL);

  m8c_cp0_frame frame;
  CHECK_TRUE(m8c_cp0_frame_init(
      &frame, pixels, pixels_count, M8C_CP0_DISPLAY_WIDTH));
  CHECK_EQ_U32(0xF800, m8c_cp0_rgb565(255, 0, 0));
  CHECK_EQ_U32(0x07E0, m8c_cp0_rgb565(0, 255, 0));
  CHECK_EQ_U32(0x001F, m8c_cp0_rgb565(0, 0, 255));

  CHECK_TRUE(m8c_cp0_frame_fill(&frame, m8c_cp0_rgb565(4, 8, 12)));
  m8c_cp0_mock_display mock;
  m8c_cp0_display_sink sink;
  m8c_cp0_mock_display_init(&mock, &sink);
  CHECK_TRUE(m8c_cp0_frame_present(&frame, &sink));
  CHECK_EQ_U32(1, mock.present_calls);
  CHECK_EQ_U32(M8C_CP0_DISPLAY_WIDTH, mock.last_rect.w);
  CHECK_EQ_U32(M8C_CP0_DISPLAY_HEIGHT, mock.last_rect.h);
  CHECK_EQ_U32(pixels_count, mock.total_pixels);
  CHECK_TRUE(m8c_cp0_dirty_rects_empty(&frame.dirty));

  CHECK_TRUE(m8c_cp0_frame_set_pixel(&frame, 5, 7, 0xABCD));
  CHECK_EQ_U32(0xABCD, frame.pixels[7 * M8C_CP0_DISPLAY_WIDTH + 5]);
  CHECK_TRUE(m8c_cp0_frame_present(&frame, &sink));
  CHECK_EQ_U32(2, mock.present_calls);
  CHECK_EQ_U32(1, mock.last_rect.w);
  CHECK_EQ_U32(1, mock.last_rect.h);

  CHECK_TRUE(m8c_cp0_frame_fill_rect(
      &frame,
      (m8c_cp0_rect){.x = 319, .y = 239, .w = 4, .h = 4},
      0x1234));
  CHECK_TRUE(m8c_cp0_frame_present(&frame, &sink));
  CHECK_EQ_U32(1, mock.last_rect.w);
  CHECK_EQ_U32(1, mock.last_rect.h);

  free(pixels);
  return 0;
}

