#include <string.h>

#include "m8c_cp0/slip_decoder.h"
#include "test_assert.h"

static uint8_t last_packet[8];
static size_t last_length;
static unsigned callback_count;

static void capture_packet(
    void *context,
    const uint8_t *packet,
    size_t length) {
  (void)context;
  callback_count++;
  last_length = length;
  if (length <= sizeof(last_packet)) {
    memcpy(last_packet, packet, length);
  }
}

int main(void) {
  m8c_cp0_slip_decoder decoder;
  m8c_cp0_slip_decoder_init(&decoder);

  const uint8_t encoded_a[] = {
      0xC0, 0x01, 0xDB, 0xDC, 0x02, 0xDB, 0xDD, 0x03, 0xC0,
  };
  for (size_t i = 0; i < sizeof(encoded_a); ++i) {
    CHECK_TRUE(m8c_cp0_slip_decoder_feed(
        &decoder, encoded_a[i], capture_packet, NULL));
  }
  CHECK_EQ_U32(1, decoder.packets);
  CHECK_EQ_U32(1, callback_count);
  CHECK_EQ_U32(5, last_length);
  CHECK_EQ_U32(0x01, last_packet[0]);
  CHECK_EQ_U32(0xC0, last_packet[1]);
  CHECK_EQ_U32(0x02, last_packet[2]);
  CHECK_EQ_U32(0xDB, last_packet[3]);
  CHECK_EQ_U32(0x03, last_packet[4]);

  const uint8_t encoded_b[] = {0xC0, 0x04, 0x05, 0xC0};
  for (size_t i = 0; i < sizeof(encoded_b); ++i) {
    CHECK_TRUE(m8c_cp0_slip_decoder_feed(
        &decoder, encoded_b[i], capture_packet, NULL));
  }
  CHECK_EQ_U32(2, decoder.packets);
  CHECK_EQ_U32(2, last_length);
  CHECK_EQ_U32(0x04, last_packet[0]);
  CHECK_EQ_U32(0x05, last_packet[1]);
  CHECK_EQ_U32(0, decoder.errors);

  CHECK_TRUE(m8c_cp0_slip_decoder_feed(
      &decoder, 0xDB, capture_packet, NULL));
  CHECK_TRUE(m8c_cp0_slip_decoder_feed(
      &decoder, 0xAA, capture_packet, NULL));
  CHECK_TRUE(m8c_cp0_slip_decoder_feed(
      &decoder, 0xC0, capture_packet, NULL));
  CHECK_EQ_U32(1, decoder.errors);
  CHECK_EQ_U32(3, decoder.packets);
  return 0;
}
