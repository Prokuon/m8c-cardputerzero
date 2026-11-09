#ifndef M8C_CP0_EVDEV_INPUT_H
#define M8C_CP0_EVDEV_INPUT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "m8c_cp0/keymap.h"

typedef struct m8c_cp0_evdev_input {
  int fd;
  bool owns_fd;
  uint16_t last_key_code;
  uint16_t last_released_key_code;
  bool last_key_pressed;
  bool last_key_released;
  char path[160];
} m8c_cp0_evdev_input;

void m8c_cp0_evdev_input_init(m8c_cp0_evdev_input *input);
bool m8c_cp0_evdev_input_open(
    m8c_cp0_evdev_input *input,
    const char *path);
bool m8c_cp0_evdev_input_open_default(m8c_cp0_evdev_input *input);
bool m8c_cp0_evdev_input_adopt_fd(
    m8c_cp0_evdev_input *input,
    int fd,
    bool owns_fd);
bool m8c_cp0_evdev_handle_key_event(
    m8c_cp0_keymap *keymap,
    uint16_t code,
    int32_t value);
int m8c_cp0_evdev_input_poll(
    m8c_cp0_evdev_input *input,
    m8c_cp0_keymap *keymap,
    int timeout_ms);
void m8c_cp0_evdev_input_close(m8c_cp0_evdev_input *input);

#endif
