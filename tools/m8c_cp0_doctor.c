#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "m8c_cp0/evdev_input.h"
#include "m8c_cp0/linux_fbdev.h"
#include "m8c_cp0/linux_serial.h"
#include "m8c_cp0/system_telemetry.h"

static bool exists(const char *path) {
  return access(path, F_OK) == 0;
}

static bool readable(const char *path) {
  return access(path, R_OK) == 0;
}

static bool file_contains(const char *path, const char *needle) {
  char buffer[4096];
  FILE *file = fopen(path, "r");
  if (file == NULL) {
    return false;
  }
  const size_t length = fread(buffer, 1, sizeof(buffer) - 1, file);
  fclose(file);
  buffer[length] = '\0';
  return strstr(buffer, needle) != NULL;
}

static void report(
    const char *name,
    bool ok,
    const char *detail) {
  printf("%s %-24s %s\n", ok ? "PASS" : "WARN", name, detail);
}

int main(void) {
  char m8_path[160] = {0};
  const bool m8_found = m8c_cp0_find_m8_serial(m8_path, sizeof(m8_path));
  report("Teensy M8 serial", m8_found, m8_found ? m8_path : "not found");

  const bool headless_exists = exists("/dev/m8headless");
  report(
      "/dev/m8headless",
      headless_exists,
      headless_exists ? "present" : "udev symlink missing");

  const bool spi_exists = exists("/dev/spidev0.1");
  report(
      "/dev/spidev0.1",
      spi_exists,
      spi_exists ? "present" : "SPI0 CS1 node missing");

  const bool gpiochip_exists = exists("/dev/gpiochip0");
  report(
      "/dev/gpiochip0",
      gpiochip_exists,
      gpiochip_exists ? "present" : "GPIO character device missing");

  const bool keyboard_exists =
      exists("/dev/input/by-path/platform-3f804000.i2c-event");
  report(
      "built-in keyboard",
      keyboard_exists,
      keyboard_exists ? "present" : "expected evdev path missing");
  m8c_cp0_evdev_input keyboard;
  m8c_cp0_evdev_input_init(&keyboard);
  const bool keyboard_usable =
      m8c_cp0_evdev_input_open_default(&keyboard);
  report(
      "keyboard key set",
      keyboard_usable,
      keyboard_usable ? "all expected keys present" : "required key capability missing");
  m8c_cp0_evdev_input_close(&keyboard);

  const char *hat_power = "/sys/class/leds/ext_5v_out/brightness";
  char hat_value[16] = {0};
  bool hat_on = false;
  if (readable(hat_power)) {
    FILE *file = fopen(hat_power, "r");
    if (file != NULL) {
      if (fgets(hat_value, sizeof(hat_value), file) != NULL) {
        hat_on = hat_value[0] == '1';
      }
      fclose(file);
    }
  }
  report(
      "EXT 5V",
      hat_on,
      hat_on ? "on" : "off or control unavailable");

  const bool fb0 = exists("/dev/fb0");
  const bool fb1 = exists("/dev/fb1");
  char fb_detail[80];
  snprintf(fb_detail, sizeof(fb_detail), "fb0=%s fb1=%s",
           fb0 ? "yes" : "no", fb1 ? "yes" : "no");
  report("framebuffer", fb0, fb_detail);
  m8c_cp0_linux_fbdev framebuffer;
  m8c_cp0_linux_fbdev_init(&framebuffer);
  const bool framebuffer_usable =
      fb0 && m8c_cp0_linux_fbdev_start(&framebuffer, "/dev/fb0");
  char framebuffer_size[64] = "not opened";
  if (framebuffer_usable) {
    snprintf(
        framebuffer_size,
        sizeof(framebuffer_size),
        "%ux%u %u bpp",
        framebuffer.variable.xres,
        framebuffer.variable.yres,
        framebuffer.variable.bits_per_pixel);
  }
  const bool framebuffer_expected =
      framebuffer_usable &&
      m8c_cp0_linux_fbdev_require_size(&framebuffer, 320, 170);
  report(
      "fb0 geometry",
      framebuffer_expected,
      framebuffer_size);
  m8c_cp0_linux_fbdev_stop(&framebuffer);

  const bool internal_panel =
      exists("/dev/fb_lcd") ||
      file_contains("/proc/fb", "panel-mipi-dbid") ||
      file_contains("/proc/fb", "fb_st7789v") ||
      file_contains("/proc/fb", "ST7789");
  report(
      "internal ST7789",
      internal_panel,
      internal_panel ? "detected in /proc/fb" : "driver name not detected");

  int temperature = 0;
  if (m8c_cp0_read_thermal_file(
          "/sys/class/thermal/thermal_zone0/temp", &temperature)) {
    char detail[32];
    snprintf(detail, sizeof(detail), "%d C", temperature);
    report("CPU temperature", true, detail);
  } else {
    report("CPU temperature", false, "thermal zone unavailable");
  }

  unsigned available_mb = 0;
  if (m8c_cp0_read_mem_available_mb("/proc/meminfo", &available_mb)) {
    char detail[32];
    snprintf(detail, sizeof(detail), "%u MB available", available_mb);
    report("memory", true, detail);
  } else {
    report("memory", false, "MemAvailable unavailable");
  }

  const bool applaunch = exists("/usr/share/APPLaunch");
  report(
      "APPLaunch",
      applaunch,
      applaunch ? "/usr/share/APPLaunch present" : "not installed");

  return m8_found && spi_exists && gpiochip_exists &&
                 keyboard_exists && keyboard_usable && framebuffer_expected &&
                 internal_panel && applaunch
             ? 0
             : 1;
}
