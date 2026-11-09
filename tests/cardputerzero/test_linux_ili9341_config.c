#include "m8c_cp0/linux_ili9341.h"
#include "test_assert.h"
#include <string.h>

int main(void) {
  m8c_cp0_linux_ili9341_config config;
  m8c_cp0_linux_ili9341_config_default(&config);
  CHECK_EQ_U32(20000000, config.spi_speed_hz);
  CHECK_TRUE(strcmp(config.gpio_root, "/dev/gpiochip0") == 0);
  CHECK_EQ_U32(22, config.dc_gpio);
  CHECK_EQ_U32(14, config.rst_gpio);
  CHECK_EQ_U32(15, config.backlight_gpio);
  CHECK_FALSE(config.rst_active_high);
  CHECK_EQ_U32(0xA8, M8C_CP0_ILI9341_DEFAULT_MADCTL);
  CHECK_EQ_U32(0xA8, config.madctl);
  CHECK_TRUE(config.backlight_active_high);
  return 0;
}
