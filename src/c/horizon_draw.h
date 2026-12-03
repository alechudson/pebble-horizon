#pragma once

#include <pebble.h>
#include "horizon_state.h"

void horizon_draw_watchface(GContext *ctx, Layer *layer, const HorizonState *state);
