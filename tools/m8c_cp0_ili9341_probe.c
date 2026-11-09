#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "m8c_cp0/frame.h"
#include "m8c_cp0/linux_ili9341.h"

static void usage(const char *program) {
  fprintf(
      stderr,
      "usage: %s [options]\n"
      "  --spidev PATH       default /dev/spidev0.1\n"
      "  --speed HZ          default 20000000\n"
      "  --gpio-root PATH    default /dev/gpiochip0\n"
      "  --dc GPIO           default 22\n"
      "  --rst GPIO          default 14\n"
      "  --backlight GPIO    default 15\n"
      "  --enable-hat-power  write 1 to ext_5v_out brightness\n"
      "  --hat-power PATH    default /sys/class/leds/ext_5v_out/brightness\n",
      program);
}

static bool parse_unsigned(const char *text, unsigned *value) {
  char *end = NULL;
  errno = 0;
  const unsigned long parsed = strtoul(text, &end, 0);
  if (errno != 0 || end == text || *end != '\0' || parsed > 0xFFFFFFFFul) {
    return false;
  }
  *value = (unsigned)parsed;
  return true;
}

static bool run_test_pattern(m8c_cp0_linux_ili9341 *display) {
  const size_t count = M8C_CP0_DISPLAY_WIDTH * M8C_CP0_DISPLAY_HEIGHT;
  uint16_t *pixels = calloc(count, sizeof(uint16_t));
  if (pixels == NULL) {
    return false;
  }
  m8c_cp0_frame frame;
  if (!m8c_cp0_frame_init(
          &frame, pixels, count, M8C_CP0_DISPLAY_WIDTH)) {
    free(pixels);
    return false;
  }
  m8c_cp0_display_sink sink;
  m8c_cp0_linux_ili9341_sink(display, &sink);

  const uint16_t colors[] = {
      m8c_cp0_rgb565(255, 0, 0),
      m8c_cp0_rgb565(0, 255, 0),
      m8c_cp0_rgb565(0, 0, 255),
      m8c_cp0_rgb565(255, 255, 255),
      m8c_cp0_rgb565(0, 0, 0),
  };
  bool ok = true;
  for (size_t i = 0; i < sizeof(colors) / sizeof(colors[0]); ++i) {
    if (!m8c_cp0_frame_fill(&frame, colors[i]) ||
        !m8c_cp0_frame_present(&frame, &sink)) {
      ok = false;
      break;
    }
    usleep(500 * 1000);
  }
  if (ok) {
    m8c_cp0_frame_fill(&frame, m8c_cp0_rgb565(9, 12, 20));
    for (unsigned y = 0; y < M8C_CP0_DISPLAY_HEIGHT; y += 24) {
      for (unsigned x = 0; x < M8C_CP0_DISPLAY_WIDTH; x += 24) {
        const bool dark = ((x / 24) + (y / 24)) % 2 == 0;
        m8c_cp0_frame_fill_rect(
            &frame,
            (m8c_cp0_rect){.x = (uint16_t)x, .y = (uint16_t)y,
                           .w = 24, .h = 24},
            dark ? m8c_cp0_rgb565(39, 218, 161)
                 : m8c_cp0_rgb565(22, 27, 38));
      }
    }
    ok = m8c_cp0_frame_present(&frame, &sink);
  }
  free(pixels);
  return ok;
}

int main(int argc, char **argv) {
  m8c_cp0_linux_ili9341_config config;
  m8c_cp0_linux_ili9341_config_default(&config);
  bool enable_hat_power = false;
  char hat_power_path[160] = "/sys/class/leds/ext_5v_out/brightness";

  for (int index = 1; index < argc; ++index) {
    if (strcmp(argv[index], "--spidev") == 0 && index + 1 < argc) {
      snprintf(config.spidev_path, sizeof(config.spidev_path), "%s",
               argv[++index]);
    } else if (strcmp(argv[index], "--speed") == 0 && index + 1 < argc) {
      if (!parse_unsigned(argv[++index], &config.spi_speed_hz)) {
        usage(argv[0]);
        return 2;
      }
    } else if (strcmp(argv[index], "--gpio-root") == 0 &&
               index + 1 < argc) {
      snprintf(config.gpio_root, sizeof(config.gpio_root), "%s",
               argv[++index]);
    } else if (strcmp(argv[index], "--dc") == 0 && index + 1 < argc) {
      if (!parse_unsigned(argv[++index], &config.dc_gpio)) {
        usage(argv[0]);
        return 2;
      }
    } else if (strcmp(argv[index], "--rst") == 0 && index + 1 < argc) {
      if (!parse_unsigned(argv[++index], &config.rst_gpio)) {
        usage(argv[0]);
        return 2;
      }
    } else if (strcmp(argv[index], "--backlight") == 0 &&
               index + 1 < argc) {
      unsigned value = 0;
      if (!parse_unsigned(argv[++index], &value) || value > INT32_MAX) {
        usage(argv[0]);
        return 2;
      }
      config.backlight_gpio = (int)value;
    } else if (strcmp(argv[index], "--hat-power") == 0 &&
               index + 1 < argc) {
      snprintf(hat_power_path, sizeof(hat_power_path), "%s",
               argv[++index]);
    } else if (strcmp(argv[index], "--enable-hat-power") == 0) {
      enable_hat_power = true;
    } else {
      usage(argv[0]);
      return 2;
    }
  }

  if (enable_hat_power) {
    printf("enabling HAT power through %s\n", hat_power_path);
    if (!m8c_cp0_hat_power_set(hat_power_path, true)) {
      fprintf(stderr, "warning: could not enable HAT power\n");
    }
    usleep(100 * 1000);
  } else {
    printf("HAT power is not changed; enable ExtPort 5V if the panel is dark\n");
  }

  m8c_cp0_linux_ili9341 display;
  if (!m8c_cp0_linux_ili9341_start(&display, &config)) {
    fprintf(
        stderr,
        "failed to start ILI9341 on %s with DC=%u RST=%u\n",
        config.spidev_path,
        config.dc_gpio,
        config.rst_gpio);
    return 1;
  }
  printf(
      "ILI9341 started: %s, %u Hz, DC G%u, RST G%u\n",
      config.spidev_path,
      config.spi_speed_hz,
      config.dc_gpio,
      config.rst_gpio);
  const bool ok = run_test_pattern(&display);
  if (ok) {
    usleep(2 * 1000 * 1000);
  }
  m8c_cp0_linux_ili9341_stop(&display);
  return ok ? 0 : 1;
}
