#ifndef M8C_CP0_SERIAL_STATE_H
#define M8C_CP0_SERIAL_STATE_H

#include <stdbool.h>
#include <stdint.h>

typedef enum m8c_cp0_serial_status {
  M8C_CP0_SERIAL_DISCONNECTED,
  M8C_CP0_SERIAL_CONNECTING,
  M8C_CP0_SERIAL_CONNECTED,
  M8C_CP0_SERIAL_BACKOFF,
} m8c_cp0_serial_status;

typedef struct m8c_cp0_serial_state {
  m8c_cp0_serial_status status;
  uint32_t next_retry_ms;
  unsigned retries;
  unsigned reconnects;
  bool has_connected;
} m8c_cp0_serial_state;

void m8c_cp0_serial_state_init(
    m8c_cp0_serial_state *state,
    uint32_t now_ms);
bool m8c_cp0_serial_request_connect(
    m8c_cp0_serial_state *state,
    uint32_t now_ms);
void m8c_cp0_serial_connected(m8c_cp0_serial_state *state);
void m8c_cp0_serial_failed(
    m8c_cp0_serial_state *state,
    uint32_t now_ms);
void m8c_cp0_serial_lost(
    m8c_cp0_serial_state *state,
    uint32_t now_ms);
uint32_t m8c_cp0_serial_retry_delay_ms(unsigned retry_index);

#endif
