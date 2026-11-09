#include "m8c_cp0/ili9341.h"
#include "test_assert.h"

int main(void) {
  m8c_cp0_ili9341_mock mock;
  m8c_cp0_ili9341_transport transport;
  m8c_cp0_ili9341_mock_init(&mock, &transport);

  m8c_cp0_ili9341 display;
  m8c_cp0_ili9341_init(
      &display,
      transport,
      (m8c_cp0_ili9341_config){
          .madctl = M8C_CP0_ILI9341_DEFAULT_MADCTL,
          .inverted = false,
      });
  CHECK_TRUE(m8c_cp0_ili9341_start(&display));
  CHECK_EQ_U32(1, mock.reset_count);
  CHECK_EQ_U32(460, mock.total_delay_ms);
  CHECK_TRUE(mock.backlight_enabled);
  CHECK_EQ_U32(1, m8c_cp0_ili9341_mock_count_command(&mock, 0x36));
  CHECK_EQ_U32(1, m8c_cp0_ili9341_mock_count_command(&mock, 0x3A));
  CHECK_EQ_U32(1, m8c_cp0_ili9341_mock_count_command(&mock, 0x11));
  CHECK_EQ_U32(1, m8c_cp0_ili9341_mock_count_command(&mock, 0x29));
  CHECK_FALSE(mock.overflow);

  m8c_cp0_ili9341_mock_clear(&mock);
  CHECK_TRUE(m8c_cp0_ili9341_set_window(
      &display, (m8c_cp0_rect){.x = 10, .y = 20, .w = 2, .h = 2}));
  CHECK_EQ_U32(1, m8c_cp0_ili9341_mock_count_command(&mock, 0x2A));
  CHECK_EQ_U32(1, m8c_cp0_ili9341_mock_count_command(&mock, 0x2B));
  CHECK_EQ_U32(1, m8c_cp0_ili9341_mock_count_command(&mock, 0x2C));
  CHECK_EQ_U32(0x00, mock.bytes[1]);
  CHECK_EQ_U32(0x0A, mock.bytes[2]);
  CHECK_EQ_U32(0x00, mock.bytes[3]);
  CHECK_EQ_U32(0x0B, mock.bytes[4]);

  const uint16_t pixels[] = {0x1234, 0xABCD};
  CHECK_TRUE(m8c_cp0_ili9341_write_pixels(&display, pixels, 2));
  CHECK_EQ_U32(0x12, mock.bytes[mock.length - 4]);
  CHECK_EQ_U32(0x34, mock.bytes[mock.length - 3]);
  CHECK_EQ_U32(0xAB, mock.bytes[mock.length - 2]);
  CHECK_EQ_U32(0xCD, mock.bytes[mock.length - 1]);

  m8c_cp0_ili9341_stop(&display);
  CHECK_FALSE(mock.backlight_enabled);
  return 0;
}
