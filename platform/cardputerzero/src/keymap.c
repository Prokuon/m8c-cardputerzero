#include "m8c_cp0/keymap.h"

#include <linux/input-event-codes.h>
#include <stdio.h>
#include <stddef.h>
#include <string.h>

void m8c_cp0_keymap_init(m8c_cp0_keymap *keymap) {
  if (keymap != NULL) {
    *keymap = (m8c_cp0_keymap){0};
    m8c_cp0_keymap_reset_defaults(keymap);
  }
}

void m8c_cp0_keymap_reset_defaults(m8c_cp0_keymap *keymap) {
  if (keymap == NULL) {
    return;
  }
  keymap->up = M8C_CP0_LINUX_KEY_F;
  keymap->down = M8C_CP0_LINUX_KEY_X;
  keymap->left = M8C_CP0_LINUX_KEY_Z;
  keymap->right = M8C_CP0_LINUX_KEY_C;
  keymap->select = M8C_CP0_LINUX_KEY_LEFTSHIFT;
  keymap->start = M8C_CP0_LINUX_KEY_SPACE;
  keymap->opt = M8C_CP0_LINUX_KEY_LEFTALT;
  keymap->edit = M8C_CP0_LINUX_KEY_LEFTCTRL;
}

static uint16_t *binding_for_bit(
    m8c_cp0_keymap *keymap,
    uint8_t bit) {
  if (keymap == NULL) {
    return NULL;
  }
  switch (bit) {
    case M8C_CP0_KEY_UP: return &keymap->up;
    case M8C_CP0_KEY_DOWN: return &keymap->down;
    case M8C_CP0_KEY_LEFT: return &keymap->left;
    case M8C_CP0_KEY_RIGHT: return &keymap->right;
    case M8C_CP0_KEY_SELECT: return &keymap->select;
    case M8C_CP0_KEY_START: return &keymap->start;
    case M8C_CP0_KEY_OPT: return &keymap->opt;
    case M8C_CP0_KEY_EDIT: return &keymap->edit;
    default: return NULL;
  }
}

static const uint16_t *const_binding_for_bit(
    const m8c_cp0_keymap *keymap,
    uint8_t bit) {
  return binding_for_bit((m8c_cp0_keymap *)keymap, bit);
}

uint8_t m8c_cp0_keymap_bit_for_code(
    m8c_cp0_keymap *keymap,
    uint16_t linux_key_code) {
  if (keymap != NULL) {
    if (linux_key_code == keymap->up) return M8C_CP0_KEY_UP;
    if (linux_key_code == keymap->down) return M8C_CP0_KEY_DOWN;
    if (linux_key_code == keymap->left) return M8C_CP0_KEY_LEFT;
    if (linux_key_code == keymap->right) return M8C_CP0_KEY_RIGHT;
    if (linux_key_code == keymap->select) return M8C_CP0_KEY_SELECT;
    if (linux_key_code == keymap->start) return M8C_CP0_KEY_START;
    if (linux_key_code == keymap->opt) return M8C_CP0_KEY_OPT;
    if (linux_key_code == keymap->edit) return M8C_CP0_KEY_EDIT;
  }
  switch (linux_key_code) {
    case M8C_CP0_LINUX_KEY_UP: return M8C_CP0_KEY_UP;
    case M8C_CP0_LINUX_KEY_DOWN: return M8C_CP0_KEY_DOWN;
    case M8C_CP0_LINUX_KEY_LEFT: return M8C_CP0_KEY_LEFT;
    case M8C_CP0_LINUX_KEY_RIGHT: return M8C_CP0_KEY_RIGHT;
    default: return 0;
  }
}

bool m8c_cp0_keymap_apply(
    m8c_cp0_keymap *keymap,
    uint16_t linux_key_code,
    bool pressed) {
  if (keymap == NULL) {
    return false;
  }

  if (linux_key_code == M8C_CP0_LINUX_KEY_ESC) {
    if (pressed) {
      if ((keymap->controller_bits & M8C_CP0_KEY_SELECT) != 0) {
        keymap->settings_requested = true;
      } else {
        keymap->keyjazz_enabled = !keymap->keyjazz_enabled;
      }
    }
    keymap->escape_pressed = pressed;
    return true;
  }
  if (linux_key_code == M8C_CP0_LINUX_KEY_R) {
    if (pressed) {
      keymap->reset_requested = true;
    }
    return true;
  }

  const uint8_t bit =
      m8c_cp0_keymap_bit_for_code(keymap, linux_key_code);
  if (bit == 0) {
    return false;
  }
  if (pressed) {
    keymap->controller_bits |= bit;
  } else {
    keymap->controller_bits &= (uint8_t)~bit;
  }
  return true;
}

uint16_t m8c_cp0_keymap_code_for_bit(
    const m8c_cp0_keymap *keymap,
    uint8_t bit) {
  const uint16_t *code = const_binding_for_bit(keymap, bit);
  return code != NULL ? *code : 0;
}

bool m8c_cp0_keymap_set_code_for_bit(
    m8c_cp0_keymap *keymap,
    uint8_t bit,
    uint16_t linux_key_code) {
  uint16_t *code = binding_for_bit(keymap, bit);
  if (code == NULL || linux_key_code == 0 ||
      linux_key_code == M8C_CP0_LINUX_KEY_ESC ||
      linux_key_code == M8C_CP0_LINUX_KEY_R ||
      (linux_key_code >= M8C_CP0_LINUX_KEY_4 &&
       linux_key_code <= M8C_CP0_LINUX_KEY_8)) {
    return false;
  }
  static const uint8_t actions[] = {
      M8C_CP0_KEY_UP,
      M8C_CP0_KEY_DOWN,
      M8C_CP0_KEY_LEFT,
      M8C_CP0_KEY_RIGHT,
      M8C_CP0_KEY_SELECT,
      M8C_CP0_KEY_START,
      M8C_CP0_KEY_OPT,
      M8C_CP0_KEY_EDIT,
  };
  for (size_t index = 0; index < sizeof(actions) / sizeof(actions[0]);
       ++index) {
    if (actions[index] != bit &&
        m8c_cp0_keymap_code_for_bit(keymap, actions[index]) ==
            linux_key_code) {
      return false;
    }
  }
  *code = linux_key_code;
  return true;
}

const char *m8c_cp0_keymap_action_name(uint8_t bit) {
  switch (bit) {
    case M8C_CP0_KEY_UP: return "UP";
    case M8C_CP0_KEY_DOWN: return "DOWN";
    case M8C_CP0_KEY_LEFT: return "LEFT";
    case M8C_CP0_KEY_RIGHT: return "RIGHT";
    case M8C_CP0_KEY_SELECT: return "SELECT";
    case M8C_CP0_KEY_START: return "PLAY";
    case M8C_CP0_KEY_OPT: return "OPT";
    case M8C_CP0_KEY_EDIT: return "EDIT";
    default: return "UNKNOWN";
  }
}

const char *m8c_cp0_keymap_code_name(uint16_t linux_key_code) {
  typedef struct key_name {
    uint16_t code;
    const char *name;
  } key_name;
  static const key_name names[] = {
      {KEY_ESC, "ESC"},
      {KEY_1, "1"},
      {KEY_2, "2"},
      {KEY_3, "3"},
      {KEY_4, "4"},
      {KEY_5, "5"},
      {KEY_6, "6"},
      {KEY_7, "7"},
      {KEY_8, "8"},
      {KEY_9, "9"},
      {KEY_0, "0"},
      {KEY_MINUS, "-"},
      {KEY_EQUAL, "="},
      {KEY_BACKSPACE, "BKSP"},
      {KEY_TAB, "TAB"},
      {KEY_Q, "Q"},
      {KEY_W, "W"},
      {KEY_E, "E"},
      {KEY_R, "R"},
      {KEY_T, "T"},
      {KEY_Y, "Y"},
      {KEY_U, "U"},
      {KEY_I, "I"},
      {KEY_O, "O"},
      {KEY_P, "P"},
      {KEY_LEFTBRACE, "!"},
      {KEY_RIGHTBRACE, "@"},
      {KEY_ENTER, "OK"},
      {KEY_LEFTCTRL, "LCTRL"},
      {KEY_A, "A"},
      {KEY_S, "S"},
      {KEY_D, "D"},
      {KEY_F, "F"},
      {KEY_G, "G"},
      {KEY_H, "H"},
      {KEY_J, "J"},
      {KEY_K, "K"},
      {KEY_L, "L"},
      {KEY_SEMICOLON, "#"},
      {KEY_APOSTROPHE, "$"},
      {KEY_GRAVE, "%"},
      {KEY_LEFTSHIFT, "LSHIFT"},
      {KEY_BACKSLASH, "^"},
      {KEY_Z, "Z"},
      {KEY_X, "X"},
      {KEY_C, "C"},
      {KEY_V, "V"},
      {KEY_B, "B"},
      {KEY_N, "N"},
      {KEY_M, "M"},
      {KEY_COMMA, "&"},
      {KEY_DOT, "*"},
      {KEY_SLASH, "("},
      {KEY_RIGHTSHIFT, "RSHIFT"},
      {KEY_KPASTERISK, "~"},
      {KEY_LEFTALT, "LALT"},
      {KEY_SPACE, "SPACE"},
      {KEY_CAPSLOCK, "CAPS"},
      {KEY_NUMLOCK, "`"},
      {KEY_KP7, "_"},
      {KEY_KP8, "-"},
      {KEY_KP9, "+"},
      {KEY_KPMINUS, "="},
      {KEY_KP4, "["},
      {KEY_KP5, "]"},
      {KEY_KP6, "{"},
      {KEY_KPPLUS, "}"},
      {KEY_KP1, ";"},
      {KEY_KP2, ":"},
      {KEY_KP3, "'"},
      {KEY_KP0, "\""},
      {KEY_KPDOT, "<"},
      {KEY_ZENKAKUHANKAKU, ">"},
      {KEY_102ND, "\\"},
      {KEY_RO, "|"},
      {KEY_KATAKANA, ","},
      {KEY_HIRAGANA, "."},
      {KEY_HENKAN, "/"},
      {KEY_KATAKANAHIRAGANA, "?"},
      {KEY_MUHENKAN, ")"},
      {KEY_UP, "UP"},
      {KEY_LEFT, "LEFT"},
      {KEY_RIGHT, "RIGHT"},
      {KEY_DOWN, "DOWN"},
  };
  for (size_t index = 0; index < sizeof(names) / sizeof(names[0]);
       ++index) {
    if (names[index].code == linux_key_code) {
      return names[index].name;
    }
  }
  return NULL;
}

static bool parse_binding(
    const char *line,
    const char *name,
    uint16_t *code) {
  const size_t name_length = strlen(name);
  if (strncmp(line, name, name_length) != 0 ||
      line[name_length] != '=') {
    return false;
  }
  unsigned value = 0;
  return sscanf(line + name_length + 1, "%u", &value) == 1 &&
         value > 0 && value <= 0xFFFFu &&
         (*code = (uint16_t)value) != 0;
}

bool m8c_cp0_keymap_load_file(
    m8c_cp0_keymap *keymap,
    const char *path) {
  if (keymap == NULL || path == NULL) {
    return false;
  }
  m8c_cp0_keymap_reset_defaults(keymap);
  FILE *file = fopen(path, "r");
  if (file == NULL) {
    return false;
  }
  char line[128];
  while (fgets(line, sizeof(line), file) != NULL) {
    (void)(parse_binding(line, "up", &keymap->up) ||
           parse_binding(line, "down", &keymap->down) ||
           parse_binding(line, "left", &keymap->left) ||
           parse_binding(line, "right", &keymap->right) ||
           parse_binding(line, "select", &keymap->select) ||
           parse_binding(line, "start", &keymap->start) ||
           parse_binding(line, "opt", &keymap->opt) ||
           parse_binding(line, "edit", &keymap->edit));
  }
  fclose(file);
  static const uint8_t actions[] = {
      M8C_CP0_KEY_UP,
      M8C_CP0_KEY_DOWN,
      M8C_CP0_KEY_LEFT,
      M8C_CP0_KEY_RIGHT,
      M8C_CP0_KEY_SELECT,
      M8C_CP0_KEY_START,
      M8C_CP0_KEY_OPT,
      M8C_CP0_KEY_EDIT,
  };
  for (size_t index = 0; index < sizeof(actions) / sizeof(actions[0]);
       ++index) {
    const uint16_t code =
        m8c_cp0_keymap_code_for_bit(keymap, actions[index]);
    if (code == 0 || code == M8C_CP0_LINUX_KEY_ESC ||
        code == M8C_CP0_LINUX_KEY_R ||
        (code >= M8C_CP0_LINUX_KEY_4 &&
         code <= M8C_CP0_LINUX_KEY_8)) {
      m8c_cp0_keymap_reset_defaults(keymap);
      return false;
    }
    for (size_t other = index + 1;
         other < sizeof(actions) / sizeof(actions[0]);
         ++other) {
      if (code ==
          m8c_cp0_keymap_code_for_bit(keymap, actions[other])) {
        m8c_cp0_keymap_reset_defaults(keymap);
        return false;
      }
    }
  }
  return true;
}

bool m8c_cp0_keymap_save_file(
    const m8c_cp0_keymap *keymap,
    const char *path) {
  if (keymap == NULL || path == NULL) {
    return false;
  }
  FILE *file = fopen(path, "w");
  if (file == NULL) {
    return false;
  }
  const int result = fprintf(
      file,
      "up=%u\n"
      "down=%u\n"
      "left=%u\n"
      "right=%u\n"
      "select=%u\n"
      "start=%u\n"
      "opt=%u\n"
      "edit=%u\n",
      keymap->up,
      keymap->down,
      keymap->left,
      keymap->right,
      keymap->select,
      keymap->start,
      keymap->opt,
      keymap->edit);
  const bool ok = result > 0 && fclose(file) == 0;
  return ok;
}
