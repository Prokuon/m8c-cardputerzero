#include <stdlib.h>

#include "m8c_cp0/system_telemetry.h"
#include "test_assert.h"

int main(void) {
  int value;
  CHECK_TRUE(m8c_cp0_parse_first_int("-17\n", &value));
  CHECK_EQ_U32((unsigned)-17, (unsigned)value);

  int temperature;
  CHECK_TRUE(m8c_cp0_parse_thermal_millidegrees("42500\n", &temperature));
  CHECK_EQ_U32(43, temperature);
  CHECK_TRUE(m8c_cp0_parse_thermal_millidegrees("-2500\n", &temperature));
  CHECK_EQ_U32((unsigned)-3, (unsigned)temperature);

  unsigned available;
  CHECK_TRUE(m8c_cp0_parse_mem_available_mb(
      "MemTotal: 524288 kB\nMemAvailable: 262144 kB\n",
      &available));
  CHECK_EQ_U32(256, available);
  CHECK_FALSE(m8c_cp0_parse_mem_available_mb(
      "MemTotal: 524288 kB\n", &available));
  return 0;
}

