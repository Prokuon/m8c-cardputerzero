#include "m8c_cp0/stream_renderer.h"

#include <string.h>

#include "m8c_cp0/frame.h"

/*
 * The M8C protocol provides glyph indices rather than font files. Reuse
 * m8c's embedded 5x7 bitmap font without exposing a conflicting upstream
 * symbol name.
 */
#define font_v1_small m8c_cp0_source_font_v1_small
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpedantic"
#endif
#include "../../../third_party/laamaa-m8c/font1.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
#undef font_v1_small

#define M8_GLYPH_COUNT 94u
#define M8_GLYPH_WIDTH 5u
#define M8_GLYPH_HEIGHT 7u
#define M8_WAVEFORM_HEIGHT 24u

static uint16_t read_u16(const uint8_t *data) {
  return (uint16_t)(data[0] | ((uint16_t)data[1] << 8u));
}

static uint32_t read_u32(const uint8_t *data) {
  return (uint32_t)data[0] |
         ((uint32_t)data[1] << 8u) |
         ((uint32_t)data[2] << 16u) |
         ((uint32_t)data[3] << 24u);
}

static void clear_dirty(m8c_cp0_stream_renderer *renderer) {
  renderer->dirty = false;
  renderer->dirty_full = false;
  renderer->dirty_x0 = renderer->width;
  renderer->dirty_y0 = renderer->height;
  renderer->dirty_x1 = 0;
  renderer->dirty_y1 = 0;
}

static void mark_dirty(
    m8c_cp0_stream_renderer *renderer,
    size_t x0,
    size_t y0,
    size_t x1,
    size_t y1) {
  if (x0 >= renderer->width || y0 >= renderer->height) {
    return;
  }
  if (x1 >= renderer->width) {
    x1 = renderer->width - 1;
  }
  if (y1 >= renderer->height) {
    y1 = renderer->height - 1;
  }
  if (!renderer->dirty) {
    renderer->dirty = true;
    renderer->dirty_x0 = x0;
    renderer->dirty_y0 = y0;
    renderer->dirty_x1 = x1;
    renderer->dirty_y1 = y1;
    return;
  }
  if (x0 < renderer->dirty_x0) {
    renderer->dirty_x0 = x0;
  }
  if (y0 < renderer->dirty_y0) {
    renderer->dirty_y0 = y0;
  }
  if (x1 > renderer->dirty_x1) {
    renderer->dirty_x1 = x1;
  }
  if (y1 > renderer->dirty_y1) {
    renderer->dirty_y1 = y1;
  }
}

static bool decode_font(m8c_cp0_stream_renderer *renderer) {
  const uint8_t *bmp = m8c_cp0_source_font_v1_small.image_data;
  const size_t size = (size_t)m8c_cp0_source_font_v1_small.image_size;
  if (size < 54 || bmp[0] != 'B' || bmp[1] != 'M') {
    return false;
  }

  const uint32_t offset = read_u32(bmp + 10);
  const uint32_t width = read_u32(bmp + 18);
  const int32_t signed_height = (int32_t)read_u32(bmp + 22);
  const uint16_t bpp = read_u16(bmp + 28);
  if (bpp != 1 || width < M8_GLYPH_COUNT * M8_GLYPH_WIDTH ||
      signed_height == 0) {
    return false;
  }
  const uint32_t height =
      (uint32_t)(signed_height < 0 ? -signed_height : signed_height);
  if (height < M8_GLYPH_HEIGHT) {
    return false;
  }
  const size_t row_stride = ((width + 31u) / 32u) * 4u;
  if ((size_t)offset + row_stride * height > size) {
    return false;
  }

  memset(renderer->glyphs, 0, sizeof(renderer->glyphs));
  for (size_t glyph = 0; glyph < M8_GLYPH_COUNT; ++glyph) {
    for (size_t row = 0; row < M8_GLYPH_HEIGHT; ++row) {
      const size_t source_row =
          signed_height > 0 ? height - 1u - row : row;
      const uint8_t *pixels = bmp + offset + source_row * row_stride;
      uint8_t mask = 0;
      for (size_t column = 0; column < M8_GLYPH_WIDTH; ++column) {
        const size_t x = glyph * M8_GLYPH_WIDTH + column;
        const uint8_t bit =
            (uint8_t)((pixels[x / 8u] >> (7u - (x % 8u))) & 1u);
        if (bit != 0) {
          mask |= (uint8_t)(1u << (4u - column));
        }
      }
      renderer->glyphs[glyph * M8_GLYPH_HEIGHT + row] = mask;
    }
  }
  return true;
}

static void fill_rect(
    m8c_cp0_stream_renderer *renderer,
    size_t x,
    size_t y,
    size_t width,
    size_t height,
    uint8_t red,
    uint8_t green,
    uint8_t blue) {
  if (x >= renderer->width || y >= renderer->height ||
      width == 0 || height == 0) {
    return;
  }
  if (x + width > renderer->width) {
    width = renderer->width - x;
  }
  if (y + height > renderer->height) {
    height = renderer->height - y;
  }

  const uint16_t color = m8c_cp0_rgb565(red, green, blue);
  for (size_t row = 0; row < height; ++row) {
    uint16_t *pixels =
        renderer->pixels + (y + row) * renderer->stride + x;
    for (size_t column = 0; column < width; ++column) {
      pixels[column] = color;
    }
  }
  mark_dirty(renderer, x, y, x + width - 1, y + height - 1);
}

static bool apply_y_offset(
    const m8c_cp0_stream_renderer *renderer,
    size_t input_y,
    size_t input_height,
    size_t *output_y,
    size_t *output_height) {
  int y = (int)input_y + renderer->content_y_offset;
  size_t height = input_height;
  if (y < 0) {
    const size_t cropped = (size_t)(-y);
    if (cropped >= height) {
      return false;
    }
    height -= cropped;
    y = 0;
  }
  if ((size_t)y >= renderer->height) {
    return false;
  }
  if ((size_t)y + height > renderer->height) {
    height = renderer->height - (size_t)y;
  }
  *output_y = (size_t)y;
  *output_height = height;
  return height > 0;
}

static void draw_character(
    m8c_cp0_stream_renderer *renderer,
    uint8_t character,
    size_t x,
    size_t y,
    const uint8_t *foreground,
    const uint8_t *background) {
  if (foreground[0] != background[0] ||
      foreground[1] != background[1] ||
      foreground[2] != background[2]) {
    fill_rect(
        renderer, x, y, M8_GLYPH_WIDTH, M8_GLYPH_HEIGHT,
        background[0], background[1], background[2]);
  }
  if (character < 33 || character > 126 ||
      x >= renderer->width || y >= renderer->height) {
    return;
  }

  const uint8_t *glyph =
      renderer->glyphs +
      (size_t)(character - 33u) * M8_GLYPH_HEIGHT;
  const uint16_t color =
      m8c_cp0_rgb565(foreground[0], foreground[1], foreground[2]);
  for (size_t row = 0;
       row < M8_GLYPH_HEIGHT && y + row < renderer->height;
       ++row) {
    const uint8_t mask = glyph[row];
    for (size_t column = 0;
         column < M8_GLYPH_WIDTH && x + column < renderer->width;
         ++column) {
      if ((mask & (uint8_t)(1u << (4u - column))) != 0) {
        renderer->pixels[(y + row) * renderer->stride + x + column] =
            color;
      }
    }
  }
  mark_dirty(renderer, x, y, x + 4u, y + 6u);
}

static bool process_rectangle(
    m8c_cp0_stream_renderer *renderer,
    const uint8_t *packet,
    size_t length) {
  if (length != 5 && length != 8 && length != 9 && length != 12) {
    return false;
  }
  const size_t x = read_u16(packet + 1);
  const size_t y = read_u16(packet + 3);
  size_t width = 1;
  size_t height = 1;
  if (length == 8) {
    memcpy(renderer->foreground, packet + 5, 3);
  } else if (length == 9) {
    width = read_u16(packet + 5);
    height = read_u16(packet + 7);
  } else if (length == 12) {
    width = read_u16(packet + 5);
    height = read_u16(packet + 7);
    memcpy(renderer->foreground, packet + 9, 3);
  }

  if (x == 0 && y == 0 &&
      width >= renderer->width && height >= renderer->height) {
    memcpy(renderer->background, renderer->foreground, 3);
  }
  size_t adjusted_y = y;
  size_t adjusted_height = height;
  const bool full_screen =
      x == 0 && y == 0 &&
      width >= renderer->width && height >= renderer->height;
  if (!full_screen &&
      !apply_y_offset(
          renderer, y, height, &adjusted_y, &adjusted_height)) {
    renderer->rectangles++;
    return true;
  }
  fill_rect(
      renderer, x, adjusted_y, width, adjusted_height,
      renderer->foreground[0],
      renderer->foreground[1],
      renderer->foreground[2]);
  renderer->rectangles++;
  return true;
}

static bool process_character(
    m8c_cp0_stream_renderer *renderer,
    const uint8_t *packet,
    size_t length) {
  if (length != 12) {
    return false;
  }
  const size_t input_y =
      read_u16(packet + 4) + (size_t)renderer->text_offset_y;
  size_t adjusted_y = input_y;
  size_t adjusted_height = M8_GLYPH_HEIGHT;
  if (!apply_y_offset(
          renderer,
          input_y,
          M8_GLYPH_HEIGHT,
          &adjusted_y,
          &adjusted_height)) {
    renderer->characters++;
    return true;
  }
  draw_character(
      renderer, packet[1], read_u16(packet + 2), adjusted_y,
      packet + 6, packet + 9);
  renderer->characters++;
  return true;
}

static bool process_waveform(
    m8c_cp0_stream_renderer *renderer,
    const uint8_t *packet,
    size_t length) {
  if (length < 4 || length > 484) {
    return false;
  }
  const size_t waveform_size = length - 4;
  const size_t clear_size =
      waveform_size > renderer->previous_waveform_size
          ? waveform_size
          : renderer->previous_waveform_size;
  if (clear_size > 0) {
    fill_rect(
        renderer,
        renderer->width - clear_size,
        0,
        clear_size,
        M8_WAVEFORM_HEIGHT + 1,
        renderer->background[0],
        renderer->background[1],
        renderer->background[2]);
  }

  const uint16_t color = m8c_cp0_rgb565(packet[1], packet[2], packet[3]);
  const size_t start_x = renderer->width - waveform_size;
  for (size_t index = 0; index < waveform_size; ++index) {
    size_t value = packet[4 + index];
    if (value > M8_WAVEFORM_HEIGHT) {
      value = M8_WAVEFORM_HEIGHT;
    }
    renderer->pixels[value * renderer->stride + start_x + index] = color;
  }
  if (waveform_size > 0) {
    mark_dirty(
        renderer,
        start_x,
        0,
        renderer->width - 1,
        M8_WAVEFORM_HEIGHT);
  }
  renderer->previous_waveform_size = (uint16_t)waveform_size;
  renderer->waveforms++;
  return true;
}

bool m8c_cp0_stream_renderer_init(
    m8c_cp0_stream_renderer *renderer,
    uint16_t *pixels,
    size_t pixel_count,
    size_t width,
    size_t height,
    size_t stride) {
  if (renderer == NULL || pixels == NULL || width == 0 || height == 0 ||
      stride < width || pixel_count < stride * height) {
    return false;
  }
  memset(renderer, 0, sizeof(*renderer));
  renderer->pixels = pixels;
  renderer->width = width;
  renderer->height = height;
  renderer->stride = stride;
  renderer->content_y_offset = 0;
  renderer->text_offset_y =
      m8c_cp0_source_font_v1_small.text_offset_y;
  clear_dirty(renderer);
  if (!decode_font(renderer)) {
    return false;
  }
  m8c_cp0_stream_renderer_clear(renderer);
  return true;
}

void m8c_cp0_stream_renderer_clear(
    m8c_cp0_stream_renderer *renderer) {
  if (renderer == NULL || renderer->pixels == NULL) {
    return;
  }
  for (size_t y = 0; y < renderer->height; ++y) {
    uint16_t *row = renderer->pixels + y * renderer->stride;
    for (size_t x = 0; x < renderer->width; ++x) {
      row[x] = 0;
    }
  }
  renderer->foreground[0] = 0;
  renderer->foreground[1] = 0;
  renderer->foreground[2] = 0;
  renderer->background[0] = 0;
  renderer->background[1] = 0;
  renderer->background[2] = 0;
  clear_dirty(renderer);
  renderer->dirty = true;
  renderer->dirty_full = true;
}

bool m8c_cp0_stream_renderer_process_packet(
    m8c_cp0_stream_renderer *renderer,
    const uint8_t *packet,
    size_t length) {
  if (renderer == NULL || packet == NULL || length == 0) {
    return false;
  }
  renderer->packets++;

  bool valid;
  switch (packet[0]) {
    case 0xFE:
      valid = process_rectangle(renderer, packet, length);
      break;
    case 0xFD:
      valid = process_character(renderer, packet, length);
      break;
    case 0xFC:
      valid = process_waveform(renderer, packet, length);
      break;
    case 0xFB:
      valid = length == 3;
      break;
    case 0xFF:
      valid = length == 6;
      if (valid) {
        renderer->hardware_type = packet[1];
        renderer->firmware_major = packet[2];
        renderer->firmware_minor = packet[3];
        renderer->firmware_build = packet[4];
        renderer->font_mode = packet[5];
        renderer->system_info_valid = true;
        renderer->font_mode_valid = true;
      }
      break;
    default:
      valid = false;
      break;
  }
  if (!valid) {
    renderer->invalid_packets++;
  }
  return valid;
}

bool m8c_cp0_stream_renderer_has_dirty(
    const m8c_cp0_stream_renderer *renderer) {
  return renderer != NULL && renderer->dirty;
}

void m8c_cp0_stream_renderer_invalidate_all(
    m8c_cp0_stream_renderer *renderer) {
  if (renderer == NULL) {
    return;
  }
  renderer->dirty = true;
  renderer->dirty_full = true;
}

void m8c_cp0_stream_renderer_set_content_y_offset(
    m8c_cp0_stream_renderer *renderer,
    int y_offset) {
  if (renderer != NULL) {
    renderer->content_y_offset = y_offset;
    m8c_cp0_stream_renderer_invalidate_all(renderer);
  }
}

bool m8c_cp0_stream_renderer_take_dirty_rect(
    m8c_cp0_stream_renderer *renderer,
    m8c_cp0_rect *rect) {
  if (renderer == NULL || rect == NULL || !renderer->dirty) {
    return false;
  }
  if (renderer->dirty_full) {
    *rect = (m8c_cp0_rect){
        .x = 0,
        .y = 0,
        .w = (uint16_t)renderer->width,
        .h = (uint16_t)renderer->height,
    };
  } else {
    *rect = (m8c_cp0_rect){
        .x = (uint16_t)renderer->dirty_x0,
        .y = (uint16_t)renderer->dirty_y0,
        .w = (uint16_t)(renderer->dirty_x1 - renderer->dirty_x0 + 1),
        .h = (uint16_t)(renderer->dirty_y1 - renderer->dirty_y0 + 1),
    };
  }
  clear_dirty(renderer);
  return true;
}
