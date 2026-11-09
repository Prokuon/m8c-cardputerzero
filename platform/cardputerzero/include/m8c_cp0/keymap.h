#ifndef M8C_CP0_KEYMAP_H
#define M8C_CP0_KEYMAP_H

#include <stdbool.h>
#include <stdint.h>

enum m8c_cp0_key_bits {
  M8C_CP0_KEY_EDIT = 1u << 0,
  M8C_CP0_KEY_OPT = 1u << 1,
  M8C_CP0_KEY_RIGHT = 1u << 2,
  M8C_CP0_KEY_START = 1u << 3,
  M8C_CP0_KEY_SELECT = 1u << 4,
  M8C_CP0_KEY_DOWN = 1u << 5,
  M8C_CP0_KEY_UP = 1u << 6,
  M8C_CP0_KEY_LEFT = 1u << 7,
};

/* Linux input event codes used by the CardputerZero port. */
enum m8c_cp0_linux_key_code {
  M8C_CP0_LINUX_KEY_ESC = 1,
  M8C_CP0_LINUX_KEY_4 = 5,
  M8C_CP0_LINUX_KEY_5 = 6,
  M8C_CP0_LINUX_KEY_6 = 7,
  M8C_CP0_LINUX_KEY_7 = 8,
  M8C_CP0_LINUX_KEY_8 = 9,
  M8C_CP0_LINUX_KEY_R = 19,
  M8C_CP0_LINUX_KEY_LEFTCTRL = 29,
  M8C_CP0_LINUX_KEY_F = 33,
  M8C_CP0_LINUX_KEY_LEFTSHIFT = 42,
  M8C_CP0_LINUX_KEY_Z = 44,
  M8C_CP0_LINUX_KEY_X = 45,
  M8C_CP0_LINUX_KEY_C = 46,
  M8C_CP0_LINUX_KEY_LEFTALT = 56,
  M8C_CP0_LINUX_KEY_SPACE = 57,
  M8C_CP0_LINUX_KEY_UP = 103,
  M8C_CP0_LINUX_KEY_LEFT = 105,
  M8C_CP0_LINUX_KEY_RIGHT = 106,
  M8C_CP0_LINUX_KEY_DOWN = 108,
};

typedef struct m8c_cp0_keymap {
  uint8_t controller_bits;
  uint16_t up;
  uint16_t down;
  uint16_t left;
  uint16_t right;
  uint16_t select;
  uint16_t start;
  uint16_t opt;
  uint16_t edit;
  bool escape_pressed;
  bool settings_requested;
  bool keyjazz_enabled;
  bool reset_requested;
} m8c_cp0_keymap;

void m8c_cp0_keymap_init(m8c_cp0_keymap *keymap);
void m8c_cp0_keymap_reset_defaults(m8c_cp0_keymap *keymap);
bool m8c_cp0_keymap_apply(
    m8c_cp0_keymap *keymap,
    uint16_t linux_key_code,
    bool pressed);
uint8_t m8c_cp0_keymap_bit_for_code(
    m8c_cp0_keymap *keymap,
    uint16_t linux_key_code);
uint16_t m8c_cp0_keymap_code_for_bit(
    const m8c_cp0_keymap *keymap,
    uint8_t bit);
bool m8c_cp0_keymap_set_code_for_bit(
    m8c_cp0_keymap *keymap,
    uint8_t bit,
    uint16_t linux_key_code);
const char *m8c_cp0_keymap_action_name(uint8_t bit);
const char *m8c_cp0_keymap_code_name(uint16_t linux_key_code);
bool m8c_cp0_keymap_load_file(
    m8c_cp0_keymap *keymap,
    const char *path);
bool m8c_cp0_keymap_save_file(
    const m8c_cp0_keymap *keymap,
    const char *path);

#endif
