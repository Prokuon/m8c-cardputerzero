#ifndef M8C_CP0_DIRTY_RECTS_H
#define M8C_CP0_DIRTY_RECTS_H

#include <stdbool.h>
#include <stddef.h>

#include "m8c_cp0/rect.h"

#define M8C_CP0_MAX_DIRTY_RECTS 16u

typedef struct m8c_cp0_dirty_rects {
  m8c_cp0_rect rects[M8C_CP0_MAX_DIRTY_RECTS];
  size_t count;
  bool full;
} m8c_cp0_dirty_rects;

void m8c_cp0_dirty_rects_init(m8c_cp0_dirty_rects *set);
void m8c_cp0_dirty_rects_clear(m8c_cp0_dirty_rects *set);
void m8c_cp0_dirty_rects_invalidate_all(m8c_cp0_dirty_rects *set);
bool m8c_cp0_dirty_rects_add(m8c_cp0_dirty_rects *set, m8c_cp0_rect rect);
bool m8c_cp0_dirty_rects_empty(const m8c_cp0_dirty_rects *set);

#endif

