#ifndef M8C_CP0_SLIP_DECODER_H
#define M8C_CP0_SLIP_DECODER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define M8C_CP0_SLIP_MAX_PACKET 2048u

typedef void (*m8c_cp0_slip_packet_callback)(
    void *context,
    const uint8_t *packet,
    size_t length);

typedef struct m8c_cp0_slip_decoder {
  uint8_t packet[M8C_CP0_SLIP_MAX_PACKET];
  size_t length;
  uint32_t packets;
  uint32_t errors;
  bool escape;
  bool overflow;
} m8c_cp0_slip_decoder;

void m8c_cp0_slip_decoder_init(m8c_cp0_slip_decoder *decoder);
bool m8c_cp0_slip_decoder_feed(
    m8c_cp0_slip_decoder *decoder,
    uint8_t byte,
    m8c_cp0_slip_packet_callback callback,
    void *context);

#endif
