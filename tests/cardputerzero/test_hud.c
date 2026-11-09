#include <stdlib.h>

#include "m8c_cp0/hud.h"
#include "m8c_cp0/keymap.h"
#include "test_assert.h"

int main(void) {
  const size_t count = 320u * 170u;
  uint16_t *pixels = calloc(count, sizeof(uint16_t));
  CHECK_TRUE(pixels != NULL);

  const m8c_cp0_hud_status status = {
      .connected = true,
      .audio_ok = true,
      .ext_power = true,
      .hardware_type = 0,
      .firmware_major = 6,
      .firmware_minor = 2,
      .firmware_build = 1,
      .controller_bits =
          M8C_CP0_KEY_SELECT | M8C_CP0_KEY_START | M8C_CP0_KEY_EDIT,
      .keyjazz_enabled = true,
      .keyjazz_octave = 3,
      .keyjazz_velocity = 127,
      .battery_percent = 78,
      .cpu_temperature_c = 42,
      .display_fps = 28,
      .serial_reconnects = 2,
      .spi_speed_mhz = 20,
      .packet_count = 930,
      .invalid_packets = 0,
      .slip_errors = 0,
      .serial_path = "/dev/ttyACM0",
  };
  CHECK_TRUE(m8c_cp0_hud_render(pixels, 320, 170, &status));
  m8c_cp0_rect key_rect;
  CHECK_TRUE(m8c_cp0_hud_key_update_rect(&key_rect));
  CHECK_EQ_U32(10, key_rect.x);
  CHECK_EQ_U32(70, key_rect.y);
  CHECK_EQ_U32(300, key_rect.w);
  CHECK_EQ_U32(22, key_rect.h);
  CHECK_TRUE(m8c_cp0_hud_render_key_states(
      pixels, 320, 170, M8C_CP0_KEY_SELECT));
  CHECK_FALSE(m8c_cp0_hud_render_key_states(
      pixels, 319, 170, M8C_CP0_KEY_SELECT));

  uint32_t checksum = 0;
  unsigned non_background = 0;
  for (size_t i = 0; i < count; ++i) {
    checksum = checksum * 33u + pixels[i];
    if (pixels[i] != 0) {
      non_background++;
    }
  }
  CHECK_TRUE(checksum != 0);
  CHECK_TRUE(non_background > 1000);

  const m8c_cp0_hud_status disconnected = {
      .battery_percent = 85,
      .cpu_temperature_c = 52,
  };
  CHECK_TRUE(m8c_cp0_hud_render(pixels, 320, 170, &disconnected));

  m8c_cp0_keymap keymap;
  m8c_cp0_keymap_init(&keymap);
  CHECK_TRUE(m8c_cp0_hud_render_keymap_settings(
      pixels, 320, 170, &keymap, 0, false));
  CHECK_TRUE(m8c_cp0_hud_render_keymap_settings(
      pixels, 320, 170, &keymap, 7, true));
  for (unsigned page = 0; page < M8C_CP0_SETTINGS_PAGE_COUNT; ++page) {
    CHECK_TRUE(m8c_cp0_hud_render_settings(
        pixels,
        320,
        170,
        (enum m8c_cp0_settings_page)page,
        &keymap,
        0,
        false,
        &status));
    CHECK_TRUE(pixels[11u * 320u + 14u] ==
               ((39u >> 3u) << 11 | (218u >> 2u) << 5 | (161u >> 3u)));
    static const unsigned label_widths[] = {18, 24, 18, 12, 18};
    const unsigned selection_width = label_widths[page] + 4;
    CHECK_TRUE(
        pixels[154u * 320u + (49u + 56u * page - selection_width / 2u)] ==
               ((32u >> 3u) << 11 | (58u >> 2u) << 5 | (55u >> 3u)));
  }
  CHECK_FALSE(m8c_cp0_hud_render_keymap_settings(
      pixels, 319, 170, &keymap, 0, false));
  CHECK_FALSE(m8c_cp0_hud_render(pixels, 319, 170, &status));
  free(pixels);
  return 0;
}
