#include "m8c_cp0/dirty_rects.h"

static m8c_cp0_rect clamp_to_display(m8c_cp0_rect rect) {
  uint32_t right = m8c_cp0_rect_right(rect);
  uint32_t bottom = m8c_cp0_rect_bottom(rect);

  if (rect.x >= M8C_CP0_DISPLAY_WIDTH || rect.y >= M8C_CP0_DISPLAY_HEIGHT) {
    return (m8c_cp0_rect){0};
  }
  if (right > M8C_CP0_DISPLAY_WIDTH) {
    right = M8C_CP0_DISPLAY_WIDTH;
  }
  if (bottom > M8C_CP0_DISPLAY_HEIGHT) {
    bottom = M8C_CP0_DISPLAY_HEIGHT;
  }

  rect.w = (uint16_t)(right - rect.x);
  rect.h = (uint16_t)(bottom - rect.y);
  return rect;
}

void m8c_cp0_dirty_rects_init(m8c_cp0_dirty_rects *set) {
  if (set == NULL) {
    return;
  }
  set->count = 0;
  set->full = false;
}

void m8c_cp0_dirty_rects_clear(m8c_cp0_dirty_rects *set) {
  m8c_cp0_dirty_rects_init(set);
}

void m8c_cp0_dirty_rects_invalidate_all(m8c_cp0_dirty_rects *set) {
  if (set == NULL) {
    return;
  }
  set->count = 0;
  set->full = true;
}

bool m8c_cp0_dirty_rects_empty(const m8c_cp0_dirty_rects *set) {
  return set == NULL || (!set->full && set->count == 0);
}

bool m8c_cp0_dirty_rects_add(m8c_cp0_dirty_rects *set, m8c_cp0_rect rect) {
  if (set == NULL || !m8c_cp0_rect_valid(rect)) {
    return false;
  }
  if (set->full) {
    return true;
  }

  rect = clamp_to_display(rect);
  if (!m8c_cp0_rect_valid(rect)) {
    return false;
  }
  if (rect.x == 0 && rect.y == 0 && rect.w == M8C_CP0_DISPLAY_WIDTH &&
      rect.h == M8C_CP0_DISPLAY_HEIGHT) {
    m8c_cp0_dirty_rects_invalidate_all(set);
    return true;
  }

  m8c_cp0_rect merged = rect;
  for (;;) {
    bool merged_more = false;
    for (size_t i = 0; i < set->count; ++i) {
      if (!m8c_cp0_rect_overlaps_or_touches(set->rects[i], merged)) {
        continue;
      }
      merged = m8c_cp0_rect_union(set->rects[i], merged);
      for (size_t j = i + 1; j < set->count; ++j) {
        set->rects[j - 1] = set->rects[j];
      }
      set->count--;
      merged_more = true;
      break;
    }
    if (!merged_more) {
      break;
    }
  }

  if (merged.x == 0 && merged.y == 0 && merged.w == M8C_CP0_DISPLAY_WIDTH &&
      merged.h == M8C_CP0_DISPLAY_HEIGHT) {
    m8c_cp0_dirty_rects_invalidate_all(set);
    return true;
  }

  if (set->count == M8C_CP0_MAX_DIRTY_RECTS) {
    m8c_cp0_dirty_rects_invalidate_all(set);
    return true;
  }

  set->rects[set->count++] = merged;
  return true;
}

