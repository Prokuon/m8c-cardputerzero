#include "m8c_cp0/mock_display.h"

static uint32_t checksum_rect(
    m8c_cp0_rect rect,
    const uint16_t *pixels,
    size_t stride) {
  uint32_t checksum = 2166136261u;
  for (uint16_t y = 0; y < rect.h; ++y) {
    for (uint16_t x = 0; x < rect.w; ++x) {
      checksum ^= pixels[(size_t)y * stride + x];
      checksum *= 16777619u;
    }
  }
  return checksum;
}

static bool mock_present_rect(
    void *context,
    m8c_cp0_rect rect,
    const uint16_t *pixels,
    size_t stride) {
  m8c_cp0_mock_display *display = (m8c_cp0_mock_display *)context;
  if (display == NULL || pixels == NULL || !m8c_cp0_rect_valid(rect) ||
      stride < rect.w) {
    if (display != NULL) {
      display->rejected = true;
    }
    return false;
  }
  display->present_calls++;
  display->last_rect = rect;
  display->last_stride = stride;
  display->last_checksum = checksum_rect(rect, pixels, stride);
  display->total_pixels += (uint64_t)rect.w * rect.h;
  return true;
}

void m8c_cp0_mock_display_init(
    m8c_cp0_mock_display *display,
    m8c_cp0_display_sink *sink) {
  if (display == NULL || sink == NULL) {
    return;
  }
  *display = (m8c_cp0_mock_display){0};
  sink->context = display;
  sink->present_rect = mock_present_rect;
  sink->shutdown = NULL;
}

