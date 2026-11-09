#include "m8c_cp0/stream_shadow.h"

static uint16_t decode_u16(const uint8_t *data) {
  return (uint16_t)(data[0] | ((uint16_t)data[1] << 8u));
}

static void update_bounds(
    m8c_cp0_stream_shadow *shadow,
    m8c_cp0_rect rect) {
  if (!m8c_cp0_rect_valid(rect)) {
    return;
  }
  if (!shadow->draw_bounds_valid) {
    shadow->draw_bounds = rect;
    shadow->draw_bounds_valid = true;
  } else {
    shadow->draw_bounds = m8c_cp0_rect_union(shadow->draw_bounds, rect);
  }
}

void m8c_cp0_stream_shadow_init(m8c_cp0_stream_shadow *shadow) {
  if (shadow != NULL) {
    *shadow = (m8c_cp0_stream_shadow){0};
  }
}

bool m8c_cp0_stream_shadow_process(
    m8c_cp0_stream_shadow *shadow,
    const uint8_t *packet,
    size_t size) {
  if (shadow == NULL || packet == NULL || size == 0) {
    return false;
  }
  shadow->packets++;

  switch (packet[0]) {
    case 0xFE: {
      if (size != 5 && size != 8 && size != 9 && size != 12) {
        shadow->invalid_packets++;
        return false;
      }
      shadow->rectangles++;
      m8c_cp0_rect rect = {
          .x = decode_u16(packet + 1),
          .y = decode_u16(packet + 3),
          .w = 1,
          .h = 1,
      };
      if (size == 9 || size == 12) {
        rect.w = decode_u16(packet + 5);
        rect.h = decode_u16(packet + 7);
      }
      update_bounds(shadow, rect);
      return true;
    }
    case 0xFD:
      if (size != 12) {
        shadow->invalid_packets++;
        return false;
      }
      shadow->characters++;
      update_bounds(
          shadow,
          (m8c_cp0_rect){
              .x = decode_u16(packet + 2),
              .y = decode_u16(packet + 4),
              .w = 1,
              .h = 1,
          });
      return true;
    case 0xFC:
      if (size < 4 || size > 484) {
        shadow->invalid_packets++;
        return false;
      }
      shadow->waveforms++;
      shadow->last_waveform_points = (uint16_t)(size - 4);
      return true;
    case 0xFB:
      if (size != 3) {
        shadow->invalid_packets++;
        return false;
      }
      shadow->joypad_reports++;
      return true;
    case 0xFF:
      if (size != 6) {
        shadow->invalid_packets++;
        return false;
      }
      shadow->system_info_reports++;
      shadow->system_info_valid = true;
      shadow->hardware_type = packet[1];
      shadow->firmware_major = packet[2];
      shadow->firmware_minor = packet[3];
      shadow->firmware_build = packet[4];
      shadow->font_mode = packet[5];
      return true;
    default:
      shadow->invalid_packets++;
      return false;
  }
}

