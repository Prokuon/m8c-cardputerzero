#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "m8c_cp0/hud.h"
#include "m8c_cp0/keymap.h"

static void rgb565_to_rgb(uint16_t color, uint8_t rgb[3]) {
  rgb[0] = (uint8_t)((color >> 11) & 0x1Fu);
  rgb[1] = (uint8_t)((color >> 5) & 0x3Fu);
  rgb[2] = (uint8_t)(color & 0x1Fu);
  rgb[0] = (uint8_t)((rgb[0] << 3) | (rgb[0] >> 2));
  rgb[1] = (uint8_t)((rgb[1] << 2) | (rgb[1] >> 4));
  rgb[2] = (uint8_t)((rgb[2] << 3) | (rgb[2] >> 2));
}

static bool write_ppm(
    const char *path,
    const uint16_t *pixels,
    unsigned width,
    unsigned height) {
  FILE *file = fopen(path, "wb");
  if (file == NULL) {
    return false;
  }
  if (fprintf(file, "P6\n%u %u\n255\n", width, height) < 0) {
    fclose(file);
    return false;
  }
  for (size_t i = 0; i < (size_t)width * height; ++i) {
    uint8_t rgb[3];
    rgb565_to_rgb(pixels[i], rgb);
    if (fwrite(rgb, 1, sizeof(rgb), file) != sizeof(rgb)) {
      fclose(file);
      return false;
    }
  }
  return fclose(file) == 0;
}

int main(int argc, char **argv) {
  int settings_page = -1;
  int output_index = 1;
  if (argc >= 2 && strcmp(argv[1], "--settings") == 0) {
    if (argc < 3 || argc > 4) {
      fprintf(stderr, "usage: %s --settings PAGE [output.ppm]\n", argv[0]);
      return 2;
    }
    char *end = NULL;
    const long page = strtol(argv[2], &end, 10);
    if (end == argv[2] || *end != '\0' ||
        page < 0 || page >= M8C_CP0_SETTINGS_PAGE_COUNT) {
      fprintf(stderr, "%s: invalid settings page: %s\n", argv[0], argv[2]);
      return 2;
    }
    settings_page = (int)page;
    output_index = 3;
  } else if (argc > 2) {
    fprintf(stderr, "usage: %s [output.ppm]\n"
                    "       %s --settings PAGE [output.ppm]\n",
            argv[0], argv[0]);
    return 2;
  }
  const unsigned width = 320;
  const unsigned height = 170;
  const size_t count = (size_t)width * height;
  uint16_t *pixels = calloc(count, sizeof(uint16_t));
  if (pixels == NULL) {
    return 1;
  }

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
      .serial_path = "/dev/ttyACM0",
  };
  m8c_cp0_keymap keymap;
  m8c_cp0_keymap_init(&keymap);
  const bool rendered =
      settings_page < 0
          ? m8c_cp0_hud_render(pixels, width, height, &status)
          : m8c_cp0_hud_render_settings(
                pixels,
                width,
                height,
                (enum m8c_cp0_settings_page)settings_page,
                &keymap,
                0,
                false,
                &status);
  if (!rendered) {
    free(pixels);
    return 1;
  }

  if (output_index < argc &&
      !write_ppm(argv[output_index], pixels, width, height)) {
    fprintf(stderr, "failed to write %s\n", argv[output_index]);
    free(pixels);
    return 1;
  }
  printf("hud: %ux%u rgb565=%zu bytes\n",
         width, height, count * sizeof(uint16_t));
  free(pixels);
  return 0;
}
