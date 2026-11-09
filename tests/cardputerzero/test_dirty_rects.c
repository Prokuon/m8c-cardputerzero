#include <stddef.h>

#include "m8c_cp0/dirty_rects.h"
#include "test_assert.h"

int main(void) {
  m8c_cp0_dirty_rects dirty;
  m8c_cp0_dirty_rects_init(&dirty);
  CHECK_TRUE(m8c_cp0_dirty_rects_empty(&dirty));

  CHECK_TRUE(m8c_cp0_dirty_rects_add(
      &dirty, (m8c_cp0_rect){.x = 10, .y = 20, .w = 5, .h = 5}));
  CHECK_TRUE(m8c_cp0_dirty_rects_add(
      &dirty, (m8c_cp0_rect){.x = 15, .y = 20, .w = 5, .h = 5}));
  CHECK_EQ_U32(1, dirty.count);
  CHECK_EQ_U32(10, dirty.rects[0].x);
  CHECK_EQ_U32(20, dirty.rects[0].y);
  CHECK_EQ_U32(10, dirty.rects[0].w);
  CHECK_EQ_U32(5, dirty.rects[0].h);

  CHECK_TRUE(m8c_cp0_dirty_rects_add(
      &dirty, (m8c_cp0_rect){.x = 100, .y = 100, .w = 2, .h = 2}));
  CHECK_EQ_U32(2, dirty.count);
  CHECK_FALSE(m8c_cp0_dirty_rects_empty(&dirty));

  CHECK_FALSE(m8c_cp0_dirty_rects_add(
      &dirty, (m8c_cp0_rect){.x = 400, .y = 0, .w = 5, .h = 5}));
  CHECK_TRUE(m8c_cp0_dirty_rects_add(
      &dirty, (m8c_cp0_rect){.x = 318, .y = 238, .w = 20, .h = 20}));
  CHECK_EQ_U32(3, dirty.count);
  CHECK_EQ_U32(2, dirty.rects[2].w);
  CHECK_EQ_U32(2, dirty.rects[2].h);

  m8c_cp0_dirty_rects_invalidate_all(&dirty);
  CHECK_TRUE(dirty.full);
  CHECK_EQ_U32(0, dirty.count);

  m8c_cp0_dirty_rects_clear(&dirty);
  CHECK_TRUE(m8c_cp0_dirty_rects_empty(&dirty));
  return 0;
}

