#ifndef M8C_CP0_HUD_H
#define M8C_CP0_HUD_H

#include <stdbool.h>
#include <stdint.h>

#include "m8c_cp0/keymap.h"
#include "m8c_cp0/rect.h"

typedef struct m8c_cp0_hud_status {
  bool connected;
  bool audio_ok;
  bool ext_power;
  uint8_t hardware_type;
  uint8_t firmware_major;
  uint8_t firmware_minor;
  uint8_t firmware_build;
  uint8_t controller_bits;
  bool keyjazz_enabled;
  uint8_t keyjazz_octave;
  uint8_t keyjazz_velocity;
  int battery_percent;
  int cpu_temperature_c;
  unsigned display_fps;
  unsigned serial_reconnects;
  unsigned spi_speed_mhz;
  uint32_t packet_count;
  uint32_t invalid_packets;
  uint32_t slip_errors;
  const char *serial_path;
} m8c_cp0_hud_status;

enum m8c_cp0_settings_page {
  M8C_CP0_SETTINGS_KEYMAP = 0,
  M8C_CP0_SETTINGS_DISPLAY = 1,
  M8C_CP0_SETTINGS_AUDIO = 2,
  M8C_CP0_SETTINGS_LINK = 3,
  M8C_CP0_SETTINGS_SYSTEM = 4,
  M8C_CP0_SETTINGS_PAGE_COUNT = 5,
};

bool m8c_cp0_hud_render(
    uint16_t *pixels,
    unsigned width,
    unsigned height,
    const m8c_cp0_hud_status *status);
bool m8c_cp0_hud_render_key_states(
    uint16_t *pixels,
    unsigned width,
    unsigned height,
    uint8_t controller_bits);
bool m8c_cp0_hud_key_update_rect(m8c_cp0_rect *rect);
bool m8c_cp0_hud_render_keymap_settings(
    uint16_t *pixels,
    unsigned width,
    unsigned height,
    const m8c_cp0_keymap *keymap,
    unsigned selected,
    bool capturing);
bool m8c_cp0_hud_render_settings(
    uint16_t *pixels,
    unsigned width,
    unsigned height,
    enum m8c_cp0_settings_page page,
    const m8c_cp0_keymap *keymap,
    unsigned selected,
    bool capturing,
    const m8c_cp0_hud_status *status);

#endif
