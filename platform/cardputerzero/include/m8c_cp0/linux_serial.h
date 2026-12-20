#ifndef M8C_CP0_LINUX_SERIAL_H
#define M8C_CP0_LINUX_SERIAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

typedef struct m8c_cp0_linux_serial {
  int fd;
  bool owns_fd;
  char path[160];
} m8c_cp0_linux_serial;

void m8c_cp0_linux_serial_init(m8c_cp0_linux_serial *serial);
bool m8c_cp0_linux_serial_open(
    m8c_cp0_linux_serial *serial,
    const char *path);
bool m8c_cp0_linux_serial_adopt_fd(
    m8c_cp0_linux_serial *serial,
    int fd,
    bool owns_fd);
bool m8c_cp0_linux_serial_configure(m8c_cp0_linux_serial *serial);
ssize_t m8c_cp0_linux_serial_read(
    m8c_cp0_linux_serial *serial,
    uint8_t *buffer,
    size_t length);
bool m8c_cp0_linux_serial_write(
    m8c_cp0_linux_serial *serial,
    const uint8_t *buffer,
    size_t length);
bool m8c_cp0_linux_serial_drain(m8c_cp0_linux_serial *serial);
bool m8c_cp0_find_m8_serial(char *path, size_t path_size);
void m8c_cp0_linux_serial_close(m8c_cp0_linux_serial *serial);

#endif
