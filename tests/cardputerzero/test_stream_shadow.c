#include "m8c_cp0/stream_shadow.h"
#include "test_assert.h"

int main(void) {
  m8c_cp0_stream_shadow shadow;
  m8c_cp0_stream_shadow_init(&shadow);

  const uint8_t system_info[] = {0xFF, 0x00, 0x06, 0x02, 0x01, 0x00};
  CHECK_TRUE(m8c_cp0_stream_shadow_process(
      &shadow, system_info, sizeof(system_info)));
  CHECK_TRUE(shadow.system_info_valid);
  CHECK_EQ_U32(0, shadow.hardware_type);
  CHECK_EQ_U32(6, shadow.firmware_major);
  CHECK_EQ_U32(2, shadow.firmware_minor);
  CHECK_EQ_U32(1, shadow.firmware_build);

  const uint8_t rectangle[] = {
      0xFE, 0x10, 0x00, 0x20, 0x00,
      0x20, 0x00, 0x10, 0x00, 0x11, 0x22, 0x33,
  };
  CHECK_TRUE(m8c_cp0_stream_shadow_process(
      &shadow, rectangle, sizeof(rectangle)));
  CHECK_EQ_U32(1, shadow.rectangles);
  CHECK_EQ_U32(16, shadow.draw_bounds.x);
  CHECK_EQ_U32(32, shadow.draw_bounds.y);
  CHECK_EQ_U32(32, shadow.draw_bounds.w);
  CHECK_EQ_U32(16, shadow.draw_bounds.h);

  const uint8_t character[] = {
      0xFD, 'A', 0x00, 0x00, 0x00, 0x00,
      0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00,
  };
  CHECK_TRUE(m8c_cp0_stream_shadow_process(
      &shadow, character, sizeof(character)));
  CHECK_EQ_U32(1, shadow.characters);

  const uint8_t waveform[] = {0xFC, 0x10, 0x20, 0x30, 1, 2, 3, 4};
  CHECK_TRUE(m8c_cp0_stream_shadow_process(
      &shadow, waveform, sizeof(waveform)));
  CHECK_EQ_U32(1, shadow.waveforms);
  CHECK_EQ_U32(4, shadow.last_waveform_points);

  const uint8_t joypad[] = {0xFB, 0x00, 0x00};
  CHECK_TRUE(m8c_cp0_stream_shadow_process(&shadow, joypad, sizeof(joypad)));
  CHECK_EQ_U32(1, shadow.joypad_reports);

  const uint8_t invalid[] = {0xFA};
  CHECK_FALSE(m8c_cp0_stream_shadow_process(
      &shadow, invalid, sizeof(invalid)));
  CHECK_EQ_U32(1, shadow.invalid_packets);
  CHECK_EQ_U32(6, shadow.packets);
  return 0;
}

