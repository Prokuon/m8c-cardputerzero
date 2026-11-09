#include <linux/input.h>
#include <unistd.h>

#include "m8c_cp0/evdev_input.h"
#include "test_assert.h"

static void write_event(int fd, uint16_t type, uint16_t code, int32_t value) {
  const struct input_event event = {
      .type = type,
      .code = code,
      .value = value,
  };
  CHECK_EQ_U32(sizeof(event), write(fd, &event, sizeof(event)));
}

int main(void) {
  int descriptors[2];
  CHECK_EQ_U32(0, pipe(descriptors));

  m8c_cp0_evdev_input input;
  m8c_cp0_evdev_input_init(&input);
  CHECK_TRUE(m8c_cp0_evdev_input_adopt_fd(
      &input, descriptors[0], true));
  m8c_cp0_keymap keymap;
  m8c_cp0_keymap_init(&keymap);

  write_event(descriptors[1], EV_KEY, KEY_F, 1);
  write_event(descriptors[1], EV_SYN, SYN_REPORT, 0);
  CHECK_EQ_U32(1, m8c_cp0_evdev_input_poll(&input, &keymap, 100));
  CHECK_EQ_U32(M8C_CP0_KEY_UP, keymap.controller_bits);

  write_event(descriptors[1], EV_KEY, KEY_F, 0);
  CHECK_EQ_U32(1, m8c_cp0_evdev_input_poll(&input, &keymap, 100));
  CHECK_EQ_U32(0, keymap.controller_bits);

  write_event(descriptors[1], EV_KEY, KEY_LEFTSHIFT, 1);
  write_event(descriptors[1], EV_KEY, KEY_SPACE, 1);
  write_event(descriptors[1], EV_KEY, KEY_LEFTALT, 1);
  write_event(descriptors[1], EV_KEY, KEY_LEFTCTRL, 1);
  CHECK_EQ_U32(1, m8c_cp0_evdev_input_poll(&input, &keymap, 100));
  CHECK_EQ_U32(
      M8C_CP0_KEY_SELECT | M8C_CP0_KEY_START | M8C_CP0_KEY_OPT |
          M8C_CP0_KEY_EDIT,
      keymap.controller_bits);

  write_event(descriptors[1], EV_KEY, KEY_ESC, 1);
  CHECK_EQ_U32(1, m8c_cp0_evdev_input_poll(&input, &keymap, 100));
  CHECK_TRUE(keymap.settings_requested);
  CHECK_FALSE(keymap.keyjazz_enabled);

  write_event(descriptors[1], EV_KEY, KEY_ESC, 0);
  write_event(descriptors[1], EV_KEY, KEY_LEFTSHIFT, 0);
  write_event(descriptors[1], EV_KEY, KEY_SPACE, 0);
  write_event(descriptors[1], EV_KEY, KEY_LEFTALT, 0);
  write_event(descriptors[1], EV_KEY, KEY_LEFTCTRL, 0);
  CHECK_EQ_U32(1, m8c_cp0_evdev_input_poll(&input, &keymap, 100));
  write_event(descriptors[1], EV_KEY, KEY_ESC, 1);
  CHECK_EQ_U32(1, m8c_cp0_evdev_input_poll(&input, &keymap, 100));
  CHECK_TRUE(keymap.keyjazz_enabled);

  m8c_cp0_evdev_input_close(&input);
  close(descriptors[1]);
  return 0;
}
