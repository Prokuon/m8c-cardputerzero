#include "m8c_cp0/serial_state.h"

#include <stddef.h>

#define M8C_CP0_SERIAL_MAX_BACKOFF_MS 30000u

void m8c_cp0_serial_state_init(
    m8c_cp0_serial_state *state,
    uint32_t now_ms) {
  if (state == NULL) {
    return;
  }
  state->status = M8C_CP0_SERIAL_DISCONNECTED;
  state->next_retry_ms = now_ms;
  state->retries = 0;
  state->reconnects = 0;
  state->has_connected = false;
}

uint32_t m8c_cp0_serial_retry_delay_ms(unsigned retry_index) {
  if (retry_index >= 5) {
    return M8C_CP0_SERIAL_MAX_BACKOFF_MS;
  }
  const uint32_t delay = 1000u << retry_index;
  return delay > M8C_CP0_SERIAL_MAX_BACKOFF_MS
             ? M8C_CP0_SERIAL_MAX_BACKOFF_MS
             : delay;
}

bool m8c_cp0_serial_request_connect(
    m8c_cp0_serial_state *state,
    uint32_t now_ms) {
  if (state == NULL || state->status == M8C_CP0_SERIAL_CONNECTING ||
      state->status == M8C_CP0_SERIAL_CONNECTED) {
    return false;
  }
  if (state->status == M8C_CP0_SERIAL_BACKOFF &&
      (int32_t)(now_ms - state->next_retry_ms) < 0) {
    return false;
  }
  state->status = M8C_CP0_SERIAL_CONNECTING;
  return true;
}

void m8c_cp0_serial_connected(m8c_cp0_serial_state *state) {
  if (state == NULL) {
    return;
  }
  if (state->has_connected) {
    state->reconnects++;
  }
  state->has_connected = true;
  state->status = M8C_CP0_SERIAL_CONNECTED;
  state->retries = 0;
  state->next_retry_ms = 0;
}

void m8c_cp0_serial_failed(
    m8c_cp0_serial_state *state,
    uint32_t now_ms) {
  if (state == NULL) {
    return;
  }
  const uint32_t delay = m8c_cp0_serial_retry_delay_ms(state->retries);
  state->retries++;
  state->next_retry_ms = now_ms + delay;
  state->status = M8C_CP0_SERIAL_BACKOFF;
}

void m8c_cp0_serial_lost(
    m8c_cp0_serial_state *state,
    uint32_t now_ms) {
  if (state == NULL) {
    return;
  }
  state->retries = 0;
  state->next_retry_ms = now_ms;
  state->status = M8C_CP0_SERIAL_BACKOFF;
}
