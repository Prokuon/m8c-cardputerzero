#include "m8c_cp0/hud.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "m8c_cp0/frame.h"
#include "m8c_cp0/keymap.h"

#ifndef M8C_CP0_APP_VERSION
#define M8C_CP0_APP_VERSION "dev"
#endif

typedef struct glyph {
  char character;
  uint8_t rows[7];
} glyph;

static const glyph kGlyphs[] = {
    {' ', {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
    {'A', {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'B', {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E}},
    {'C', {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}},
    {'D', {0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E}},
    {'E', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}},
    {'F', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10}},
    {'G', {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F}},
    {'H', {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'I', {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'J', {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C}},
    {'K', {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}},
    {'L', {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F}},
    {'M', {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}},
    {'N', {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11}},
    {'O', {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'P', {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}},
    {'Q', {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D}},
    {'R', {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}},
    {'S', {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}},
    {'T', {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}},
    {'U', {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'V', {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04}},
    {'W', {0x11, 0x11, 0x11, 0x15, 0x15, 0x15, 0x0A}},
    {'X', {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}},
    {'Y', {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04}},
    {'Z', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F}},
    {'0', {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}},
    {'1', {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'2', {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}},
    {'3', {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E}},
    {'4', {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}},
    {'5', {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}},
    {'6', {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}},
    {'7', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}},
    {'8', {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}},
    {'9', {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}},
    {':', {0x00, 0x04, 0x00, 0x00, 0x04, 0x00, 0x00}},
    {'.', {0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x04}},
    {'-', {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}},
    {'/', {0x01, 0x02, 0x02, 0x04, 0x08, 0x08, 0x10}},
    {'%', {0x19, 0x1A, 0x02, 0x04, 0x08, 0x0B, 0x13}},
};

static uint16_t glyph_rows(char character) {
  if (character >= 'a' && character <= 'z') {
    character = (char)(character - 'a' + 'A');
  }
  for (size_t i = 0; i < sizeof(kGlyphs) / sizeof(kGlyphs[0]); ++i) {
    if (kGlyphs[i].character == character) {
      return (uint16_t)i;
    }
  }
  return 0;
}

static void fill_rect(
    uint16_t *pixels,
    unsigned width,
    unsigned height,
    int x,
    int y,
    int w,
    int h,
    uint16_t color) {
  for (int yy = y; yy < y + h; ++yy) {
    if (yy < 0 || (unsigned)yy >= height) {
      continue;
    }
    for (int xx = x; xx < x + w; ++xx) {
      if (xx < 0 || (unsigned)xx >= width) {
        continue;
      }
      pixels[(size_t)yy * width + (unsigned)xx] = color;
    }
  }
}

static void draw_text(
    uint16_t *pixels,
    unsigned width,
    unsigned height,
    int x,
    int y,
    int scale,
    const char *text,
    uint16_t color) {
  int cursor = x;
  while (*text != '\0') {
    const glyph *glyph_data = &kGlyphs[glyph_rows(*text++)];
    for (int row = 0; row < 7; ++row) {
      for (int column = 0; column < 5; ++column) {
        if ((glyph_data->rows[row] & (1u << (4 - column))) == 0) {
          continue;
        }
        fill_rect(
            pixels,
            width,
            height,
            cursor + column * scale,
            y + row * scale,
            scale,
            scale,
            color);
      }
    }
    cursor += 6 * scale;
  }
}

static const char *hardware_name(uint8_t hardware_type) {
  switch (hardware_type) {
    case 0:
      return "HEADLESS";
    case 1:
      return "M8 BETA";
    case 2:
      return "M8";
    case 3:
      return "M8 MODEL02";
    default:
      return "M8 UNKNOWN";
  }
}

static void draw_settings_status_header(
    uint16_t *pixels,
    unsigned width,
    unsigned height,
    const m8c_cp0_hud_status *status) {
  const uint16_t panel = m8c_cp0_rgb565(22, 27, 38);
  const uint16_t text = m8c_cp0_rgb565(221, 226, 235);
  const uint16_t green = m8c_cp0_rgb565(39, 218, 161);
  const uint16_t orange = m8c_cp0_rgb565(245, 151, 45);

  fill_rect(pixels, width, height, 6, 4, 308, 22, panel);
  fill_rect(
      pixels, width, height, 14, 11, 7, 7,
      status->connected ? green : orange);
  char line[64];
  snprintf(
      line,
      sizeof(line),
      "M8 %s  AUDIO %s",
      status->connected ? "CONNECTED" : "WAITING",
      status->audio_ok ? "OK" : "OFF");
  draw_text(pixels, width, height, 28, 11, 1, line, text);
}

static void draw_key(
    uint16_t *pixels,
    unsigned width,
    unsigned height,
    int x,
    int y,
    const char *label,
    bool active) {
  const int box_width = 90;
  const int box_height = 22;
  const int scale = 2;
  const uint16_t border = m8c_cp0_rgb565(78, 84, 104);
  const uint16_t on = m8c_cp0_rgb565(39, 218, 161);
  const uint16_t off = m8c_cp0_rgb565(34, 38, 48);
  fill_rect(
      pixels, width, height, x, y, box_width, box_height, active ? on : off);
  const int text_width = (int)strlen(label) * 6 * scale;
  draw_text(
      pixels,
      width,
      height,
      x + (box_width - text_width) / 2,
      y + (box_height - 7 * scale) / 2,
      scale,
      label,
      active ? m8c_cp0_rgb565(8, 20, 18) : border);
}

bool m8c_cp0_hud_render_key_states(
    uint16_t *pixels,
    unsigned width,
    unsigned height,
    uint8_t controller_bits) {
  if (pixels == NULL || width != 320 || height != 170) {
    return false;
  }
  draw_key(
      pixels, width, height, 10, 70, "SHIFT",
      (controller_bits & M8C_CP0_KEY_SELECT) != 0);
  draw_key(
      pixels, width, height, 115, 70, "OPT",
      (controller_bits & M8C_CP0_KEY_OPT) != 0);
  draw_key(
      pixels, width, height, 220, 70, "EDIT",
      (controller_bits & M8C_CP0_KEY_EDIT) != 0);
  return true;
}

bool m8c_cp0_hud_key_update_rect(m8c_cp0_rect *rect) {
  if (rect == NULL) {
    return false;
  }
  *rect = (m8c_cp0_rect){.x = 10, .y = 70, .w = 300, .h = 22};
  return true;
}

static void draw_settings_nav(
    uint16_t *pixels,
    unsigned width,
    unsigned height,
    int page) {
  static const char *const labels[] = {
      "KEY", "DISP", "AUD", "M8", "SYS",
  };
  static const int centers[] = {49, 105, 161, 217, 273};
  const uint16_t panel = m8c_cp0_rgb565(22, 27, 38);
  const uint16_t selected = m8c_cp0_rgb565(32, 58, 55);
  const uint16_t muted = m8c_cp0_rgb565(135, 146, 168);
  const uint16_t green = m8c_cp0_rgb565(39, 218, 161);
  const int nav_top = 154;
  const int nav_height = 16;
  const int text_y = 159;
  fill_rect(pixels, width, height, 0, nav_top, 320, nav_height, panel);
  for (int index = 0; index < 5; ++index) {
    const int text_width = (int)strlen(labels[index]) * 6;
    const int selection_width = text_width + 4;
    if (page == index) {
      fill_rect(
          pixels, width, height,
          centers[index] - selection_width / 2,
          nav_top,
          selection_width,
          nav_height,
          selected);
    }
    draw_text(
        pixels,
        width,
        height,
        centers[index] - text_width / 2,
        text_y,
        1,
        labels[index],
        page == index ? green : muted);
  }
}

bool m8c_cp0_hud_render(
    uint16_t *pixels,
    unsigned width,
    unsigned height,
    const m8c_cp0_hud_status *status) {
  if (pixels == NULL || status == NULL || width != 320 || height != 170) {
    return false;
  }
  const uint16_t background = m8c_cp0_rgb565(9, 12, 20);
  const uint16_t panel = m8c_cp0_rgb565(22, 27, 38);
  const uint16_t text = m8c_cp0_rgb565(221, 226, 235);
  const uint16_t muted = m8c_cp0_rgb565(135, 146, 168);
  const uint16_t green = m8c_cp0_rgb565(39, 218, 161);
  const uint16_t orange = m8c_cp0_rgb565(245, 151, 45);

  fill_rect(pixels, width, height, 0, 0, 320, 170, background);
  fill_rect(pixels, width, height, 6, 6, 308, 26, panel);
  fill_rect(
      pixels, width, height, 14, 16, 7, 7,
      status->connected ? green : orange);

  char line[64];
  snprintf(
      line,
      sizeof(line),
      "M8 %s  AUDIO %s",
      status->connected ? "CONNECTED" : "WAITING",
      status->audio_ok ? "OK" : "OFF");
  draw_text(pixels, width, height, 28, 16, 1, line, text);

  if (status->connected) {
    snprintf(
        line,
        sizeof(line),
        "%s  FW %u.%u.%u",
        hardware_name(status->hardware_type),
        status->firmware_major,
        status->firmware_minor,
        status->firmware_build);
  } else {
    snprintf(line, sizeof(line), "WAITING FOR M8 HEADLESS");
  }
  draw_text(pixels, width, height, 14, 40, 1, line, muted);

  draw_text(pixels, width, height, 14, 60, 1, "SELECT", muted);
  (void)m8c_cp0_hud_render_key_states(
      pixels, width, height, status->controller_bits);

  snprintf(
      line,
      sizeof(line),
      "KEYJAZZ %s  OCT %u  VEL %u",
      status->keyjazz_enabled ? "ON" : "OFF",
      status->keyjazz_octave,
      status->keyjazz_velocity);
  draw_text(
      pixels,
      width,
      height,
      14,
      104,
      1,
      line,
      status->keyjazz_enabled ? green : text);

  if (status->battery_percent >= 0) {
    snprintf(
        line,
        sizeof(line),
        "BAT %d%%  CPU %dC  LCD %u FPS  RECONNECT %u",
        status->battery_percent,
        status->cpu_temperature_c,
        status->display_fps,
        status->serial_reconnects);
  } else {
    snprintf(
        line,
        sizeof(line),
        "BAT N/A  CPU %dC  LCD %u FPS  RECONNECT %u",
        status->cpu_temperature_c,
        status->display_fps,
        status->serial_reconnects);
  }
  draw_text(pixels, width, height, 14, 123, 1, line, muted);
  draw_text(
      pixels, width, height, 14, 139, 1,
      "F/X/Z/C MOVE SPACE PLAY HOLD ESC EXIT", text);
  draw_settings_nav(
      pixels, width, height, M8C_CP0_SETTINGS_PAGE_COUNT);
  return true;
}

bool m8c_cp0_hud_render_keymap_settings(
    uint16_t *pixels,
    unsigned width,
    unsigned height,
    const m8c_cp0_keymap *keymap,
    unsigned selected,
    bool capturing) {
  if (pixels == NULL || keymap == NULL ||
      width != 320 || height != 170) {
    return false;
  }
  static const uint8_t actions[] = {
      M8C_CP0_KEY_UP,
      M8C_CP0_KEY_DOWN,
      M8C_CP0_KEY_LEFT,
      M8C_CP0_KEY_RIGHT,
      M8C_CP0_KEY_SELECT,
      M8C_CP0_KEY_START,
      M8C_CP0_KEY_OPT,
      M8C_CP0_KEY_EDIT,
  };
  const uint16_t background = m8c_cp0_rgb565(9, 12, 20);
  const uint16_t panel = m8c_cp0_rgb565(22, 27, 38);
  const uint16_t text = m8c_cp0_rgb565(221, 226, 235);
  const uint16_t muted = m8c_cp0_rgb565(135, 146, 168);
  const uint16_t green = m8c_cp0_rgb565(39, 218, 161);

  fill_rect(pixels, width, height, 0, 0, 320, 170, background);
  fill_rect(pixels, width, height, 6, 6, 308, 24, panel);
  draw_text(
      pixels, width, height, 14, 13, 1,
      capturing ? "KEYMAP SETTINGS - PRESS NEW KEY" : "KEYMAP SETTINGS",
      capturing ? green : text);

  if (selected >= sizeof(actions) / sizeof(actions[0])) {
    selected = 0;
  }
  for (unsigned index = 0;
       index < sizeof(actions) / sizeof(actions[0]);
       ++index) {
    const int y = 36 + (int)index * 13;
    if (index == selected) {
      fill_rect(pixels, width, height, 8, y - 2, 304, 12, panel);
    }
    char line[48];
    const uint16_t code =
        m8c_cp0_keymap_code_for_bit(keymap, actions[index]);
    const char *name = m8c_cp0_keymap_code_name(code);
    char numeric[16];
    if (name == NULL) {
      snprintf(numeric, sizeof(numeric), "K%u", code);
      name = numeric;
    }
    snprintf(
        line, sizeof(line), "%c %-7s %s",
        index == selected ? '>' : ' ',
        m8c_cp0_keymap_action_name(actions[index]),
        name);
    draw_text(
        pixels, width, height, 14, y, 1, line,
        index == selected ? text : muted);
  }
  fill_rect(pixels, width, height, 6, 154, 308, 16, panel);
  draw_text(
      pixels, width, height, 14, 159, 1,
      capturing ? "PRESS TARGET KEY  ESC CANCEL"
                : "F/X SELECT  SPACE CHANGE  ESC BACK",
      text);
  return true;
}

bool m8c_cp0_hud_render_settings(
    uint16_t *pixels,
    unsigned width,
    unsigned height,
    enum m8c_cp0_settings_page page,
    const m8c_cp0_keymap *keymap,
    unsigned selected,
    bool capturing,
    const m8c_cp0_hud_status *status) {
  if (pixels == NULL || keymap == NULL || status == NULL ||
      width != 320 || height != 170 ||
      page < 0 || page >= M8C_CP0_SETTINGS_PAGE_COUNT) {
    return false;
  }

  const uint16_t background = m8c_cp0_rgb565(9, 12, 20);
  const uint16_t panel = m8c_cp0_rgb565(22, 27, 38);
  const uint16_t text = m8c_cp0_rgb565(221, 226, 235);
  const uint16_t muted = m8c_cp0_rgb565(135, 146, 168);
  fill_rect(pixels, width, height, 0, 0, 320, 170, background);
  draw_settings_status_header(pixels, width, height, status);

  char line[64];
  const char *footer = "SWITCH PAGES  ESC BACK";
  if (page == M8C_CP0_SETTINGS_KEYMAP) {
    static const uint8_t actions[] = {
        M8C_CP0_KEY_UP,
        M8C_CP0_KEY_DOWN,
        M8C_CP0_KEY_LEFT,
        M8C_CP0_KEY_RIGHT,
        M8C_CP0_KEY_SELECT,
        M8C_CP0_KEY_START,
        M8C_CP0_KEY_OPT,
        M8C_CP0_KEY_EDIT,
    };
    if (selected >= sizeof(actions) / sizeof(actions[0])) {
      selected = 0;
    }
    for (unsigned index = 0;
         index < sizeof(actions) / sizeof(actions[0]); ++index) {
      const int y = 32 + (int)index * 11;
      if (index == selected) {
        fill_rect(pixels, width, height, 8, y - 1, 304, 10, panel);
      }
      const uint16_t code =
          m8c_cp0_keymap_code_for_bit(keymap, actions[index]);
      const char *name = m8c_cp0_keymap_code_name(code);
      char numeric[16];
      if (name == NULL) {
        snprintf(numeric, sizeof(numeric), "K%u", code);
        name = numeric;
      }
      snprintf(
          line, sizeof(line), "%c %-7s %s",
          index == selected ? '>' : ' ',
          m8c_cp0_keymap_action_name(actions[index]),
          name);
      draw_text(
          pixels, width, height, 14, y, 1, line,
          index == selected ? text : muted);
    }
    draw_text(
        pixels, width, height, 14, 130, 1,
        capturing ? "PRESS TARGET KEY" : "SPACE: CAPTURE NEW KEY",
        capturing ? m8c_cp0_rgb565(39, 218, 161) : muted);
    draw_text(
        pixels, width, height, 14, 139, 1,
        capturing ? "ESC CANCEL" : "F/X MOVE  ESC BACK", text);
    draw_settings_nav(pixels, width, height, page);
    return true;
  }

  switch (page) {
    case M8C_CP0_SETTINGS_DISPLAY:
      snprintf(
          line, sizeof(line), "MADCTL 0xA8  SPI %u MHz",
          status->spi_speed_mhz);
      draw_text(pixels, width, height, 14, 34, 1, line, text);
      snprintf(
          line, sizeof(line), "EXT 5V %s  FPS %u",
          status->ext_power ? "ON" : "OFF",
          status->display_fps);
      draw_text(pixels, width, height, 14, 50, 1, line, muted);
      draw_text(
          pixels, width, height, 14, 72, 1,
          "SPACE = FORCE FULL REFRESH", text);
      footer = "SPACE FULL REFRESH  ESC BACK";
      break;
    case M8C_CP0_SETTINGS_AUDIO:
      snprintf(
          line, sizeof(line), "M8 USB AUDIO  %s",
          status->audio_ok ? "ROUTING" : "STOPPED");
      draw_text(pixels, width, height, 14, 34, 1, line, text);
      draw_text(
          pixels, width, height, 14, 50, 1,
          "OUTPUT: ES8389", muted);
      draw_text(
          pixels, width, height, 14, 72, 1,
          "SPACE = TOGGLE AUDIO", text);
      footer = "SPACE TOGGLE AUDIO  ESC BACK";
      break;
    case M8C_CP0_SETTINGS_LINK:
      snprintf(
          line, sizeof(line), "%s",
          status->serial_path != NULL ? status->serial_path : "NOT FOUND");
      draw_text(pixels, width, height, 14, 34, 1, line, text);
      snprintf(
          line, sizeof(line), "PKT %u  INVALID %u  SLIP %u",
          status->packet_count,
          status->invalid_packets,
          status->slip_errors);
      draw_text(pixels, width, height, 14, 50, 1, line, muted);
      snprintf(
          line, sizeof(line), "FW %u.%u.%u  RECONNECT %u",
          status->firmware_major,
          status->firmware_minor,
          status->firmware_build,
          status->serial_reconnects);
      draw_text(pixels, width, height, 14, 66, 1, line, muted);
      draw_text(
          pixels, width, height, 14, 86, 1,
          "SPACE = RESET M8 DISPLAY", text);
      footer = "SPACE RESET DISPLAY  ESC BACK";
      break;
    case M8C_CP0_SETTINGS_SYSTEM:
      snprintf(
          line, sizeof(line), "BATTERY %d%%  CPU %dC",
          status->battery_percent,
          status->cpu_temperature_c);
      draw_text(pixels, width, height, 14, 34, 1, line, text);
      snprintf(
          line, sizeof(line), "M8CZ %s  HUD 320x170",
          M8C_CP0_APP_VERSION);
      draw_text(
          pixels, width, height, 14, 50, 1, line, muted);
      draw_text(
          pixels, width, height, 14, 66, 1,
          "CONFIG: ~/.config/m8c-cardputerzero", muted);
      draw_text(
          pixels, width, height, 14, 88, 1,
          "LONG ESC = EXIT APP", text);
      footer = "SWITCH PAGES  ESC BACK  HOLD ESC EXIT";
      break;
    default:
      return false;
  }

  draw_text(pixels, width, height, 14, 142, 1, footer, muted);
  draw_settings_nav(pixels, width, height, page);
  return true;
}
