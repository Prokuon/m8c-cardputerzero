#include <string.h>

#include "m8c_cp0/linux_fbdev.h"
#include "test_assert.h"

int main(void) {
  static uint16_t source[320u * 170u];
  static uint8_t mapping[320u * 170u * 2u];
  for (size_t index = 0; index < 320u * 170u; ++index) {
    source[index] = (uint16_t)(index * 17u + 3u);
  }
  memset(mapping, 0, sizeof(mapping));

  m8c_cp0_linux_fbdev framebuffer = {
      .mapping = mapping,
      .mapping_size = sizeof(mapping),
      .opened = true,
  };
  framebuffer.variable.xres = 320;
  framebuffer.variable.yres = 170;
  framebuffer.variable.bits_per_pixel = 16;
  framebuffer.fixed.line_length = 320u * 2u;

  const m8c_cp0_rect rect = {.x = 10, .y = 70, .w = 300, .h = 22};
  const uint16_t *origin =
      source + (size_t)rect.y * 320u + rect.x;
  CHECK_TRUE(m8c_cp0_linux_fbdev_present_rect(
      &framebuffer, rect, origin, 320));

  const uint16_t *written = (const uint16_t *)mapping;
  CHECK_EQ_U32(source[(size_t)rect.y * 320u + rect.x],
               written[(size_t)rect.y * 320u + rect.x]);
  CHECK_EQ_U32(
      source[((size_t)rect.y + rect.h - 1u) * 320u +
             rect.x + rect.w - 1u],
      written[((size_t)rect.y + rect.h - 1u) * 320u +
              rect.x + rect.w - 1u]);
  CHECK_EQ_U32(0, written[(size_t)(rect.y - 1u) * 320u + rect.x]);
  CHECK_FALSE(m8c_cp0_linux_fbdev_present_rect(
      &framebuffer,
      (m8c_cp0_rect){.x = 319, .y = 169, .w = 2, .h = 2},
      origin,
      320));
  return 0;
}
