#define _DEFAULT_SOURCE

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "m8c_cp0/sysfs_gpio.h"
#include "test_assert.h"

static void write_text(const char *path, const char *value) {
  const int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
  CHECK_TRUE(fd >= 0);
  CHECK_EQ_U32(strlen(value), write(fd, value, strlen(value)));
  close(fd);
}

static void check_value(const char *path, char expected) {
  FILE *file = fopen(path, "r");
  CHECK_TRUE(file != NULL);
  const int value = fgetc(file);
  fclose(file);
  CHECK_EQ_U32(expected, value);
}

int main(void) {
  char root_template[] = "/tmp/m8c-cp0-gpio.XXXXXX";
  char *root = mkdtemp(root_template);
  CHECK_TRUE(root != NULL);

  char gpio22[192];
  char gpio26[192];
  char value22[224];
  char direction22[224];
  char value26[224];
  char direction26[224];
  char value_log[224];
  char export_path[192];

  snprintf(gpio22, sizeof(gpio22), "%s/gpio22", root);
  snprintf(gpio26, sizeof(gpio26), "%s/gpio26", root);
  CHECK_EQ_U32(0, mkdir(gpio22, 0700));
  CHECK_EQ_U32(0, mkdir(gpio26, 0700));
  snprintf(export_path, sizeof(export_path), "%s/export", root);
  write_text(export_path, "");

  snprintf(value22, sizeof(value22), "%s/value", gpio22);
  snprintf(direction22, sizeof(direction22), "%s/direction", gpio22);
  snprintf(value26, sizeof(value26), "%s/value", gpio26);
  snprintf(direction26, sizeof(direction26), "%s/direction", gpio26);
  write_text(value22, "0");
  write_text(direction22, "in");
  write_text(value26, "0");
  write_text(direction26, "in");

  m8c_cp0_sysfs_gpio dc;
  CHECK_TRUE(m8c_cp0_sysfs_gpio_open_output(&dc, root, 22, true, false));
  check_value(value22, '0');
  CHECK_TRUE(m8c_cp0_sysfs_gpio_set(&dc, true));
  check_value(value22, '1');
  m8c_cp0_sysfs_gpio_close(&dc);

  m8c_cp0_sysfs_gpio reset;
  CHECK_TRUE(m8c_cp0_sysfs_gpio_open_output(&reset, root, 26, false, true));
  check_value(value26, '0');
  CHECK_TRUE(m8c_cp0_sysfs_gpio_set(&reset, false));
  check_value(value26, '1');
  m8c_cp0_sysfs_gpio_close(&reset);

  snprintf(value_log, sizeof(value_log), "%s/ext_5v_out", root);
  write_text(value_log, "0");
  CHECK_TRUE(m8c_cp0_hat_power_set(value_log, true));
  check_value(value_log, '1');

  remove(value22);
  remove(direction22);
  remove(value26);
  remove(direction26);
  remove(value_log);
  remove(export_path);
  rmdir(gpio22);
  rmdir(gpio26);
  rmdir(root);
  return 0;
}

