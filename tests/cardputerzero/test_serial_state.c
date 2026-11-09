#include "m8c_cp0/serial_state.h"
#include "test_assert.h"

int main(void) {
  m8c_cp0_serial_state state;
  m8c_cp0_serial_state_init(&state, 100);
  CHECK_EQ_U32(M8C_CP0_SERIAL_DISCONNECTED, state.status);
  CHECK_TRUE(m8c_cp0_serial_request_connect(&state, 100));
  CHECK_EQ_U32(M8C_CP0_SERIAL_CONNECTING, state.status);
  m8c_cp0_serial_connected(&state);
  CHECK_EQ_U32(M8C_CP0_SERIAL_CONNECTED, state.status);
  CHECK_EQ_U32(0, state.reconnects);

  m8c_cp0_serial_lost(&state, 200);
  CHECK_EQ_U32(M8C_CP0_SERIAL_BACKOFF, state.status);
  CHECK_TRUE(m8c_cp0_serial_request_connect(&state, 200));
  CHECK_FALSE(m8c_cp0_serial_request_connect(&state, 200));
  m8c_cp0_serial_failed(&state, 200);
  CHECK_EQ_U32(1200, state.next_retry_ms);
  CHECK_FALSE(m8c_cp0_serial_request_connect(&state, 1199));
  CHECK_TRUE(m8c_cp0_serial_request_connect(&state, 1200));
  m8c_cp0_serial_connected(&state);
  CHECK_EQ_U32(1, state.reconnects);

  CHECK_EQ_U32(1000, m8c_cp0_serial_retry_delay_ms(0));
  CHECK_EQ_U32(2000, m8c_cp0_serial_retry_delay_ms(1));
  CHECK_EQ_U32(4000, m8c_cp0_serial_retry_delay_ms(2));
  CHECK_EQ_U32(30000, m8c_cp0_serial_retry_delay_ms(8));
  return 0;
}

