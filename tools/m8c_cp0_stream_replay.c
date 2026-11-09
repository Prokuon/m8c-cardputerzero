#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "m8c_cp0/stream_shadow.h"

static bool process_record(
    m8c_cp0_stream_shadow *shadow,
    const uint8_t *data,
    size_t length) {
  if (length == 0 || length > 1024) {
    return false;
  }
  return m8c_cp0_stream_shadow_process(shadow, data, length);
}

static int process_file(
    m8c_cp0_stream_shadow *shadow,
    FILE *file) {
  uint8_t packet[1024];
  while (!feof(file)) {
    uint8_t length_bytes[2];
    if (fread(length_bytes, 1, sizeof(length_bytes), file) == 0) {
      break;
    }
    if (fread(length_bytes + 1, 1, 1, file) != 1) {
      fprintf(stderr, "truncated length field\n");
      return 1;
    }
    const size_t length =
        (size_t)length_bytes[0] | ((size_t)length_bytes[1] << 8u);
    if (length == 0 || length > sizeof(packet)) {
      fprintf(stderr, "invalid packet length: %zu\n", length);
      return 1;
    }
    if (fread(packet, 1, length, file) != length) {
      fprintf(stderr, "truncated packet\n");
      return 1;
    }
    if (!process_record(shadow, packet, length)) {
      fprintf(stderr, "invalid M8 packet in stream\n");
      return 1;
    }
  }
  return ferror(file) ? 1 : 0;
}

static void process_sample(m8c_cp0_stream_shadow *shadow) {
  static const uint8_t system_info[] = {
      0xFF, 0x00, 0x06, 0x02, 0x01, 0x00,
  };
  static const uint8_t rectangle[] = {
      0xFE, 0x10, 0x00, 0x20, 0x00, 0x20, 0x00, 0x10, 0x00, 0x11, 0x22, 0x33,
  };
  static const uint8_t character[] = {
      0xFD, 'A', 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00,
  };
  static const uint8_t waveform[] = {
      0xFC, 0x10, 0x20, 0x30, 0x01, 0x02, 0x03, 0x04,
  };

  (void)process_record(shadow, system_info, sizeof(system_info));
  (void)process_record(shadow, rectangle, sizeof(rectangle));
  (void)process_record(shadow, character, sizeof(character));
  (void)process_record(shadow, waveform, sizeof(waveform));
}

static void print_summary(const m8c_cp0_stream_shadow *shadow) {
  printf("packets=%llu rectangles=%llu characters=%llu waveforms=%llu\n",
         (unsigned long long)shadow->packets,
         (unsigned long long)shadow->rectangles,
         (unsigned long long)shadow->characters,
         (unsigned long long)shadow->waveforms);
  if (shadow->system_info_valid) {
    printf("hardware=%u firmware=%u.%u.%u font=%u\n",
           shadow->hardware_type,
           shadow->firmware_major,
           shadow->firmware_minor,
           shadow->firmware_build,
           shadow->font_mode);
  }
  if (shadow->draw_bounds_valid) {
    printf("draw_bounds=%ux%u+%u+%u\n",
           shadow->draw_bounds.w,
           shadow->draw_bounds.h,
           shadow->draw_bounds.x,
           shadow->draw_bounds.y);
  }
  printf("joypad=%llu system_info=%llu invalid=%llu\n",
         (unsigned long long)shadow->joypad_reports,
         (unsigned long long)shadow->system_info_reports,
         (unsigned long long)shadow->invalid_packets);
}

int main(int argc, char **argv) {
  m8c_cp0_stream_shadow shadow;
  m8c_cp0_stream_shadow_init(&shadow);

  int result = 0;
  if (argc == 1) {
    process_sample(&shadow);
  } else if (argc == 2) {
    FILE *file = fopen(argv[1], "rb");
    if (file == NULL) {
      perror(argv[1]);
      return 1;
    }
    result = process_file(&shadow, file);
    fclose(file);
  } else {
    fprintf(stderr, "usage: %s [length-prefixed-m8-stream]\n", argv[0]);
    return 2;
  }

  print_summary(&shadow);
  return result;
}

