#define _DEFAULT_SOURCE

#include <fcntl.h>
#include <pty.h>
#include <string.h>
#include <unistd.h>

#include "m8c_cp0/linux_serial.h"
#include "test_assert.h"

int main(void) {
  int master;
  int slave;
  CHECK_EQ_U32(0, openpty(&master, &slave, NULL, NULL, NULL));

  m8c_cp0_linux_serial serial;
  m8c_cp0_linux_serial_init(&serial);
  CHECK_TRUE(m8c_cp0_linux_serial_adopt_fd(&serial, slave, true));

  const uint8_t outbound[] = {'M', '8', 'C'};
  CHECK_EQ_U32(sizeof(outbound), write(master, outbound, sizeof(outbound)));
  uint8_t input[16] = {0};
  CHECK_EQ_U32(sizeof(outbound),
               m8c_cp0_linux_serial_read(&serial, input, sizeof(input)));
  CHECK_EQ_U32(0, memcmp(input, outbound, sizeof(outbound)));

  const uint8_t reply[] = {'H', 'E', 'A', 'D'};
  CHECK_TRUE(m8c_cp0_linux_serial_write(&serial, reply, sizeof(reply)));
  CHECK_TRUE(m8c_cp0_linux_serial_drain(&serial));
  uint8_t output[16] = {0};
  CHECK_EQ_U32(sizeof(reply), read(master, output, sizeof(output)));
  CHECK_EQ_U32(0, memcmp(output, reply, sizeof(reply)));

  m8c_cp0_linux_serial_close(&serial);
  close(master);
  return 0;
}
