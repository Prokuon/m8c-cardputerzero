#include "m8c_cp0/slip_decoder.h"

#include <string.h>

#define SLIP_END 0xC0u
#define SLIP_ESC 0xDBu
#define SLIP_ESC_END 0xDCu
#define SLIP_ESC_ESC 0xDDu

void m8c_cp0_slip_decoder_init(m8c_cp0_slip_decoder *decoder) {
  if (decoder != NULL) {
    memset(decoder, 0, sizeof(*decoder));
  }
}

bool m8c_cp0_slip_decoder_feed(
    m8c_cp0_slip_decoder *decoder,
    uint8_t byte,
    m8c_cp0_slip_packet_callback callback,
    void *context) {
  if (decoder == NULL) {
    return false;
  }

  if (byte == SLIP_END) {
    if (decoder->length > 0) {
      if (callback != NULL) {
        callback(context, decoder->packet, decoder->length);
      }
      decoder->packets++;
    }
    decoder->length = 0;
    decoder->escape = false;
    return true;
  }

  if (decoder->escape) {
    decoder->escape = false;
    if (byte == SLIP_ESC_END) {
      byte = SLIP_END;
    } else if (byte == SLIP_ESC_ESC) {
      byte = SLIP_ESC;
    } else {
      decoder->errors++;
    }
  } else if (byte == SLIP_ESC) {
    decoder->escape = true;
    return true;
  }

  if (decoder->length >= sizeof(decoder->packet)) {
    decoder->errors++;
    decoder->overflow = true;
    decoder->length = 0;
    return false;
  }
  decoder->packet[decoder->length++] = byte;
  return true;
}
