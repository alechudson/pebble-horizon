#include "horizon_draw.h"

#include <stdio.h>
#include <string.h>

typedef struct {
  GColor bg;
  GColor ink;
  GColor muted;
  GColor pill_bg;
  GColor pill_urgent_bg;
  GColor pill_text;
  GColor sun_arc;
  GColor rain_wave;
  GColor event_block;
  GColor now_cursor;
  GColor step_bar;
} HorizonPalette;

static HorizonPalette prv_get_palette(bool dark) {
  HorizonPalette p;
#if defined(PBL_COLOR)
  if (!dark) {
    p.bg = GColorWhite;
    p.ink = GColorBlack;
    p.muted = GColorDarkGray;
    p.pill_bg = GColorOxfordBlue;
    p.pill_urgent_bg = GColorDarkCandyAppleRed;
    p.pill_text = GColorWhite;
    p.sun_arc = GColorWindsorTan;
    p.rain_wave = GColorCobaltBlue;
    p.event_block = GColorOxfordBlue;
    p.now_cursor = GColorOrange;
    p.step_bar = GColorJaegerGreen;
  } else {
    p.bg = GColorBlack;
    p.ink = GColorWhite;
    p.muted = GColorLightGray;
    p.pill_bg = GColorWhite;
    p.pill_urgent_bg = GColorSunsetOrange;
    p.pill_text = GColorBlack;
    p.sun_arc = GColorChromeYellow;
    p.rain_wave = GColorPictonBlue;
    p.event_block = GColorLightGray;
    p.now_cursor = GColorOrange;
    p.step_bar = GColorBrightGreen;
  }
#else
  if (!dark) {
    p.bg = GColorWhite;
    p.ink = GColorBlack;
    p.muted = GColorBlack;
    p.pill_bg = GColorBlack;
    p.pill_urgent_bg = GColorBlack;
    p.pill_text = GColorWhite;
    p.sun_arc = GColorBlack;
    p.rain_wave = GColorBlack;
    p.event_block = GColorBlack;
    p.now_cursor = GColorBlack;
    p.step_bar = GColorBlack;
  } else {
    p.bg = GColorBlack;
    p.ink = GColorWhite;
    p.muted = GColorWhite;
    p.pill_bg = GColorWhite;
    p.pill_urgent_bg = GColorWhite;
    p.pill_text = GColorBlack;
    p.sun_arc = GColorWhite;
    p.rain_wave = GColorWhite;
    p.event_block = GColorWhite;
    p.now_cursor = GColorWhite;
    p.step_bar = GColorWhite;
  }
#endif
  return p;
}

static void prv_format_hour_label(int hour24, char *buf, size_t len) {
  int h = ((hour24 % 24) + 24) % 24;
  if (clock_is_24h_style()) {
    snprintf(buf, len, "%02d", h);
  } else {
    int h12 = h % 12;
    if (h12 == 0) h12 = 12;
    snprintf(buf, len, "%d%c", h12, h >= 12 ? 'P' : 'A');
  }
}

static int prv_solar_y(int minute_of_day, uint16_t sunrise, uint16_t sunset,
                       int axis_y, int max_arc_h) {
  int m = ((minute_of_day % 1440) + 1440) % 1440;
  if (sunset <= sunrise || m < (int)sunrise || m > (int)sunset) {
    return axis_y - 2;
  }
  int span = (int)sunset - (int)sunrise;
  int32_t angle = ((TRIG_MAX_ANGLE / 2) * (m - (int)sunrise)) / span;
  int32_t s = sin_lookup(angle);  // 0 .. TRIG_MAX_RATIO
  int dy = (int)((s * max_arc_h) / TRIG_MAX_RATIO);
  return axis_y - 3 - dy;
}

static void prv_draw_precip_wave(GContext *ctx, const HorizonState *state,
                                 const HorizonPalette *pal,
                                 int plot_x, int plot_w, int axis_y, int max_wave_h,
                                 int win_start, int win_span) {
  graphics_context_set_stroke_color(ctx, pal->rain_wave);

  for (int dx = 0; dx < plot_w; dx++) {
    int m = win_start + (dx * win_span) / plot_w;
    uint8_t p = horizon_state_precip_at_minute(state, m);
    if (p < 5) continue;

    int wh = (p * max_wave_h) / 100;
    if (wh < 2) wh = 2;
    int px = plot_x + dx;
    int top_y = axis_y - wh;

    // Crisp 1px wave crest
    graphics_draw_pixel(ctx, GPoint(px, top_y));

    // Ordered Bayer checkerboard dither fill underneath
    for (int py = top_y + 1; py < axis_y; py++) {
      bool dot = (p >= 30) ? (((px + py) & 1) == 0)
                           : (((px & 1) == 0) && ((py & 1) == 0));
      if (dot) {
        graphics_draw_pixel(ctx, GPoint(px, py));
      }
    }
  }
}

static void prv_draw_solar_arc(GContext *ctx, const HorizonState *state,
                               const HorizonPalette *pal,
                               int plot_x, int plot_w, int axis_y, int max_arc_h,
                               int win_start, int win_span) {
  uint16_t sr = state->weather.sunrise_min;
  uint16_t ss = state->weather.sunset_min;

  graphics_context_set_fill_color(ctx, pal->sun_arc);
  graphics_context_set_stroke_color(ctx, pal->sun_arc);

  for (int dx = 1; dx < plot_w - 1; dx += 3) {
    int m = win_start + (dx * win_span) / plot_w;
    int m_mod = ((m % 1440) + 1440) % 1440;
    if (m_mod >= (int)sr && m_mod <= (int)ss) {
      int py = prv_solar_y(m_mod, sr, ss, axis_y, max_arc_h);
      graphics_fill_rect(ctx, GRect(plot_x + dx, py, 2, 2), 0, GCornerNone);
    } else if ((dx % 6) == 1) {
      // Subtle sparse night horizon dots
      graphics_draw_pixel(ctx, GPoint(plot_x + dx, axis_y - 2));
    }
  }

  // Tiny sunset marker chevron if sunset falls inside visible window
  for (int day_off = 0; day_off <= 1440; day_off += 1440) {
    int ss_abs = (int)ss + day_off;
    if (ss_abs >= win_start + 20 && ss_abs <= win_start + win_span - 20) {
      int sx = plot_x + ((ss_abs - win_start) * plot_w) / win_span;
      int sy = axis_y - 4;
      graphics_draw_line(ctx, GPoint(sx - 2, sy - 2), GPoint(sx, sy));
      graphics_draw_line(ctx, GPoint(sx + 2, sy - 2), GPoint(sx, sy));
    }
  }
}

static void prv_draw_event_blocks(GContext *ctx, const HorizonState *state,
                                  const HorizonPalette *pal,
                                  int plot_x, int plot_w, int axis_y, int block_h,
                                  int win_start, int win_span) {
  int win_end = win_start + win_span;
  int block_y = axis_y - block_h - 2;

  for (uint8_t i = 0; i < state->events.count; i++) {
    const HorizonEvent *ev = &state->events.items[i];
    int s = (int)ev->start_min;
    int e = (int)ev->end_min;
    if (e <= win_start || s >= win_end) continue;

    if (s < win_start) s = win_start;
    if (e > win_end) e = win_end;

    int x0 = plot_x + ((s - win_start) * plot_w) / win_span;
    int x1 = plot_x + ((e - win_start) * plot_w) / win_span;
    int w = x1 - x0;
    if (w < 6) w = 6;
    if (x0 + w > plot_x + plot_w) {
      x0 = plot_x + plot_w - w;
    }

    // 1px background halo so blocks stay crisp over dithered rain wave
    graphics_context_set_fill_color(ctx, pal->bg);
    graphics_fill_rect(ctx, GRect(x0 - 1, block_y - 1, w + 2, block_h + 2), 3, GCornersAll);

    graphics_context_set_fill_color(ctx, pal->event_block);
    graphics_fill_rect(ctx, GRect(x0, block_y, w, block_h), 3, GCornersAll);
  }
}

static void prv_draw_now_cursor(GContext *ctx, const HorizonState *state,
                                const HorizonPalette *pal,
                                int plot_x, int plot_w, int plot_top, int axis_y, int max_arc_h,
                                int win_start, int win_span, int now_min) {
  if (now_min < win_start || now_min > win_start + win_span) return;

  int nx = plot_x + ((now_min - win_start) * plot_w) / win_span;
  int arc_y = prv_solar_y(now_min, state->weather.sunrise_min, state->weather.sunset_min,
                          axis_y, max_arc_h);
  int top_y = arc_y - 5;
  int min_cursor_top = axis_y - (max_arc_h * 3) / 4;
  if (top_y > min_cursor_top) top_y = min_cursor_top;
  if (top_y < plot_top + 4) top_y = plot_top + 4;

  // Crisp 1px background casing so NOW line stays sharp across event blocks
  graphics_context_set_stroke_color(ctx, pal->bg);
  graphics_draw_line(ctx, GPoint(nx - 1, top_y + 2), GPoint(nx - 1, axis_y - 1));
  graphics_draw_line(ctx, GPoint(nx + 2, top_y + 2), GPoint(nx + 2, axis_y - 1));

  // Main 2px vertical NOW line
  graphics_context_set_fill_color(ctx, pal->now_cursor);
  graphics_fill_rect(ctx, GRect(nx, top_y, 2, axis_y - top_y), 0, GCornerNone);

  // Downward pointer triangle at top of cursor
  graphics_context_set_stroke_color(ctx, pal->now_cursor);
  graphics_draw_line(ctx, GPoint(nx - 3, top_y - 3), GPoint(nx + 4, top_y - 3));
  graphics_draw_line(ctx, GPoint(nx - 2, top_y - 2), GPoint(nx + 3, top_y - 2));
  graphics_draw_line(ctx, GPoint(nx - 1, top_y - 1), GPoint(nx + 2, top_y - 1));
}

static void prv_draw_axis_and_labels(GContext *ctx, const HorizonPalette *pal,
                                     int plot_x, int plot_w, int axis_y,
                                     int win_start, int win_span, int label_step_hrs,
                                     GFont label_font) {
  graphics_context_set_stroke_color(ctx, pal->ink);
  graphics_context_set_text_color(ctx, pal->ink);

  // Crisp 1px baseline
  graphics_draw_line(ctx, GPoint(plot_x, axis_y), GPoint(plot_x + plot_w - 1, axis_y));

  int start_hr = (win_start + 59) / 60;
  int end_hr = (win_start + win_span) / 60;

  for (int h = start_hr; h <= end_hr; h++) {
    int m = h * 60;
    int tx = plot_x + ((m - win_start) * plot_w) / win_span;
    if (tx < plot_x || tx >= plot_x + plot_w) continue;

    bool major = (h % label_step_hrs) == 0;
    int tick_h = major ? 5 : 3;
    graphics_draw_line(ctx, GPoint(tx, axis_y), GPoint(tx, axis_y + tick_h));

    if (major && tx >= plot_x + 8 && tx <= plot_x + plot_w - 10) {
      char lbl[6];
      prv_format_hour_label(h, lbl, sizeof(lbl));
      graphics_draw_text(ctx, lbl, label_font,
                         GRect(tx - 16, axis_y + 3, 32, 16),
                         GTextOverflowModeTrailingEllipsis,
                         GTextAlignmentCenter, NULL);
    }
  }
}

static void prv_draw_step_pace_ribbon(GContext *ctx, const HorizonState *state,
                                      const HorizonPalette *pal,
                                      int plot_x, int plot_w, int plot_top, int axis_y,
                                      int cur_hour, GFont label_font) {
  int max_h = (axis_y - plot_top) - 6;
  uint16_t peak = state->max_hourly_steps;
  if (peak < 200) peak = 200;

  // Baseline
  graphics_context_set_stroke_color(ctx, pal->ink);
  graphics_draw_line(ctx, GPoint(plot_x, axis_y), GPoint(plot_x + plot_w - 1, axis_y));

  int bar_step = plot_w / 24;
  if (bar_step < 4) bar_step = 4;
  int used_w = bar_step * 24;
  int ox = plot_x + (plot_w - used_w) / 2;

  for (int h = 0; h < 24; h++) {
    int bx = ox + h * bar_step;
    int bw = bar_step - 1;
    if (bw < 2) bw = 2;

    uint16_t v = state->hourly_steps[h];
    int bh = (int)(((int32_t)v * max_h) / peak);
    if (v > 0 && bh < 2) bh = 2;

    if (bh > 0) {
      graphics_context_set_fill_color(ctx, (h == cur_hour) ? pal->now_cursor : pal->step_bar);
      graphics_fill_rect(ctx, GRect(bx, axis_y - bh, bw, bh), 1, GCornerTopLeft | GCornerTopRight);
    } else if (h <= cur_hour) {
      graphics_context_set_fill_color(ctx, pal->muted);
      graphics_fill_rect(ctx, GRect(bx, axis_y - 1, bw, 1), 0, GCornerNone);
    }
  }

  // Labels at 0, 6, 12, 18
  graphics_context_set_text_color(ctx, pal->ink);
  int marks[4] = {0, 6, 12, 18};
  for (int i = 0; i < 4; i++) {
    int h = marks[i];
    int tx = ox + h * bar_step + bar_step / 2;
    graphics_draw_line(ctx, GPoint(tx, axis_y), GPoint(tx, axis_y + 4));
    char lbl[6];
    prv_format_hour_label(h, lbl, sizeof(lbl));
    graphics_draw_text(ctx, lbl, label_font,
                       GRect(tx - 14, axis_y + 3, 28, 16),
                       GTextOverflowModeTrailingEllipsis,
                       GTextAlignmentCenter, NULL);
  }
}

void horizon_draw_watchface(GContext *ctx, Layer *layer, const HorizonState *state) {
  GRect full_bounds = layer_get_bounds(layer);
#if !defined(PBL_PLATFORM_APLITE)
  GRect bounds = layer_get_unobstructed_bounds(layer);
#else
  GRect bounds = full_bounds;
#endif

  bool is_round = PBL_IF_ROUND_ELSE(true, false);
  bool is_large = (full_bounds.size.w >= 200);
  bool quick_view = (bounds.size.h < full_bounds.size.h - 24);
  bool dark = horizon_state_is_dark(state);
  HorizonPalette pal = prv_get_palette(dark);

  // Fill background
  graphics_context_set_fill_color(ctx, pal.bg);
  graphics_fill_rect(ctx, full_bounds, 0, GCornerNone);

  time_t now = time(NULL);
  struct tm *t = localtime(&now);
  int now_min = t->tm_hour * 60 + t->tm_min;

  // Choose responsive fonts
  GFont meta_font = fonts_get_system_font(is_large ? FONT_KEY_GOTHIC_18_BOLD : FONT_KEY_GOTHIC_14_BOLD);
  GFont pill_font = fonts_get_system_font(is_large ? FONT_KEY_GOTHIC_18_BOLD : FONT_KEY_GOTHIC_14_BOLD);
  GFont label_font = fonts_get_system_font(is_large ? FONT_KEY_GOTHIC_14_BOLD : FONT_KEY_GOTHIC_14);
  GFont time_font = fonts_get_system_font(FONT_KEY_LECO_42_NUMBERS);

  // ---------------------------------------------------------------------------
  // 1. TOP TELEMETRY BAR
  // ---------------------------------------------------------------------------
  char date_buf[16];
  strftime(date_buf, sizeof(date_buf), "%a %b %d", t);
  // Uppercase date_buf for crisp technical styling
  for (size_t i = 0; date_buf[i] != '\0'; i++) {
    if (date_buf[i] >= 'a' && date_buf[i] <= 'z') {
      date_buf[i] = (char)(date_buf[i] - 'a' + 'A');
    }
  }

  char right_buf[20];
  int disp_temp = horizon_state_display_temp(state);
  const char *unit = state->settings.use_celsius ? "C" : "F";
  const char *chg = state->battery.is_charging ? "+" : "";
  if (state->weather.has_weather) {
    snprintf(right_buf, sizeof(right_buf), "%d°%s %d%%%s",
             disp_temp, unit, (int)state->battery.charge_percent, chg);
  } else {
    snprintf(right_buf, sizeof(right_buf), "%d°%s %d%%%s",
             disp_temp, unit, (int)state->battery.charge_percent, chg);
  }

  int top_y = is_round ? (is_large ? 20 : 12) : (is_large ? 4 : 1);
  int meta_h = is_large ? 22 : 17;
  int divider_y = top_y + meta_h + 2;

  graphics_context_set_text_color(ctx, pal.ink);
  if (is_round) {
    char round_top[32];
    snprintf(round_top, sizeof(round_top), "%s · %d° · %d%%%s",
             date_buf + 4, disp_temp, (int)state->battery.charge_percent, chg);
    int inset = is_large ? 36 : 22;
    graphics_draw_text(ctx, round_top, meta_font,
                       GRect(inset, top_y, bounds.size.w - inset * 2, meta_h),
                       GTextOverflowModeTrailingEllipsis,
                       GTextAlignmentCenter, NULL);
    int line_inset = is_large ? 40 : 26;
    graphics_context_set_stroke_color(ctx, pal.muted);
    graphics_draw_line(ctx, GPoint(line_inset, divider_y),
                       GPoint(bounds.size.w - line_inset, divider_y));
  } else {
    int pad_x = is_large ? 8 : 5;
    graphics_draw_text(ctx, date_buf, meta_font,
                       GRect(pad_x, top_y, bounds.size.w / 2 + 12, meta_h),
                       GTextOverflowModeTrailingEllipsis,
                       GTextAlignmentLeft, NULL);
    graphics_draw_text(ctx, right_buf, meta_font,
                       GRect(bounds.size.w / 2 - 12, top_y, bounds.size.w / 2 + 12 - pad_x, meta_h),
                       GTextOverflowModeTrailingEllipsis,
                       GTextAlignmentRight, NULL);
    graphics_context_set_stroke_color(ctx, pal.ink);
    graphics_draw_line(ctx, GPoint(0, divider_y), GPoint(bounds.size.w - 1, divider_y));
  }

  // ---------------------------------------------------------------------------
  // 2. PRIMARY TIME + SMART CONTEXTUAL PILL
  // ---------------------------------------------------------------------------
  char time_buf[8];
  strftime(time_buf, sizeof(time_buf), clock_is_24h_style() ? "%H:%M" : "%I:%M", t);
  // Strip leading zero on 12h clock? Keep 0-padded for crisp symmetry, or trim?
  // Keeping HH:MM / II:MM gives razor-sharp symmetrical balance like the mockup.

  int time_y;
  int pill_y;
  int pill_h = is_large ? 22 : 17;

  if (quick_view) {
    // Smooth Quick View reflow: vertically center Time + Pill inside unobstructed bounds
    int avail_top = divider_y + 2;
    int avail_h = bounds.size.h - avail_top;
    int block_h = 44 + 6 + pill_h;
    time_y = avail_top + (avail_h - block_h) / 2 - 7;
    if (time_y < divider_y - 4) time_y = divider_y - 4;
    pill_y = time_y + 47;
  } else {
    // Compensate for LECO_42_NUMBERS top ascender padding so time sits crisp and balanced
    time_y = divider_y + (is_large ? 4 : -4);
    pill_y = time_y + (is_large ? 51 : 46);
  }

  graphics_context_set_text_color(ctx, pal.ink);
  graphics_draw_text(ctx, time_buf, time_font,
                     GRect(0, time_y, bounds.size.w, 48),
                     GTextOverflowModeTrailingEllipsis,
                     GTextAlignmentCenter, NULL);

  // Contextual smart pill
  char pill_buf[28];
  bool urgent = false;
  horizon_state_format_pill(state, t, pill_buf, sizeof(pill_buf), &urgent);

  int max_pill_w = bounds.size.w - (is_round ? (is_large ? 56 : 36) : 14);
  GSize text_sz = graphics_text_layout_get_content_size(
      pill_buf, pill_font, GRect(0, 0, max_pill_w - 12, pill_h + 4),
      GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter);
  int pill_w = text_sz.w + 14;
  if (pill_w > max_pill_w) pill_w = max_pill_w;
  if (pill_w < 54) pill_w = 54;
  int pill_x = (bounds.size.w - pill_w) / 2;

  graphics_context_set_fill_color(ctx, urgent ? pal.pill_urgent_bg : pal.pill_bg);
  graphics_fill_rect(ctx, GRect(pill_x, pill_y, pill_w, pill_h), 4, GCornersAll);

  graphics_context_set_text_color(ctx, pal.pill_text);
  int pill_text_y = pill_y + (is_large ? -2 : -1);
  graphics_draw_text(ctx, pill_buf, pill_font,
                     GRect(pill_x + 4, pill_text_y, pill_w - 8, pill_h + 2),
                     GTextOverflowModeTrailingEllipsis,
                     GTextAlignmentCenter, NULL);

  // Stop here when Quick View covers the bottom area
  if (quick_view) {
    return;
  }

  // ---------------------------------------------------------------------------
  // 3. HORIZON TIMELINE RIBBON (LOWER HALF)
  // ---------------------------------------------------------------------------
  int ribbon_inset_x = is_round ? (is_large ? 40 : 28) : (is_large ? 6 : 2);
  int plot_x = ribbon_inset_x;
  int plot_w = bounds.size.w - ribbon_inset_x * 2;
  int plot_top = pill_y + pill_h + (is_large ? 10 : 5);
  int bottom_margin = is_round ? (is_large ? 48 : 34) : (is_large ? 22 : 19);
  int axis_y = bounds.size.h - bottom_margin;
  int plot_h = axis_y - plot_top;
  if (plot_h < 24) return;

  int max_arc_h = plot_h - 8;
  int max_wave_h = (plot_h * 3) / 4;
  int block_h = is_large ? 14 : 11;

#if defined(PBL_HEALTH)
  bool draw_steps = (state->mode == HORIZON_MODE_THIRD);
#else
  bool draw_steps = false;
#endif

  if (draw_steps) {
    prv_draw_step_pace_ribbon(ctx, state, &pal, plot_x, plot_w, plot_top, axis_y,
                              t->tm_hour, label_font);
  } else {
    int win_start = 0;
    int win_span = 12 * 60;
    int label_step_hrs = 3;

    if (state->mode == HORIZON_MODE_12H) {
      // Rolling 12H Horizon anchored 2 hours behind NOW (on whole hour)
      int start_h = t->tm_hour - 2;
      if (start_h < 0) start_h = 0;
      if (start_h > 24) start_h = 24;
      win_start = start_h * 60;
      win_span = 12 * 60;
      label_step_hrs = 3;
    } else if (state->mode == HORIZON_MODE_24H) {
      win_start = 0;
      win_span = 24 * 60;
      label_step_hrs = 6;
    } else {
      // 6H hyperlocal zoom (fallback 3rd mode on non-health watches)
      int start_h = t->tm_hour;
      win_start = start_h * 60;
      win_span = 6 * 60;
      label_step_hrs = 2;
    }

    // Layered rendering: Rain Wave -> Solar Arc -> Calendar Events -> NOW Cursor -> Axis
    prv_draw_precip_wave(ctx, state, &pal, plot_x, plot_w, axis_y, max_wave_h,
                         win_start, win_span);
    prv_draw_solar_arc(ctx, state, &pal, plot_x, plot_w, axis_y, max_arc_h,
                       win_start, win_span);
    prv_draw_event_blocks(ctx, state, &pal, plot_x, plot_w, axis_y, block_h,
                          win_start, win_span);
    prv_draw_now_cursor(ctx, state, &pal, plot_x, plot_w, plot_top, axis_y, max_arc_h,
                        win_start, win_span, now_min);
    prv_draw_axis_and_labels(ctx, &pal, plot_x, plot_w, axis_y,
                             win_start, win_span, label_step_hrs, label_font);
  }

  // Subtle mode tag when user flicks away from default 12H mode (or briefly after flicking)
  if (state->mode != HORIZON_MODE_12H || state->show_mode_badge) {
    const char *tag = "12H";
    if (state->mode == HORIZON_MODE_24H) {
      tag = "24H";
    } else if (state->mode == HORIZON_MODE_THIRD) {
#if defined(PBL_HEALTH)
      tag = "STP";
#else
      tag = "6H";
#endif
    }
    int tag_w = 24;
    int tag_h = 13;
    int tag_x = plot_x + 2;
    int tag_y = plot_top;
    graphics_context_set_fill_color(ctx, pal.ink);
    graphics_fill_rect(ctx, GRect(tag_x, tag_y, tag_w, tag_h), 2, GCornersAll);
    graphics_context_set_text_color(ctx, pal.bg);
    graphics_draw_text(ctx, tag, fonts_get_system_font(FONT_KEY_GOTHIC_14),
                       GRect(tag_x, tag_y - 3, tag_w, 16),
                       GTextOverflowModeTrailingEllipsis,
                       GTextAlignmentCenter, NULL);
  }
}
