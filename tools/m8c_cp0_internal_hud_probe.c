#include <stdio.h>
#include <stdlib.h>

#include "m8c_cp0/hud.h"
#include "m8c_cp0/keymap.h"
#include "m8c_cp0/linux_serial.h"
#include "m8c_cp0/linux_fbdev.h"
#include "m8c_cp0/system_telemetry.h"

int main(int argc, char **argv) {
  const char *path = argc > 1 ? argv[1] : "/dev/fb0";
  if (argc > 2) {
    fprintf(stderr, "usage: %s [/dev/fbX]\n", argv[0]);
    return 2;
  }

  m8c_cp0_linux_fbdev framebuffer;
  m8c_cp0_linux_fbdev_init(&framebuffer);
  if (!m8c_cp0_linux_fbdev_start(&framebuffer, path)) {
    fprintf(stderr, "failed to open framebuffer %s\n", path);
    return 1;
  }
  if (!m8c_cp0_linux_fbdev_require_size(&framebuffer, 320, 170)) {
    fprintf(
        stderr,
        "%s is %ux%u, expected 320x170\n",
        path,
        framebuffer.variable.xres,
        framebuffer.variable.yres);
    m8c_cp0_linux_fbdev_stop(&framebuffer);
    return 1;
  }

  const size_t count = 320u * 170u;
  uint16_t *pixels = calloc(count, sizeof(uint16_t));
  if (pixels == NULL) {
    m8c_cp0_linux_fbdev_stop(&framebuffer);
    return 1;
  }
  m8c_cp0_hud_status status = {0};
  char serial_path[160];
  status.connected =
      m8c_cp0_find_m8_serial(serial_path, sizeof(serial_path));
  status.battery_percent = -1;
  (void)m8c_cp0_read_first_int(
      "/sys/class/power_supply/bq27220-0/capacity",
      &status.battery_percent);
  status.cpu_temperature_c = 0;
  (void)m8c_cp0_read_thermal_file(
      "/sys/class/thermal/thermal_zone0/temp",
      &status.cpu_temperature_c);
  const bool rendered = m8c_cp0_hud_render(pixels, 320, 170, &status);
  const bool presented =
      rendered &&
      m8c_cp0_linux_fbdev_present_rect(
          &framebuffer,
          (m8c_cp0_rect){.x = 0, .y = 0, .w = 320, .h = 170},
          pixels,
          320);
  if (!presented) {
    fprintf(stderr, "failed to render HUD\n");
  } else {
    printf("internal HUD presented to %s\n", path);
  }

  free(pixels);
  m8c_cp0_linux_fbdev_stop(&framebuffer);
  return presented ? 0 : 1;
}
