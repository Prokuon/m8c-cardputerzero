#include "m8c_cp0/keymap.h"
#include "test_assert.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(void) {
  m8c_cp0_keymap keymap;
  m8c_cp0_keymap_init(&keymap);

  CHECK_TRUE(m8c_cp0_keymap_apply(&keymap, M8C_CP0_LINUX_KEY_F, true));
  CHECK_EQ_U32(M8C_CP0_KEY_UP, keymap.controller_bits);
  CHECK_TRUE(m8c_cp0_keymap_apply(&keymap, M8C_CP0_LINUX_KEY_F, false));
  CHECK_EQ_U32(0, keymap.controller_bits);

  CHECK_TRUE(m8c_cp0_keymap_apply(&keymap, M8C_CP0_LINUX_KEY_LEFTSHIFT, true));
  CHECK_TRUE(m8c_cp0_keymap_apply(&keymap, M8C_CP0_LINUX_KEY_SPACE, true));
  CHECK_TRUE(m8c_cp0_keymap_apply(&keymap, M8C_CP0_LINUX_KEY_LEFTALT, true));
  CHECK_TRUE(m8c_cp0_keymap_apply(&keymap, M8C_CP0_LINUX_KEY_LEFTCTRL, true));
  CHECK_EQ_U32(
      M8C_CP0_KEY_SELECT | M8C_CP0_KEY_START | M8C_CP0_KEY_OPT |
          M8C_CP0_KEY_EDIT,
      keymap.controller_bits);

  CHECK_TRUE(m8c_cp0_keymap_apply(&keymap, M8C_CP0_LINUX_KEY_LEFTALT, false));
  CHECK_EQ_U32(
      M8C_CP0_KEY_SELECT | M8C_CP0_KEY_START | M8C_CP0_KEY_EDIT,
      keymap.controller_bits);
  CHECK_TRUE(m8c_cp0_keymap_apply(
      &keymap, M8C_CP0_LINUX_KEY_LEFTSHIFT, false));
  CHECK_TRUE(m8c_cp0_keymap_apply(
      &keymap, M8C_CP0_LINUX_KEY_SPACE, false));
  CHECK_TRUE(m8c_cp0_keymap_apply(
      &keymap, M8C_CP0_LINUX_KEY_LEFTCTRL, false));
  CHECK_EQ_U32(0, keymap.controller_bits);

  CHECK_FALSE(keymap.keyjazz_enabled);
  CHECK_FALSE(keymap.escape_pressed);
  CHECK_TRUE(m8c_cp0_keymap_apply(&keymap, M8C_CP0_LINUX_KEY_ESC, true));
  CHECK_TRUE(keymap.keyjazz_enabled);
  CHECK_TRUE(keymap.escape_pressed);
  CHECK_TRUE(m8c_cp0_keymap_apply(&keymap, M8C_CP0_LINUX_KEY_ESC, false));
  CHECK_TRUE(keymap.keyjazz_enabled);
  CHECK_FALSE(keymap.escape_pressed);
  CHECK_TRUE(m8c_cp0_keymap_apply(&keymap, M8C_CP0_LINUX_KEY_ESC, true));
  CHECK_FALSE(keymap.keyjazz_enabled);

  CHECK_TRUE(m8c_cp0_keymap_apply(
      &keymap, M8C_CP0_LINUX_KEY_LEFTSHIFT, true));
  CHECK_TRUE(m8c_cp0_keymap_apply(
      &keymap, M8C_CP0_LINUX_KEY_ESC, true));
  CHECK_TRUE(keymap.settings_requested);
  CHECK_TRUE(m8c_cp0_keymap_apply(
      &keymap, M8C_CP0_LINUX_KEY_ESC, false));
  CHECK_TRUE(m8c_cp0_keymap_apply(
      &keymap, M8C_CP0_LINUX_KEY_LEFTSHIFT, false));

  CHECK_TRUE(m8c_cp0_keymap_set_code_for_bit(
      &keymap, M8C_CP0_KEY_UP, 17));
  CHECK_EQ_U32(
      17, m8c_cp0_keymap_code_for_bit(&keymap, M8C_CP0_KEY_UP));
  CHECK_FALSE(m8c_cp0_keymap_set_code_for_bit(
      &keymap, M8C_CP0_KEY_UP, M8C_CP0_LINUX_KEY_ESC));
  CHECK_FALSE(m8c_cp0_keymap_set_code_for_bit(
      &keymap, M8C_CP0_KEY_UP, M8C_CP0_LINUX_KEY_4));
  CHECK_FALSE(m8c_cp0_keymap_set_code_for_bit(
      &keymap, M8C_CP0_KEY_UP, M8C_CP0_LINUX_KEY_R));

  CHECK_TRUE(strcmp(m8c_cp0_keymap_code_name(28), "OK") == 0);
  CHECK_TRUE(strcmp(m8c_cp0_keymap_code_name(50), "M") == 0);
  CHECK_TRUE(strcmp(m8c_cp0_keymap_code_name(38), "L") == 0);
  CHECK_TRUE(strcmp(m8c_cp0_keymap_code_name(26), "!") == 0);
  CHECK_TRUE(strcmp(m8c_cp0_keymap_code_name(93), "?") == 0);
  CHECK_TRUE(m8c_cp0_keymap_code_name(255) == NULL);

  const char *path = "/tmp/m8c-cp0-keymap-test.conf";
  CHECK_TRUE(m8c_cp0_keymap_save_file(&keymap, path));
  m8c_cp0_keymap loaded;
  m8c_cp0_keymap_init(&loaded);
  CHECK_TRUE(m8c_cp0_keymap_load_file(&loaded, path));
  CHECK_EQ_U32(
      17, m8c_cp0_keymap_code_for_bit(&loaded, M8C_CP0_KEY_UP));
  unlink(path);

  CHECK_TRUE(m8c_cp0_keymap_apply(&keymap, M8C_CP0_LINUX_KEY_R, true));
  CHECK_TRUE(keymap.reset_requested);
  CHECK_FALSE(m8c_cp0_keymap_apply(&keymap, 250, true));
  return 0;
}
