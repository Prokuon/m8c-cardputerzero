#include "m8c_cp0/frame.h"

bool m8c_cp0_frame_init(
    m8c_cp0_frame *frame,
    uint16_t *pixels,
    size_t pixel_count,
    size_t stride) {
  if (frame == NULL || pixels == NULL || stride < M8C_CP0_DISPLAY_WIDTH ||
      pixel_count < stride * M8C_CP0_DISPLAY_HEIGHT) {
    return false;
  }
  frame->pixels = pixels;
  frame->pixel_count = pixel_count;
  frame->stride = stride;
  m8c_cp0_dirty_rects_init(&frame->dirty);
  return true;
}

uint16_t m8c_cp0_rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((uint16_t)(r & 0xF8u) << 8u) |
                    ((uint16_t)(g & 0xFCu) << 3u) |
                    ((uint16_t)b >> 3u));
}

void m8c_cp0_frame_invalidate_all(m8c_cp0_frame *frame) {
  if (frame != NULL) {
    m8c_cp0_dirty_rects_invalidate_all(&frame->dirty);
  }
}

bool m8c_cp0_frame_fill(m8c_cp0_frame *frame, uint16_t color) {
  if (frame == NULL || frame->pixels == NULL) {
    return false;
  }
  for (size_t y = 0; y < M8C_CP0_DISPLAY_HEIGHT; ++y) {
    for (size_t x = 0; x < M8C_CP0_DISPLAY_WIDTH; ++x) {
      frame->pixels[y * frame->stride + x] = color;
    }
  }
  m8c_cp0_frame_invalidate_all(frame);
  return true;
}

bool m8c_cp0_frame_fill_rect(
    m8c_cp0_frame *frame,
    m8c_cp0_rect rect,
    uint16_t color) {
  if (frame == NULL || frame->pixels == NULL || !m8c_cp0_rect_valid(rect)) {
    return false;
  }
  const uint32_t right = m8c_cp0_rect_right(rect) > M8C_CP0_DISPLAY_WIDTH
                             ? M8C_CP0_DISPLAY_WIDTH
                             : m8c_cp0_rect_right(rect);
  const uint32_t bottom = m8c_cp0_rect_bottom(rect) > M8C_CP0_DISPLAY_HEIGHT
                              ? M8C_CP0_DISPLAY_HEIGHT
                              : m8c_cp0_rect_bottom(rect);
  if (rect.x >= right || rect.y >= bottom) {
    return false;
  }

  for (uint32_t y = rect.y; y < bottom; ++y) {
    for (uint32_t x = rect.x; x < right; ++x) {
      frame->pixels[(size_t)y * frame->stride + x] = color;
    }
  }

  rect.w = (uint16_t)(right - rect.x);
  rect.h = (uint16_t)(bottom - rect.y);
  return m8c_cp0_dirty_rects_add(&frame->dirty, rect);
}

bool m8c_cp0_frame_set_pixel(
    m8c_cp0_frame *frame,
    uint16_t x,
    uint16_t y,
    uint16_t color) {
  if (frame == NULL || frame->pixels == NULL ||
      x >= M8C_CP0_DISPLAY_WIDTH || y >= M8C_CP0_DISPLAY_HEIGHT) {
    return false;
  }
  frame->pixels[(size_t)y * frame->stride + x] = color;
  return m8c_cp0_dirty_rects_add(
      &frame->dirty, (m8c_cp0_rect){.x = x, .y = y, .w = 1, .h = 1});
}

bool m8c_cp0_frame_present(
    m8c_cp0_frame *frame,
    const m8c_cp0_display_sink *sink) {
  if (frame == NULL || sink == NULL || sink->present_rect == NULL ||
      frame->pixels == NULL || m8c_cp0_dirty_rects_empty(&frame->dirty)) {
    return false;
  }

  bool ok = true;
  if (frame->dirty.full) {
    ok = sink->present_rect(
        sink->context,
        (m8c_cp0_rect){.x = 0,
                       .y = 0,
                       .w = M8C_CP0_DISPLAY_WIDTH,
                       .h = M8C_CP0_DISPLAY_HEIGHT},
        frame->pixels,
        frame->stride);
  } else {
    for (size_t i = 0; i < frame->dirty.count; ++i) {
      const m8c_cp0_rect rect = frame->dirty.rects[i];
      const uint16_t *origin =
          frame->pixels + (size_t)rect.y * frame->stride + rect.x;
      if (!sink->present_rect(
              sink->context, rect, origin, frame->stride)) {
        ok = false;
        break;
      }
    }
  }

  if (ok) {
    m8c_cp0_dirty_rects_clear(&frame->dirty);
  }
  return ok;
}

