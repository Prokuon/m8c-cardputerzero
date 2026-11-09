#include "m8c_cp0/evdev_input.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

static const char *const kDefaultPath =
    "/dev/input/by-path/platform-3f804000.i2c-event";

static bool has_expected_keys(int fd) {
  unsigned long key_bits[(KEY_MAX / (sizeof(unsigned long) * 8)) + 1] = {0};
  if (ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(key_bits)), key_bits) < 0) {
    return false;
  }
  const size_t bits_per_word = sizeof(unsigned long) * 8;
  const uint16_t expected[] = {
      KEY_F, KEY_X, KEY_Z, KEY_C, KEY_LEFTSHIFT, KEY_SPACE, KEY_ESC,
  };
  for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i) {
    const size_t code = expected[i];
    if ((key_bits[code / bits_per_word] &
         (1ul << (code % bits_per_word))) == 0) {
      return false;
    }
  }
  return true;
}

void m8c_cp0_evdev_input_init(m8c_cp0_evdev_input *input) {
  if (input != NULL) {
    memset(input, 0, sizeof(*input));
    input->fd = -1;
  }
}

bool m8c_cp0_evdev_input_open(
    m8c_cp0_evdev_input *input,
    const char *path) {
  if (input == NULL || path == NULL || path[0] == '\0' ||
      strlen(path) >= sizeof(input->path)) {
    return false;
  }
  m8c_cp0_evdev_input_close(input);
  m8c_cp0_evdev_input_init(input);
  const int fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
  if (fd < 0) {
    return false;
  }
  input->fd = fd;
  input->owns_fd = true;
  strcpy(input->path, path);
  return true;
}

bool m8c_cp0_evdev_input_adopt_fd(
    m8c_cp0_evdev_input *input,
    int fd,
    bool owns_fd) {
  if (input == NULL || fd < 0) {
    return false;
  }
  m8c_cp0_evdev_input_close(input);
  m8c_cp0_evdev_input_init(input);
  const int flags = fcntl(fd, F_GETFL, 0);
  if (flags < 0 || fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0 ||
      fcntl(fd, F_SETFD, FD_CLOEXEC) < 0) {
    if (owns_fd) {
      close(fd);
    }
    return false;
  }
  input->fd = fd;
  input->owns_fd = owns_fd;
  return true;
}

bool m8c_cp0_evdev_input_open_default(m8c_cp0_evdev_input *input) {
  if (m8c_cp0_evdev_input_open(input, kDefaultPath)) {
    return true;
  }

  DIR *directory = opendir("/dev/input");
  if (directory == NULL) {
    return false;
  }
  bool opened = false;
  struct dirent *entry;
  while ((entry = readdir(directory)) != NULL) {
    if (strncmp(entry->d_name, "event", 5) != 0) {
      continue;
    }
    char path[160];
    const int length =
        snprintf(path, sizeof(path), "/dev/input/%s", entry->d_name);
    if (length <= 0 || (size_t)length >= sizeof(path)) {
      continue;
    }
    const int fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) {
      continue;
    }
    if (has_expected_keys(fd)) {
      m8c_cp0_evdev_input_init(input);
      input->fd = fd;
      input->owns_fd = true;
      strcpy(input->path, path);
      opened = true;
      break;
    }
    close(fd);
  }
  closedir(directory);
  return opened;
}

bool m8c_cp0_evdev_handle_key_event(
    m8c_cp0_keymap *keymap,
    uint16_t code,
    int32_t value) {
  if (keymap == NULL || (value != 0 && value != 1)) {
    return false;
  }
  return m8c_cp0_keymap_apply(keymap, code, value == 1);
}

int m8c_cp0_evdev_input_poll(
    m8c_cp0_evdev_input *input,
    m8c_cp0_keymap *keymap,
    int timeout_ms) {
  if (input == NULL || keymap == NULL || input->fd < 0) {
    return -1;
  }
  struct pollfd poll_fd = {
      .fd = input->fd,
      .events = POLLIN,
  };
  int result;
  do {
    result = poll(&poll_fd, 1, timeout_ms);
  } while (result < 0 && errno == EINTR);
  if (result == 0) {
    return 0;
  }
  if (result < 0 || (poll_fd.revents & (POLLERR | POLLHUP | POLLNVAL))) {
    return -1;
  }

  struct input_event event;
  int handled = 0;
  input->last_key_pressed = false;
  input->last_key_released = false;
  for (;;) {
    const ssize_t count = read(input->fd, &event, sizeof(event));
    if (count == (ssize_t)sizeof(event)) {
      if (event.type == EV_KEY &&
          m8c_cp0_evdev_handle_key_event(
              keymap, event.code, event.value)) {
        handled = 1;
      }
      if (event.type == EV_KEY && event.value == 1) {
        input->last_key_code = event.code;
        input->last_key_pressed = true;
      } else if (event.type == EV_KEY && event.value == 0) {
        input->last_released_key_code = event.code;
        input->last_key_released = true;
      }
      continue;
    }
    if (count < 0 && (errno == EAGAIN || errno == EINTR)) {
      break;
    }
    if (count < 0) {
      return -1;
    }
    break;
  }
  return handled;
}

void m8c_cp0_evdev_input_close(m8c_cp0_evdev_input *input) {
  if (input == NULL) {
    return;
  }
  if (input->fd >= 0 && input->owns_fd) {
    close(input->fd);
  }
  input->fd = -1;
  input->owns_fd = false;
}
