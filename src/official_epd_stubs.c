#include <stdbool.h>

#include "fb_render.h"

bool display_policy_epoch_is_current(unsigned epoch) {
  (void)epoch;
  return true;
}

void power_mgr_note_epd_refresh_complete(void) {}
