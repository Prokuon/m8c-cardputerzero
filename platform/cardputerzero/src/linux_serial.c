#include "m8c_cp0/linux_serial.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <termios.h>
#include <unistd.h>

static bool read_hex_file(const char *path, int *value) {
  FILE *file = fopen(path, "r");
  if (file == NULL) {
    return false;
  }
  unsigned parsed = 0;
  const int count = fscanf(file, "%x", &parsed);
  fclose(file);
  if (count != 1) {
    return false;
  }
  *value = (int)parsed;
  return true;
}

static bool usb_ids_match(const char *tty_name) {
  char class_path[PATH_MAX];
  const int length = snprintf(
      class_path, sizeof(class_path), "/sys/class/tty/%s/device", tty_name);
  if (length <= 0 || (size_t)length >= sizeof(class_path)) {
    return false;
  }
  char resolved[PATH_MAX];
  if (realpath(class_path, resolved) == NULL) {
    return false;
  }

  char current[PATH_MAX];
  strcpy(current, resolved);
  for (unsigned depth = 0; depth < 7; ++depth) {
    char vendor_path[PATH_MAX + 16];
    char product_path[PATH_MAX + 16];
    snprintf(vendor_path, sizeof(vendor_path), "%s/idVendor", current);
    snprintf(product_path, sizeof(product_path), "%s/idProduct", current);
    int vendor = 0;
    int product = 0;
    if (read_hex_file(vendor_path, &vendor) &&
        read_hex_file(product_path, &product)) {
      return vendor == 0x16C0 &&
             (product == 0x048A || product == 0x048B);
    }
    char *slash = strrchr(current, '/');
    if (slash == NULL || slash == current) {
      break;
    }
    *slash = '\0';
  }
  return false;
}

void m8c_cp0_linux_serial_init(m8c_cp0_linux_serial *serial) {
  if (serial != NULL) {
    memset(serial, 0, sizeof(*serial));
    serial->fd = -1;
  }
}

bool m8c_cp0_linux_serial_configure(m8c_cp0_linux_serial *serial) {
  if (serial == NULL || serial->fd < 0) {
    return false;
  }
  struct termios options;
  if (tcgetattr(serial->fd, &options) < 0) {
    return false;
  }
  cfmakeraw(&options);
  cfsetispeed(&options, B115200);
  cfsetospeed(&options, B115200);
  options.c_cflag |= CLOCAL | CREAD;
  options.c_cflag &= (tcflag_t)~CSTOPB;
  options.c_cflag &= (tcflag_t)~PARENB;
  options.c_cflag &= (tcflag_t)~CSIZE;
  options.c_cflag |= CS8;
  options.c_cc[VMIN] = 0;
  options.c_cc[VTIME] = 0;
  if (tcsetattr(serial->fd, TCSANOW, &options) < 0) {
    return false;
  }

  /*
   * M8 Headless does not emit its remote-display stream until the CDC
   * host asserts modem control. PTYs and some adapters do not support
   * these ioctls, so modem control remains best-effort.
   */
  int modem_bits = TIOCM_DTR | TIOCM_RTS;
  (void)ioctl(serial->fd, TIOCMBIS, &modem_bits);
  return true;
}

bool m8c_cp0_linux_serial_adopt_fd(
    m8c_cp0_linux_serial *serial,
    int fd,
    bool owns_fd) {
  if (serial == NULL || fd < 0) {
    return false;
  }
  m8c_cp0_linux_serial_close(serial);
  m8c_cp0_linux_serial_init(serial);
  serial->fd = fd;
  serial->owns_fd = owns_fd;
  return m8c_cp0_linux_serial_configure(serial);
}

bool m8c_cp0_linux_serial_open(
    m8c_cp0_linux_serial *serial,
    const char *path) {
  if (serial == NULL || path == NULL || path[0] == '\0') {
    return false;
  }
  m8c_cp0_linux_serial_close(serial);
  m8c_cp0_linux_serial_init(serial);
  const int fd = open(
      path, O_RDWR | O_NOCTTY | O_NONBLOCK | O_CLOEXEC);
  if (fd < 0) {
    return false;
  }
  serial->fd = fd;
  serial->owns_fd = true;
  if (strlen(path) < sizeof(serial->path)) {
    strcpy(serial->path, path);
  }
  if (!m8c_cp0_linux_serial_configure(serial)) {
    m8c_cp0_linux_serial_close(serial);
    return false;
  }
  return true;
}

ssize_t m8c_cp0_linux_serial_read(
    m8c_cp0_linux_serial *serial,
    uint8_t *buffer,
    size_t length) {
  if (serial == NULL || serial->fd < 0 || buffer == NULL || length == 0) {
    return -1;
  }
  ssize_t result;
  do {
    result = read(serial->fd, buffer, length);
  } while (result < 0 && errno == EINTR);
  return result;
}

bool m8c_cp0_linux_serial_write(
    m8c_cp0_linux_serial *serial,
    const uint8_t *buffer,
    size_t length) {
  if (serial == NULL || serial->fd < 0 || buffer == NULL) {
    return false;
  }
  size_t offset = 0;
  while (offset < length) {
    const ssize_t written = write(
        serial->fd, buffer + offset, length - offset);
    if (written < 0 && errno == EINTR) {
      continue;
    }
    if (written <= 0) {
      return false;
    }
    offset += (size_t)written;
  }
  return true;
}

bool m8c_cp0_linux_serial_drain(m8c_cp0_linux_serial *serial) {
  if (serial == NULL || serial->fd < 0) {
    return false;
  }
  int result;
  do {
    result = tcdrain(serial->fd);
  } while (result < 0 && errno == EINTR);
  return result == 0;
}

bool m8c_cp0_find_m8_serial(char *path, size_t path_size) {
  if (path == NULL || path_size == 0) {
    return false;
  }
  char by_id[PATH_MAX] = "/dev/m8headless";
  if (access(by_id, R_OK | W_OK) == 0) {
    if (strlen(by_id) >= path_size) {
      return false;
    }
    strcpy(path, by_id);
    return true;
  }

  for (unsigned index = 0; index < 10; ++index) {
    char name[32];
    snprintf(name, sizeof(name), "ttyACM%u", index);
    if (!usb_ids_match(name)) {
      continue;
    }
    char candidate[64];
    snprintf(candidate, sizeof(candidate), "/dev/%s", name);
    if (strlen(candidate) >= path_size) {
      return false;
    }
    strcpy(path, candidate);
    return true;
  }
  return false;
}

void m8c_cp0_linux_serial_close(m8c_cp0_linux_serial *serial) {
  if (serial == NULL) {
    return;
  }
  if (serial->fd >= 0 && serial->owns_fd) {
    close(serial->fd);
  }
  serial->fd = -1;
  serial->owns_fd = false;
}
