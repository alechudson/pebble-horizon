#include "horizon_draw.h"

#include <stdio.h>
#include <string.h>

typedef struct {
  GColor bg;
  GColor ink;
  GColor muted;
  GColor hairline;
  GColor pill_bg;
  GColor pill_urgent_bg;
  GColor pill_text;
  GColor pill_urgent_text;
  GColor sun_arc;
  GColor sun_arc_past;
  GColor sun_marker;
  GColor sun_glow;
  GColor rain_line;
  GColor rain_fill;
  GColor event_block;
  GColor event_work;
  GColor event_active;
  GColor now_cursor;
  GColor step_bar;
  bool work_hollow;
} HorizonPalette;

static HorizonPalette prv_get_palette(uint8_t palette_id, bool dark) {
  HorizonPalette p;
  p.work_hollow = false;
#if defined(PBL_COLOR)
  if (!dark) {
    p.bg = GColorWhite;
    p.ink = GColorBlack;
    p.muted = GColorDarkGray;
    p.hairline = GColorLightGray;
    p.sun_glow = GColorLightGray;
    p.pill_text = GColorWhite;
    p.pill_urgent_bg = GColorDarkCandyAppleRed;
    p.pill_urgent_text = GColorWhite;

    switch (palette_id) {
      case HORIZON_PALETTE_FOREST:
        p.pill_bg = GColorDarkGreen;
        p.sun_arc = GColorWindsorTan;
        p.sun_arc_past = GColorBrass;
        p.sun_marker = GColorLimerick;
        p.rain_line = GColorTiffanyBlue;
        p.rain_fill = GColorMintGreen;
        p.event_block = GColorDarkGreen;
        p.event_work = GColorTiffanyBlue;
        p.event_active = GColorIslamicGreen;
        p.now_cursor = GColorJaegerGreen;
        p.step_bar = GColorIslamicGreen;
        break;
      case HORIZON_PALETTE_OCEAN:
        p.pill_bg = GColorCobaltBlue;
        p.pill_urgent_bg = GColorOrange;
        p.sun_arc = GColorChromeYellow;
        p.sun_arc_past = GColorRajah;
        p.sun_marker = GColorChromeYellow;
        p.rain_line = GColorBlueMoon;
        p.rain_fill = GColorCeleste;
        p.event_block = GColorCobaltBlue;
        p.event_work = GColorIndigo;
        p.event_active = GColorVividCerulean;
        p.now_cursor = GColorBlueMoon;
        p.step_bar = GColorTiffanyBlue;
        break;
      case HORIZON_PALETTE_SLATE:
        p.pill_bg = GColorIndigo;
        p.pill_urgent_bg = GColorFolly;
        p.sun_arc = GColorLiberty;
        p.sun_arc_past = GColorBabyBlueEyes;
        p.sun_marker = GColorIndigo;
        p.rain_line = GColorPictonBlue;
        p.rain_fill = GColorBabyBlueEyes;
        p.event_block = GColorDarkGray;
        p.event_work = GColorCobaltBlue;
        p.event_active = GColorIndigo;
        p.now_cursor = GColorElectricUltramarine;
        p.step_bar = GColorCadetBlue;
        break;
      case HORIZON_PALETTE_MONO:
        p.pill_bg = GColorBlack;
        p.pill_urgent_bg = GColorDarkGray;
        p.sun_arc = GColorDarkGray;
        p.sun_arc_past = GColorLightGray;
        p.sun_marker = GColorBlack;
        p.rain_line = GColorDarkGray;
        p.rain_fill = GColorLightGray;
        p.event_block = GColorBlack;
        p.event_work = GColorBlack;
        p.event_active = GColorDarkGray;
        p.now_cursor = GColorBlack;
        p.step_bar = GColorDarkGray;
        p.work_hollow = true;
        break;
      case HORIZON_PALETTE_SUNSET:
        p.pill_bg = GColorBulgarianRose;
        p.pill_urgent_bg = GColorRed;
        p.sun_arc = GColorOrange;
        p.sun_arc_past = GColorChromeYellow;
        p.sun_marker = GColorDarkCandyAppleRed;
        p.rain_line = GColorJazzberryJam;
        p.rain_fill = GColorMelon;
        p.event_block = GColorBulgarianRose;
        p.event_work = GColorWindsorTan;
        p.event_active = GColorOrange;
        p.now_cursor = GColorJazzberryJam;
        p.step_bar = GColorWindsorTan;
        break;
      case HORIZON_PALETTE_HORIZON:
      default:
        p.pill_bg = GColorOxfordBlue;
        p.sun_arc = GColorWindsorTan;
        p.sun_arc_past = GColorChromeYellow;
        p.sun_marker = GColorOrange;
        p.rain_line = GColorVividCerulean;
        p.rain_fill = GColorCeleste;
        p.event_block = GColorOxfordBlue;
        p.event_work = GColorCobaltBlue;
        p.event_active = GColorOrange;
        p.now_cursor = GColorOrange;
        p.step_bar = GColorMayGreen;
        break;
    }
  } else {
    p.bg = GColorBlack;
    p.ink = GColorWhite;
    p.muted = GColorLightGray;
    p.hairline = GColorDarkGray;
    p.sun_glow = GColorDarkGray;
    p.pill_text = GColorWhite;
    p.pill_urgent_bg = GColorRed;
    p.pill_urgent_text = GColorWhite;

    switch (palette_id) {
      case HORIZON_PALETTE_FOREST:
        p.pill_bg = GColorDarkGreen;
        p.sun_arc = GColorPastelYellow;
        p.sun_arc_past = GColorArmyGreen;
        p.sun_marker = GColorYellow;
        p.rain_line = GColorMediumAquamarine;
        p.rain_fill = GColorMidnightGreen;
        p.event_block = GColorMayGreen;
        p.event_work = GColorMediumAquamarine;
        p.event_active = GColorBrightGreen;
        p.now_cursor = GColorMalachite;
        p.step_bar = GColorSpringBud;
        break;
      case HORIZON_PALETTE_OCEAN:
        p.pill_bg = GColorCobaltBlue;
        p.pill_urgent_bg = GColorOrange;
        p.sun_arc = GColorYellow;
        p.sun_arc_past = GColorDarkGray;
        p.sun_marker = GColorChromeYellow;
        p.rain_line = GColorCyan;
        p.rain_fill = GColorOxfordBlue;
        p.event_block = GColorPictonBlue;
        p.event_work = GColorElectricBlue;
        p.event_active = GColorCyan;
        p.now_cursor = GColorVividCerulean;
        p.step_bar = GColorMediumSpringGreen;
        break;
      case HORIZON_PALETTE_SLATE:
        p.pill_bg = GColorIndigo;
        p.pill_urgent_bg = GColorFolly;
        p.sun_arc = GColorBabyBlueEyes;
        p.sun_arc_past = GColorDarkGray;
        p.sun_marker = GColorLavenderIndigo;
        p.rain_line = GColorElectricBlue;
        p.rain_fill = GColorOxfordBlue;
        p.event_block = GColorLightGray;
        p.event_work = GColorCyan;
        p.event_active = GColorLavenderIndigo;
        p.now_cursor = GColorLavenderIndigo;
        p.step_bar = GColorMediumAquamarine;
        break;
      case HORIZON_PALETTE_MONO:
        p.pill_bg = GColorWhite;
        p.pill_text = GColorBlack;
        p.pill_urgent_bg = GColorLightGray;
        p.pill_urgent_text = GColorBlack;
        p.sun_arc = GColorLightGray;
        p.sun_arc_past = GColorDarkGray;
        p.sun_marker = GColorWhite;
        p.rain_line = GColorLightGray;
        p.rain_fill = GColorDarkGray;
        p.event_block = GColorWhite;
        p.event_work = GColorWhite;
        p.event_active = GColorLightGray;
        p.now_cursor = GColorWhite;
        p.step_bar = GColorLightGray;
        p.work_hollow = true;
        break;
      case HORIZON_PALETTE_SUNSET:
        p.pill_bg = GColorImperialPurple;
        p.sun_arc = GColorChromeYellow;
        p.sun_arc_past = GColorBulgarianRose;
        p.sun_marker = GColorOrange;
        p.rain_line = GColorBrilliantRose;
        p.rain_fill = GColorImperialPurple;
        p.event_block = GColorMelon;
        p.event_work = GColorChromeYellow;
        p.event_active = GColorOrange;
        p.now_cursor = GColorOrange;
        p.step_bar = GColorChromeYellow;
        break;
      case HORIZON_PALETTE_HORIZON:
      default:
        p.pill_bg = GColorDarkGray;
        p.sun_arc = GColorChromeYellow;
        p.sun_arc_past = GColorDarkGray;
        p.sun_marker = GColorChromeYellow;
        p.rain_line = GColorVividCerulean;
        p.rain_fill = GColorOxfordBlue;
        p.event_block = GColorLightGray;
        p.event_work = GColorVividCerulean;
        p.event_active = GColorOrange;
        p.now_cursor = GColorOrange;
        p.step_bar = GColorBrightGreen;
        break;
    }
  }
#else
  (void)palette_id;
  p.work_hollow = true;
  if (!dark) {
    p.bg = GColorWhite;
    p.ink = GColorBlack;
    p.muted = GColorBlack;
    p.hairline = GColorBlack;
    p.sun_glow = GColorBlack;
    p.pill_bg = GColorBlack;
    p.pill_urgent_bg = GColorBlack;
    p.pill_text = GColorWhite;
    p.pill_urgent_text = GColorWhite;
    p.sun_arc = GColorBlack;
    p.sun_arc_past = GColorBlack;
    p.sun_marker = GColorBlack;
    p.rain_line = GColorBlack;
    p.rain_fill = GColorBlack;
    p.event_block = GColorBlack;
    p.event_work = GColorBlack;
    p.event_active = GColorBlack;
    p.now_cursor = GColorBlack;
    p.step_bar = GColorBlack;
  } else {
    p.bg = GColorBlack;
    p.ink = GColorWhite;
    p.muted = GColorWhite;
    p.hairline = GColorWhite;
    p.sun_glow = GColorWhite;
    p.pill_bg = GColorWhite;
    p.pill_urgent_bg = GColorWhite;
    p.pill_text = GColorBlack;
    p.pill_urgent_text = GColorBlack;
    p.sun_arc = GColorWhite;
    p.sun_arc_past = GColorWhite;
    p.sun_marker = GColorWhite;
    p.rain_line = GColorWhite;
    p.rain_fill = GColorWhite;
    p.event_block = GColorWhite;
    p.event_work = GColorWhite;
    p.event_active = GColorWhite;
    p.now_cursor = GColorWhite;
    p.step_bar = GColorWhite;
  }
#endif
  return p;
}

static void prv_draw_hairline(GContext *ctx, GColor color, int x0, int x1, int y) {
  graphics_context_set_stroke_color(ctx, color);
#if defined(PBL_COLOR)
  graphics_draw_line(ctx, GPoint(x0, y), GPoint(x1, y));
#else
  for (int x = x0; x <= x1; x += 2) {
    graphics_draw_pixel(ctx, GPoint(x, y));
  }
#endif
}

static void prv_format_hour_label(int hour24, char *buf, size_t len) {
  int h = ((hour24 % 24) + 24) % 24;
  if (clock_is_24h_style()) {
    snprintf(buf, len, "%02d", h);
  } else {
    int h12 = h % 12;
    if (h12 == 0) h12 = 12;
    snprintf(buf, len, "%d%c", h12, h >= 12 ? 'p' : 'a');
  }
}

static int prv_solar_y(int minute_of_day, uint16_t sunrise, uint16_t sunset,
                       int axis_y, int max_arc_h) {
  int m = ((minute_of_day % 1440) + 1440) % 1440;
  if (sunrise >= 1440 || sunset > 1440 || sunset <= sunrise ||
      m < (int)sunrise || m > (int)sunset) {
    return axis_y - 2;
  }
  int span = (int)sunset - (int)sunrise;
  int32_t angle = ((TRIG_MAX_ANGLE / 2) * (m - (int)sunrise)) / span;
  int32_t s = sin_lookup(angle);  // 0 .. TRIG_MAX_RATIO
  int dy = (int)((s * max_arc_h) / TRIG_MAX_RATIO);
  return axis_y - 4 - dy;
}

static void prv_draw_daylight_glow(GContext *ctx, const HorizonState *state,
                                   const HorizonPalette *pal,
                                   int plot_x, int plot_w, int axis_y, int max_arc_h,
                                   int win_start, int win_span, time_t today) {
#if defined(PBL_COLOR)
  uint16_t sr = state->weather.sunrise_min;
  uint16_t ss = state->weather.sunset_min;
  if (ss <= sr) return;

  graphics_context_set_stroke_color(ctx, pal->sun_glow);
  for (int dx = 4; dx < plot_w - 4; dx += 6) {
    int m = win_start + (dx * win_span) / plot_w;
    int m_mod = ((m % 1440) + 1440) % 1440;
    if (m_mod <= (int)sr + 15 || m_mod >= (int)ss - 15) continue;

    // Keep glow subtle: skip columns covered by rain wave
    if (horizon_state_precip_at_minute_for_day(state, today, m) >= 5) continue;

    int arc_y = prv_solar_y(m_mod, sr, ss, axis_y, max_arc_h);
    int px = plot_x + dx;
    for (int py = axis_y - 6; py > arc_y + 4; py -= 6) {
      graphics_draw_pixel(ctx, GPoint(px, py));
    }
  }
#else
  (void)ctx; (void)state; (void)pal;
  (void)plot_x; (void)plot_w; (void)axis_y; (void)max_arc_h;
  (void)win_start; (void)win_span; (void)today;
#endif
}

static void prv_draw_precip_wave(GContext *ctx, const HorizonState *state,
                                 const HorizonPalette *pal,
                                 int plot_x, int plot_w, int axis_y, int max_wave_h,
                                 int win_start, int win_span, time_t today) {
  graphics_context_set_stroke_color(ctx, pal->rain_fill);
  for (int dx = 0; dx < plot_w; dx++) {
    int m = win_start + (dx * win_span) / plot_w;
    uint8_t p = horizon_state_precip_at_minute_for_day(state, today, m);
    if (p < 5) continue;

    int wh = (p * max_wave_h) / 100;
    if (wh < 2) wh = 2;
    int px = plot_x + dx;
    int top_y = axis_y - wh;

#if defined(PBL_COLOR)
    graphics_draw_line(ctx, GPoint(px, top_y + 1), GPoint(px, axis_y - 1));
#else
    for (int py = top_y + 1; py < axis_y; py++) {
      bool dot = (p >= 35) ? (((px + py) & 1) == 0)
                           : (((px & 1) == 0) && ((py & 1) == 0));
      if (dot) {
        graphics_draw_pixel(ctx, GPoint(px, py));
      }
    }
#endif
  }

  graphics_context_set_stroke_color(ctx, pal->rain_line);
#if defined(PBL_COLOR)
  graphics_context_set_stroke_width(ctx, 2);
#endif
  bool has_prev = false;
  GPoint prev_pt = GPointZero;
  for (int dx = 0; dx < plot_w; dx += 2) {
    int m = win_start + (dx * win_span) / plot_w;
    uint8_t p = horizon_state_precip_at_minute_for_day(state, today, m);
    if (p < 5) {
      has_prev = false;
      continue;
    }
    int wh = (p * max_wave_h) / 100;
    if (wh < 2) wh = 2;
    GPoint pt = GPoint(plot_x + dx, axis_y - wh);
    if (has_prev) {
      graphics_draw_line(ctx, prev_pt, pt);
    } else {
      graphics_draw_pixel(ctx, pt);
    }
    prev_pt = pt;
    has_prev = true;
  }
#if defined(PBL_COLOR)
  graphics_context_set_stroke_width(ctx, 1);
#endif
}

static void prv_draw_solar_arc(GContext *ctx, const HorizonState *state,
                               const HorizonPalette *pal,
                               int plot_x, int plot_w, int axis_y, int max_arc_h,
                               int win_start, int win_span, int now_min, bool is_large) {
  uint16_t sr = state->weather.sunrise_min;
  uint16_t ss = state->weather.sunset_min;
  int step = is_large ? 6 : 5;

  for (int dx = 2; dx < plot_w - 2; dx += step) {
    int m = win_start + (dx * win_span) / plot_w;
    int m_mod = ((m % 1440) + 1440) % 1440;
    if (m_mod >= (int)sr && m_mod <= (int)ss) {
      int py = prv_solar_y(m_mod, sr, ss, axis_y, max_arc_h);
      bool is_past = (m < now_min);
#if defined(PBL_COLOR)
      graphics_context_set_fill_color(ctx, is_past ? pal->sun_arc_past : pal->sun_arc);
      graphics_fill_circle(ctx, GPoint(plot_x + dx, py), 1);
#else
      if (is_past) {
        graphics_context_set_stroke_color(ctx, pal->sun_arc_past);
        graphics_draw_pixel(ctx, GPoint(plot_x + dx, py));
      } else {
        graphics_context_set_fill_color(ctx, pal->sun_arc);
        graphics_fill_circle(ctx, GPoint(plot_x + dx, py), 1);
      }
#endif
    } else if ((dx % (step * 2)) == 2) {
      graphics_context_set_stroke_color(ctx, pal->hairline);
      graphics_draw_pixel(ctx, GPoint(plot_x + dx, axis_y - 3));
    }
  }

  for (int day_off = 0; day_off <= 1440; day_off += 1440) {
    int marks[2] = {(int)sr + day_off, (int)ss + day_off};
    for (int k = 0; k < 2; k++) {
      int t_abs = marks[k];
      if (t_abs >= win_start + 8 && t_abs <= win_start + win_span - 8) {
        int sx = plot_x + ((t_abs - win_start) * plot_w) / win_span;
        int sy = axis_y - 2;
        int r = is_large ? 3 : 2;
        graphics_context_set_fill_color(ctx, pal->bg);
        graphics_fill_circle(ctx, GPoint(sx, sy), r + 1);
        graphics_context_set_fill_color(ctx, pal->sun_marker);
        graphics_fill_circle(ctx, GPoint(sx, sy), r);
      }
    }
  }
}

// Returns lunar phase octant 0..7 (0=new, 2=first quarter, 4=full, 6=last quarter)
static int prv_moon_phase_octant(time_t now) {
  // 32-bit integer math (valid through 2068) avoids pulling 64-bit division helpers onto aplite
  const int32_t ref_new_moon = 947182440;  // 2000-01-06 18:14 UTC
  const int32_t synodic_sec = 2551443;     // 29.53059 days
  int32_t diff = (int32_t)now - ref_new_moon;
  int32_t mod = diff % synodic_sec;
  if (mod < 0) mod += synodic_sec;
  // Divide by 32 first so mod * 8 never overflows int32_t
  int32_t syn_scaled = synodic_sec / 32;
  return (int)((((mod / 32) * 8 + syn_scaled / 2) / syn_scaled) % 8);
}

static void prv_draw_cloud(GContext *ctx, int cx, int cy, GColor fill) {
  graphics_context_set_fill_color(ctx, fill);
  graphics_fill_circle(ctx, GPoint(cx - 2, cy + 1), 2);
  graphics_fill_circle(ctx, GPoint(cx + 1, cy), 3);
  graphics_fill_circle(ctx, GPoint(cx + 3, cy + 1), 2);
  graphics_fill_rect(ctx, GRect(cx - 3, cy + 1, 7, 3), 1, GCornersAll);
}

static void prv_draw_weather_icon(GContext *ctx, int cx, int cy, uint8_t wmo_code,
                                  bool is_night, const HorizonPalette *pal, time_t now) {
  if (wmo_code == 0 || (wmo_code <= 2 && is_night)) {
    if (is_night) {
      // Real astronomical moon phase glyph
      int oct = prv_moon_phase_octant(now);
      graphics_context_set_stroke_color(ctx, pal->muted);
      graphics_context_set_fill_color(ctx, pal->muted);
      if (oct == 0) {
        graphics_draw_circle(ctx, GPoint(cx, cy), 4);
      } else if (oct == 4) {
        graphics_fill_circle(ctx, GPoint(cx, cy), 4);
      } else {
        graphics_fill_circle(ctx, GPoint(cx, cy), 4);
        graphics_context_set_fill_color(ctx, pal->bg);
        int shift = (oct == 1 || oct == 7) ? 2 : ((oct == 2 || oct == 6) ? 3 : 5);
        int dir = (oct < 4) ? -1 : 1;
        graphics_fill_circle(ctx, GPoint(cx + dir * shift, cy - 1), 4);
      }
    } else {
      // Crisp daytime sun with 4 cardinal rays
      graphics_context_set_fill_color(ctx, pal->sun_marker);
      graphics_fill_circle(ctx, GPoint(cx, cy), 2);
      graphics_context_set_stroke_color(ctx, pal->sun_marker);
      graphics_draw_line(ctx, GPoint(cx, cy - 5), GPoint(cx, cy - 4));
      graphics_draw_line(ctx, GPoint(cx, cy + 4), GPoint(cx, cy + 5));
      graphics_draw_line(ctx, GPoint(cx - 5, cy), GPoint(cx - 4, cy));
      graphics_draw_line(ctx, GPoint(cx + 4, cy), GPoint(cx + 5, cy));
      graphics_draw_pixel(ctx, GPoint(cx - 3, cy - 3));
      graphics_draw_pixel(ctx, GPoint(cx + 3, cy - 3));
      graphics_draw_pixel(ctx, GPoint(cx - 3, cy + 3));
      graphics_draw_pixel(ctx, GPoint(cx + 3, cy + 3));
    }
    return;
  }

  if (wmo_code <= 2) {
    // Partly cloudy (daytime): sun peeking upper-left behind cloud
    graphics_context_set_fill_color(ctx, pal->sun_marker);
    graphics_fill_circle(ctx, GPoint(cx - 2, cy - 2), 2);
    prv_draw_cloud(ctx, cx + 1, cy + 1, pal->muted);
    return;
  }

  if (wmo_code == 3) {
    prv_draw_cloud(ctx, cx, cy, pal->muted);
    return;
  }

  if (wmo_code <= 48) {
    // Fog / mist
    graphics_context_set_stroke_color(ctx, pal->muted);
    graphics_draw_line(ctx, GPoint(cx - 4, cy - 3), GPoint(cx + 3, cy - 3));
    graphics_draw_line(ctx, GPoint(cx - 3, cy), GPoint(cx + 4, cy));
    graphics_draw_line(ctx, GPoint(cx - 4, cy + 3), GPoint(cx + 2, cy + 3));
    return;
  }

  if (wmo_code <= 67 || (wmo_code >= 80 && wmo_code <= 82)) {
    // Rain / drizzle / showers
    prv_draw_cloud(ctx, cx, cy - 2, pal->muted);
    graphics_context_set_stroke_color(ctx, pal->rain_line);
    graphics_draw_line(ctx, GPoint(cx - 2, cy + 3), GPoint(cx - 3, cy + 5));
    graphics_draw_line(ctx, GPoint(cx + 1, cy + 3), GPoint(cx, cy + 5));
    graphics_draw_line(ctx, GPoint(cx + 4, cy + 3), GPoint(cx + 3, cy + 5));
    return;
  }

  if (wmo_code <= 77 || (wmo_code >= 85 && wmo_code <= 86)) {
    // Snow
    prv_draw_cloud(ctx, cx, cy - 2, pal->muted);
    graphics_context_set_stroke_color(ctx, pal->ink);
    graphics_draw_pixel(ctx, GPoint(cx - 2, cy + 4));
    graphics_draw_pixel(ctx, GPoint(cx + 1, cy + 3));
    graphics_draw_pixel(ctx, GPoint(cx + 3, cy + 5));
    return;
  }

  // Thunderstorm
  prv_draw_cloud(ctx, cx, cy - 2, pal->muted);
  graphics_context_set_stroke_color(ctx, pal->sun_marker);
  graphics_draw_line(ctx, GPoint(cx + 1, cy + 1), GPoint(cx - 1, cy + 3));
  graphics_draw_line(ctx, GPoint(cx - 1, cy + 3), GPoint(cx + 1, cy + 3));
  graphics_draw_line(ctx, GPoint(cx + 1, cy + 3), GPoint(cx - 1, cy + 5));
}

static void prv_draw_horizon_meta(GContext *ctx, const HorizonState *state,
                                  const HorizonPalette *pal,
                                  int plot_x, int plot_w, int plot_top,
                                  int now_min, bool fresh_weather, bool show_left_badge,
                                  bool is_round, GFont label_font) {
  int meta_y = plot_top - 3;
  graphics_context_set_text_color(ctx, pal->muted);

  // Top-left corner: Today's Low-High temperature (hidden when mode badge occupies top-left)
  if (!show_left_badge && fresh_weather && state->weather.has_high_low) {
    int lo = horizon_state_convert_temp(state, state->weather.temp_low_c);
    int hi = horizon_state_convert_temp(state, state->weather.temp_high_c);
    char hl_buf[14];
    snprintf(hl_buf, sizeof(hl_buf), "%d-%d°", lo, hi);
    int lx = is_round ? (plot_x - 2) : plot_x;
    graphics_draw_text(ctx, hl_buf, label_font,
                       GRect(lx, meta_y, 52, 16),
                       GTextOverflowModeTrailingEllipsis,
                       GTextAlignmentLeft, NULL);
  }

  // Top-center: Glanceable compact daily steps (no flick/swipe needed)
#if defined(PBL_HEALTH)
  if (state->settings.show_steps && state->steps_today > 0 && plot_w >= 116) {
    char stp_buf[12];
    if (state->steps_today >= 1000) {
      int32_t tenths = (state->steps_today + 50) / 100;
      snprintf(stp_buf, sizeof(stp_buf), "%ld.%ldk",
               (long)(tenths / 10), (long)(tenths % 10));
    } else {
      snprintf(stp_buf, sizeof(stp_buf), "%ld", (long)state->steps_today);
    }
    GSize ssz = graphics_text_layout_get_content_size(
        stp_buf, label_font, GRect(0, 0, 44, 16),
        GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft);
    int total_w = 7 + ssz.w;
    int sx = plot_x + (plot_w - total_w) / 2;
    // Tiny dual-dot footstep accent marker
    graphics_context_set_fill_color(ctx, pal->step_bar);
    graphics_fill_rect(ctx, GRect(sx, plot_top + 4, 2, 3), 0, GCornerNone);
    graphics_fill_rect(ctx, GRect(sx + 3, plot_top + 6, 2, 3), 0, GCornerNone);
    graphics_context_set_text_color(ctx, pal->muted);
    graphics_draw_text(ctx, stp_buf, label_font,
                       GRect(sx + 7, meta_y, 40, 16),
                       GTextOverflowModeTrailingEllipsis,
                       GTextAlignmentLeft, NULL);
  }
#endif

  // Top-right corner: Next sunrise or sunset time with tiny crisp vector horizon glyph
  if (state->weather.sunset_min > state->weather.sunrise_min) {
    bool show_sunset = (now_min >= (int)state->weather.sunrise_min &&
                        now_min < (int)state->weather.sunset_min);
    int target_min = show_sunset ? (int)state->weather.sunset_min
                                 : (int)state->weather.sunrise_min;
    char sbuf[8];
    horizon_state_format_clock_min(target_min, sbuf, sizeof(sbuf));

    int rx_right = is_round ? (plot_x + plot_w + 2) : (plot_x + plot_w);
    GSize sz = graphics_text_layout_get_content_size(
        sbuf, label_font, GRect(0, 0, 48, 16),
        GTextOverflowModeTrailingEllipsis, GTextAlignmentRight);
    graphics_context_set_text_color(ctx, pal->muted);
    graphics_draw_text(ctx, sbuf, label_font,
                       GRect(rx_right - 48, meta_y, 48, 16),
                       GTextOverflowModeTrailingEllipsis,
                       GTextAlignmentRight, NULL);

    // Draw tiny 7px vector sun-horizon glyph vertically centered with the solar time
    int gx = rx_right - sz.w - 7;
    int gy = plot_top + 6;
    if (gx > plot_x + 48) {
      graphics_context_set_stroke_color(ctx, pal->sun_marker);
      graphics_draw_line(ctx, GPoint(gx - 3, gy), GPoint(gx + 3, gy));
      graphics_context_set_fill_color(ctx, pal->sun_marker);
      graphics_fill_circle(ctx, GPoint(gx, gy - 2), 1);
      graphics_context_set_stroke_color(ctx, pal->muted);
      graphics_draw_pixel(ctx, GPoint(gx, show_sunset ? (gy + 2) : (gy - 4)));
    }
  }
}

static void prv_draw_event_blocks(GContext *ctx, const HorizonState *state,
                                  const HorizonPalette *pal,
                                  int plot_x, int plot_w, int axis_y, int block_h,
                                  int win_start, int win_span, int now_min, time_t today) {
  if (!horizon_state_events_valid_for_day(state, today)) {
    return;
  }

  int win_end = win_start + win_span;
  uint16_t radius = (uint16_t)(block_h >= 7 ? 3 : 2);
  // Track end x-coordinate of up to 3 stacked lanes so overlapping/double-booked events never hide each other
  int lane_end_x[3] = {-1000, -1000, -1000};

  for (uint8_t i = 0; i < state->events.count; i++) {
    const HorizonEvent *ev = &state->events.items[i];
    if (horizon_event_is_allday(ev)) continue;

    int s = (int)ev->start_min;
    int e = (int)ev->end_min;
    if (e <= win_start || s >= win_end) continue;

    bool is_active = (now_min >= (int)ev->start_min && now_min < (int)ev->end_min);
    bool is_imminent = (!is_active && (int)ev->start_min > now_min &&
                        ((int)ev->start_min - now_min) <= 15);
    bool is_work = (horizon_event_cal_idx(ev) > 0);

    if (s < win_start) s = win_start;
    if (e > win_end) e = win_end;

    int x0 = plot_x + ((s - win_start) * plot_w) / win_span;
    int x1 = plot_x + ((e - win_start) * plot_w) / win_span;
    int w = x1 - x0;
    if (w < 5) w = 5;
    if (x0 + w > plot_x + plot_w) {
      x0 = plot_x + plot_w - w;
    }

    // Prefer lane 0 for Personal (cal 0), lane 1 for Work (cal 1+); auto-bump to free lane on overlap
    int pref = is_work ? 1 : 0;
    int lane = pref;
    if (lane_end_x[pref] + 2 > x0) {
      lane = -1;
      for (int l = 0; l < 3; l++) {
        if (lane_end_x[l] + 2 <= x0) {
          lane = l;
          break;
        }
      }
      if (lane == -1) {
        // All 3 lanes busy simultaneously: pick the one finishing earliest
        lane = 0;
        for (int l = 1; l < 3; l++) {
          if (lane_end_x[l] < lane_end_x[lane]) lane = l;
        }
      }
    }
    lane_end_x[lane] = x0 + w;

    int block_y = axis_y - block_h - 2 - lane * (block_h + 2);

    // Crisp 1px background halo so bars separate cleanly over rain wave & sky glow
    graphics_context_set_fill_color(ctx, pal->bg);
    graphics_fill_rect(ctx, GRect(x0 - 1, block_y - 1, w + 2, block_h + 2),
                       radius + 1, GCornersAll);

    if (is_active || is_imminent) {
      graphics_context_set_fill_color(ctx, pal->event_active);
      graphics_fill_rect(ctx, GRect(x0, block_y, w, block_h), radius, GCornersAll);
    } else if (is_work && pal->work_hollow) {
      graphics_context_set_fill_color(ctx, pal->event_work);
      graphics_fill_rect(ctx, GRect(x0, block_y, w, block_h), radius, GCornersAll);
      if (w >= 4 && block_h >= 4) {
        graphics_context_set_fill_color(ctx, pal->bg);
        graphics_fill_rect(ctx, GRect(x0 + 1, block_y + 1, w - 2, block_h - 2),
                           radius > 0 ? radius - 1 : 0, GCornersAll);
      }
    } else {
      graphics_context_set_fill_color(ctx, is_work ? pal->event_work : pal->event_block);
      graphics_fill_rect(ctx, GRect(x0, block_y, w, block_h), radius, GCornersAll);
    }
  }
}

static void prv_draw_now_cursor(GContext *ctx, const HorizonState *state,
                                const HorizonPalette *pal,
                                int plot_x, int plot_w, int plot_top, int axis_y, int max_arc_h,
                                int win_start, int win_span, int now_min, bool is_large) {
  if (now_min < win_start || now_min > win_start + win_span) return;

  int nx = plot_x + ((now_min - win_start) * plot_w) / win_span;
  uint16_t sr = state->weather.sunrise_min;
  uint16_t ss = state->weather.sunset_min;
  int m_mod = ((now_min % 1440) + 1440) % 1440;
  bool is_day = (ss > sr && m_mod >= (int)sr && m_mod <= (int)ss);

  int top_y;
  if (is_day) {
    top_y = prv_solar_y(m_mod, sr, ss, axis_y, max_arc_h);
    int min_day_y = axis_y - (is_large ? 14 : 11);
    if (top_y > min_day_y) top_y = min_day_y;
  } else {
    top_y = axis_y - (is_large ? 18 : 14);
  }
  if (top_y < plot_top + 5) top_y = plot_top + 5;

  graphics_context_set_stroke_color(ctx, pal->bg);
  graphics_draw_line(ctx, GPoint(nx - 2, top_y + 2), GPoint(nx - 2, axis_y - 1));
  graphics_draw_line(ctx, GPoint(nx + 2, top_y + 2), GPoint(nx + 2, axis_y - 1));

  graphics_context_set_fill_color(ctx, pal->now_cursor);
  graphics_fill_rect(ctx, GRect(nx - 1, top_y, 2, axis_y - top_y + 1), 0, GCornerNone);

  int head_r = is_large ? 4 : 3;
  graphics_context_set_fill_color(ctx, pal->bg);
  graphics_fill_circle(ctx, GPoint(nx, top_y), head_r + 1);
  graphics_context_set_fill_color(ctx, pal->now_cursor);
  graphics_fill_circle(ctx, GPoint(nx, top_y), head_r);
}

static void prv_draw_axis_and_labels(GContext *ctx, const HorizonPalette *pal,
                                     int plot_x, int plot_w, int axis_y,
                                     int win_start, int win_span, int label_step_hrs,
                                     GFont label_font, bool is_round) {
  graphics_context_set_stroke_color(ctx, pal->hairline);
  graphics_draw_line(ctx, GPoint(plot_x, axis_y), GPoint(plot_x + plot_w - 1, axis_y));

  graphics_context_set_text_color(ctx, pal->muted);

  int start_hr = (win_start + 59) / 60;
  int end_hr = (win_start + win_span) / 60;
  int label_pad_l = is_round ? 12 : 8;
  int label_pad_r = is_round ? 14 : 10;

  for (int h = start_hr; h <= end_hr; h++) {
    int m = h * 60;
    int tx = plot_x + ((m - win_start) * plot_w) / win_span;
    if (tx < plot_x || tx >= plot_x + plot_w) continue;

    bool major = (h % label_step_hrs) == 0;
    bool show_lbl = major && tx >= plot_x + label_pad_l && tx <= plot_x + plot_w - label_pad_r;
    int tick_h = show_lbl ? 4 : 2;
    graphics_context_set_stroke_color(ctx, show_lbl ? pal->muted : pal->hairline);
    graphics_draw_line(ctx, GPoint(tx, axis_y), GPoint(tx, axis_y + tick_h));

    if (show_lbl) {
      char lbl[6];
      prv_format_hour_label(h, lbl, sizeof(lbl));
      graphics_draw_text(ctx, lbl, label_font,
                         GRect(tx - 16, axis_y + 3, 32, 16),
                         GTextOverflowModeTrailingEllipsis,
                         GTextAlignmentCenter, NULL);
    }
  }
}

static void prv_draw_agenda_ribbon(GContext *ctx, const HorizonState *state,
                                   const HorizonPalette *pal,
                                   int plot_x, int plot_w, int plot_top, int bottom_y,
                                   int now_min, bool is_large, bool is_round, time_t today) {
  int max_rows = (is_large && !is_round) ? 4 : 3;
  int row_h = is_large ? 22 : (is_round ? 17 : 20);
  GFont row_font = fonts_get_system_font(is_large ? FONT_KEY_GOTHIC_18 : FONT_KEY_GOTHIC_14);
  GFont time_font = fonts_get_system_font(is_large ? FONT_KEY_GOTHIC_14_BOLD : FONT_KEY_GOTHIC_14);

  int idxs[4];
  int shown = 0;

  if (horizon_state_events_valid_for_day(state, today)) {
    // Pass 1: upcoming or in-progress timed events
    for (uint8_t i = 0; i < state->events.count && shown < max_rows; i++) {
      const HorizonEvent *ev = &state->events.items[i];
      if (!horizon_event_is_allday(ev) && (int)ev->end_min > now_min) {
        idxs[shown++] = i;
      }
    }
    // Pass 2: today's all-day events
    for (uint8_t i = 0; i < state->events.count && shown < max_rows; i++) {
      const HorizonEvent *ev = &state->events.items[i];
      if (horizon_event_is_allday(ev)) {
        idxs[shown++] = i;
      }
    }
  }

  if (shown == 0) {
    graphics_context_set_text_color(ctx, pal->muted);
    int cy = plot_top + (bottom_y - plot_top - 20) / 2;
    graphics_draw_text(ctx, "Clear schedule ahead", row_font,
                       GRect(plot_x, cy, plot_w, 22),
                       GTextOverflowModeTrailingEllipsis,
                       GTextAlignmentCenter, NULL);
    return;
  }

  int total_h = shown * row_h;
  int start_y = plot_top + ((bottom_y - plot_top) - total_h) / 2;
  if (start_y < plot_top) start_y = plot_top;

  int time_col_w = is_large ? 48 : 38;

  for (int r = 0; r < shown; r++) {
    const HorizonEvent *ev = &state->events.items[idxs[r]];
    int ry = start_y + r * row_h;

    // Progressive horizontal inset on round screens so lower rows follow the circle
    int extra_inset = (is_round && r >= 2) ? (is_large ? 10 : 8) : 0;
    int rx = plot_x + extra_inset;
    int rw = plot_w - extra_inset * 2;

    if (r > 0) {
      prv_draw_hairline(ctx, pal->hairline, rx, rx + rw - 1, ry);
    }

    bool all_day = horizon_event_is_allday(ev);
    bool is_work = (horizon_event_cal_idx(ev) > 0);
    bool is_now = (!all_day && now_min >= (int)ev->start_min && now_min < (int)ev->end_min);

    // Calendar marker dot/ring/square
    int dot_x = rx + 4;
    int dot_y = ry + row_h / 2;
    if (all_day) {
      graphics_context_set_fill_color(ctx, pal->sun_marker);
      graphics_fill_rect(ctx, GRect(dot_x - 2, dot_y - 2, 5, 5), 1, GCornersAll);
    } else if (is_now) {
      graphics_context_set_fill_color(ctx, pal->now_cursor);
      graphics_fill_circle(ctx, GPoint(dot_x, dot_y), 3);
    } else if (is_work && pal->work_hollow) {
      graphics_context_set_stroke_color(ctx, pal->event_work);
      graphics_draw_circle(ctx, GPoint(dot_x, dot_y), 3);
    } else {
      graphics_context_set_fill_color(ctx, is_work ? pal->event_work : pal->event_block);
      graphics_fill_circle(ctx, GPoint(dot_x, dot_y), 3);
    }

    // Time column
    char tbuf[8];
    if (all_day) {
      snprintf(tbuf, sizeof(tbuf), "ALL");
    } else if (is_now) {
      snprintf(tbuf, sizeof(tbuf), "NOW");
    } else {
      horizon_state_format_clock_min((int)ev->start_min, tbuf, sizeof(tbuf));
    }

    int text_y = ry + (is_large ? 0 : 1);
    int time_y = ry + (is_large ? 2 : 1);
    graphics_context_set_text_color(ctx, is_now ? pal->now_cursor : pal->muted);
    graphics_draw_text(ctx, tbuf, time_font,
                       GRect(rx + 10, time_y, time_col_w, row_h),
                       GTextOverflowModeTrailingEllipsis,
                       GTextAlignmentLeft, NULL);

    // Event title
    int title_x = rx + 10 + time_col_w + 2;
    int title_w = (rx + rw) - title_x;
    if (title_w > 12) {
      graphics_context_set_text_color(ctx, pal->ink);
      graphics_draw_text(ctx, ev->title, row_font,
                         GRect(title_x, text_y, title_w, row_h),
                         GTextOverflowModeTrailingEllipsis,
                         GTextAlignmentLeft, NULL);
    }
  }
}

static void prv_draw_step_pace_ribbon(GContext *ctx, const HorizonState *state,
                                      const HorizonPalette *pal,
                                      int plot_x, int plot_w, int plot_top, int axis_y,
                                      int cur_hour, GFont label_font, bool is_round) {
  int max_h = (axis_y - plot_top) - 6;
  uint16_t peak = state->max_hourly_steps;
  if (peak < 200) peak = 200;

  graphics_context_set_stroke_color(ctx, pal->hairline);
  graphics_draw_line(ctx, GPoint(plot_x, axis_y), GPoint(plot_x + plot_w - 1, axis_y));

  int bar_step = plot_w / 24;
  if (bar_step < 4) bar_step = 4;
  int used_w = bar_step * 24;
  int ox = plot_x + (plot_w - used_w) / 2;

  for (int h = 0; h < 24; h++) {
    int bx = ox + h * bar_step;
    int bw = bar_step - 2;
    if (bw < 2) bw = 2;

    uint16_t v = state->hourly_steps[h];
    int bh = (int)(((int32_t)v * max_h) / peak);
    if (v > 0 && bh < 3) bh = 3;

    if (bh > 0) {
      graphics_context_set_fill_color(ctx, (h == cur_hour) ? pal->now_cursor : pal->step_bar);
      graphics_fill_rect(ctx, GRect(bx, axis_y - bh, bw, bh), 2, GCornerTopLeft | GCornerTopRight);
    } else if (h <= cur_hour) {
      graphics_context_set_fill_color(ctx, pal->hairline);
      graphics_fill_circle(ctx, GPoint(bx + bw / 2, axis_y - 2), 1);
    }
  }

  graphics_context_set_text_color(ctx, pal->muted);
  graphics_context_set_stroke_color(ctx, pal->muted);
  int marks[4] = {0, 6, 12, 18};
  for (int i = 0; i < 4; i++) {
    int h = marks[i];
    // Skip far-left 00 label on round bezels so it never clips against the circular edge
    if (is_round && h == 0) continue;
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

#if defined(PBL_COLOR)
  graphics_context_set_antialiased(ctx, true);
#endif

  time_t now = time(NULL);
  struct tm *t_ptr = localtime(&now);
  if (!t_ptr) return;
  // Copy by value so subsequent time_start_of_today() calls can never clobber the static tm buffer
  struct tm now_tm = *t_ptr;
  time_t today = time_start_of_today();
  int now_min = now_tm.tm_hour * 60 + now_tm.tm_min;

  bool is_round = PBL_IF_ROUND_ELSE(true, false);
  bool is_large = (full_bounds.size.w >= 200);
  bool quick_view = (bounds.size.h < full_bounds.size.h - 24);
  bool dark = horizon_state_is_dark(state, now_min);
  bool fresh_weather = horizon_state_has_fresh_weather(state, now);
  HorizonPalette pal = prv_get_palette(state->settings.palette, dark);

  graphics_context_set_fill_color(ctx, pal.bg);
  graphics_fill_rect(ctx, full_bounds, 0, GCornerNone);

  GFont meta_font = fonts_get_system_font(is_large ? FONT_KEY_GOTHIC_18 : FONT_KEY_GOTHIC_14);
  GFont pill_font = fonts_get_system_font(is_large ? FONT_KEY_GOTHIC_18_BOLD : FONT_KEY_GOTHIC_14_BOLD);
  GFont label_font = fonts_get_system_font(FONT_KEY_GOTHIC_14);

  GFont time_font;
  int time_y_adj = 0;
  if (state->settings.clock_style == HORIZON_CLOCK_THIN) {
    time_font = fonts_get_system_font(FONT_KEY_BITHAM_42_LIGHT);
    time_y_adj = is_large ? 4 : 0;
  } else if (state->settings.clock_style == HORIZON_CLOCK_CLASSIC) {
    time_font = fonts_get_system_font(FONT_KEY_LECO_42_NUMBERS);
    time_y_adj = is_large ? 5 : 2;
  } else {
    time_font = fonts_get_system_font(
        is_large ? FONT_KEY_ROBOTO_BOLD_SUBSET_49 : FONT_KEY_BITHAM_42_MEDIUM_NUMBERS);
  }

  // ---------------------------------------------------------------------------
  // 1. TOP TELEMETRY BAR (date + vector weather/moon icon + temp + battery)
  // ---------------------------------------------------------------------------
  bool is_night = (state->weather.sunset_min > state->weather.sunrise_min) &&
                  (now_min < (int)state->weather.sunrise_min ||
                   now_min >= (int)state->weather.sunset_min);

  char date_buf[16];
  strftime(date_buf, sizeof(date_buf), "%a %b %d", &now_tm);

  char temp_buf[10];
  const char *unit = state->settings.use_celsius ? "C" : "F";
  if (fresh_weather) {
    int disp_temp = horizon_state_display_temp(state);
    if (is_round || !is_large) {
      snprintf(temp_buf, sizeof(temp_buf), "%d°", disp_temp);
    } else {
      snprintf(temp_buf, sizeof(temp_buf), "%d°%s", disp_temp, unit);
    }
  } else {
    snprintf(temp_buf, sizeof(temp_buf), "--°");
  }

  const char *chg = state->battery.is_charging ? "+" : "";
  char right_buf[22];
  snprintf(right_buf, sizeof(right_buf), "%s · %d%%%s",
           temp_buf, (int)state->battery.charge_percent, chg);

  int top_y = is_round ? (is_large ? 22 : 12) : (is_large ? 6 : 2);
  int meta_h = is_large ? 22 : 17;
  int divider_y = top_y + meta_h + 3;

  graphics_context_set_text_color(ctx, pal.muted);
  if (is_round) {
    char round_date[12];
    strftime(round_date, sizeof(round_date), "%b %d", &now_tm);
    char round_top[44];
    snprintf(round_top, sizeof(round_top), "%s · %s · %d%%%s",
             round_date, temp_buf, (int)state->battery.charge_percent, chg);
    int inset = is_large ? 36 : 22;
    GSize rsz = graphics_text_layout_get_content_size(
        round_top, meta_font, GRect(0, 0, bounds.size.w - inset * 2, meta_h),
        GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter);
    int text_off = fresh_weather ? 6 : 0;
    graphics_draw_text(ctx, round_top, meta_font,
                       GRect(inset + text_off, top_y, bounds.size.w - inset * 2 - text_off, meta_h),
                       GTextOverflowModeTrailingEllipsis,
                       GTextAlignmentCenter, NULL);
    if (fresh_weather) {
      int icon_x = (bounds.size.w - rsz.w) / 2 - 4;
      int icon_y = top_y + (is_large ? 12 : 9);
      prv_draw_weather_icon(ctx, icon_x, icon_y, state->weather.weather_code, is_night, &pal, now);
    }
    int line_inset = is_large ? 44 : 30;
    prv_draw_hairline(ctx, pal.hairline, line_inset, bounds.size.w - line_inset, divider_y);
  } else {
    int pad_x = is_large ? 10 : 7;
    graphics_draw_text(ctx, date_buf, meta_font,
                       GRect(pad_x, top_y, bounds.size.w / 2 + 10, meta_h),
                       GTextOverflowModeTrailingEllipsis,
                       GTextAlignmentLeft, NULL);
    graphics_draw_text(ctx, right_buf, meta_font,
                       GRect(bounds.size.w / 2 - 14, top_y, bounds.size.w / 2 + 14 - pad_x, meta_h),
                       GTextOverflowModeTrailingEllipsis,
                       GTextAlignmentRight, NULL);
    if (fresh_weather) {
      GSize rsz = graphics_text_layout_get_content_size(
          right_buf, meta_font, GRect(0, 0, bounds.size.w / 2 + 10, meta_h),
          GTextOverflowModeTrailingEllipsis, GTextAlignmentRight);
      int icon_x = bounds.size.w - pad_x - rsz.w - 8;
      int icon_y = top_y + (is_large ? 12 : 9);
      if (icon_x > pad_x + (is_large ? 76 : 60)) {
        prv_draw_weather_icon(ctx, icon_x, icon_y, state->weather.weather_code, is_night, &pal, now);
      }
    }
    prv_draw_hairline(ctx, pal.hairline, pad_x, bounds.size.w - 1 - pad_x, divider_y);
  }

  // ---------------------------------------------------------------------------
  // 2. PRIMARY TIME + CAPSULE SMART PILL
  // ---------------------------------------------------------------------------
  char time_buf[8];
  strftime(time_buf, sizeof(time_buf), clock_is_24h_style() ? "%H:%M" : "%I:%M", &now_tm);
  const char *time_str = time_buf;
  if (!clock_is_24h_style() && time_buf[0] == '0') {
    time_str = time_buf + 1;
  }

  int time_y;
  int pill_y;
  int pill_h = is_large ? 22 : 18;
  int time_box_h = is_large ? 58 : 50;

  if (quick_view) {
    int avail_top = divider_y + 2;
    int avail_h = bounds.size.h - avail_top;
    int block_h = (is_large ? 54 : 44) + 8 + pill_h;
    time_y = avail_top + (avail_h - block_h) / 2 - (is_large ? 8 : 6) + time_y_adj;
    if (time_y < divider_y - 3) time_y = divider_y - 3;
    pill_y = time_y - time_y_adj + (is_large ? 56 : 49);
  } else {
    time_y = divider_y - 1 + time_y_adj;
    pill_y = divider_y + (is_large ? 58 : 45);
  }

  graphics_context_set_text_color(ctx, pal.ink);
  graphics_draw_text(ctx, time_str, time_font,
                     GRect(0, time_y, bounds.size.w, time_box_h),
                     GTextOverflowModeTrailingEllipsis,
                     GTextAlignmentCenter, NULL);

  // Full-capsule contextual smart pill
  char pill_buf[32];
  bool urgent = false;
  horizon_state_format_pill(state, &now_tm, pill_buf, sizeof(pill_buf), &urgent);

  int max_pill_w = bounds.size.w - (is_round ? (is_large ? 52 : 34) : 14);
  GSize text_sz = graphics_text_layout_get_content_size(
      pill_buf, pill_font, GRect(0, 0, max_pill_w - 16, pill_h + 4),
      GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter);
  int pill_w = text_sz.w + 18;
  if (pill_w > max_pill_w) pill_w = max_pill_w;
  if (pill_w < 64) pill_w = 64;
  int pill_x = (bounds.size.w - pill_w) / 2;
  uint16_t pill_radius = (uint16_t)(pill_h / 2);

  graphics_context_set_fill_color(ctx, urgent ? pal.pill_urgent_bg : pal.pill_bg);
  graphics_fill_rect(ctx, GRect(pill_x, pill_y, pill_w, pill_h), pill_radius, GCornersAll);

  graphics_context_set_text_color(ctx, urgent ? pal.pill_urgent_text : pal.pill_text);
  int pill_text_y = pill_y + (is_large ? -2 : -1);
  graphics_draw_text(ctx, pill_buf, pill_font,
                     GRect(pill_x + 6, pill_text_y, pill_w - 12, pill_h + 2),
                     GTextOverflowModeTrailingEllipsis,
                     GTextAlignmentCenter, NULL);

  if (quick_view) {
    return;
  }

  // ---------------------------------------------------------------------------
  // 3. LOWER RIBBON (HORIZON TIMELINE, AGENDA LIST, OR STEP PACE)
  // ---------------------------------------------------------------------------
  int ribbon_inset_x = is_round ? (is_large ? 40 : 28) : (is_large ? 10 : 6);
  int plot_x = ribbon_inset_x;
  int plot_w = bounds.size.w - ribbon_inset_x * 2;
  int plot_top = pill_y + pill_h + (is_large ? 10 : 5);
  int bottom_margin = is_round ? (is_large ? 46 : 36) : (is_large ? 22 : 19);
  int axis_y = bounds.size.h - bottom_margin;
  int plot_h = axis_y - plot_top;
  if (plot_w <= 0 || plot_h < 22) return;

  bool draw_agenda = (state->mode == HORIZON_MODE_AGENDA);
#if defined(PBL_HEALTH)
  bool draw_steps = (state->mode == HORIZON_MODE_THIRD);
#else
  bool draw_steps = false;
#endif
  bool show_left_badge = (!draw_agenda && !draw_steps &&
      (state->mode != (HorizonMode)state->settings.default_mode || state->show_mode_badge));

  if (draw_agenda) {
    int agenda_bottom = bounds.size.h - (is_round ? (is_large ? 32 : 20) : 6);
    prv_draw_agenda_ribbon(ctx, state, &pal, plot_x, plot_w, plot_top, agenda_bottom,
                           now_min, is_large, is_round, today);
  } else if (draw_steps) {
    prv_draw_step_pace_ribbon(ctx, state, &pal, plot_x, plot_w, plot_top, axis_y,
                              now_tm.tm_hour, label_font, is_round);
  } else {
    int meta_headroom = is_large ? 18 : 15;
    int arc_top = plot_top + meta_headroom;
    int max_arc_h = axis_y - arc_top - 6;
    if (max_arc_h < 18) max_arc_h = 18;
    int max_wave_h = (max_arc_h * 4) / 5;
    int block_h = is_large ? 7 : 5;

    int win_start = 0;
    int win_span = 12 * 60;
    int label_step_hrs = 3;

    if (state->mode == HORIZON_MODE_12H) {
      int start_h = now_tm.tm_hour - 2;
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
      int start_h = now_tm.tm_hour;
      win_start = start_h * 60;
      win_span = 6 * 60;
      label_step_hrs = 2;
    }

    prv_draw_daylight_glow(ctx, state, &pal, plot_x, plot_w, axis_y, max_arc_h,
                           win_start, win_span, today);
    prv_draw_precip_wave(ctx, state, &pal, plot_x, plot_w, axis_y, max_wave_h,
                         win_start, win_span, today);
    prv_draw_solar_arc(ctx, state, &pal, plot_x, plot_w, axis_y, max_arc_h,
                       win_start, win_span, now_min, is_large);
    prv_draw_horizon_meta(ctx, state, &pal, plot_x, plot_w, plot_top,
                          now_min, fresh_weather, show_left_badge, is_round, label_font);
    prv_draw_event_blocks(ctx, state, &pal, plot_x, plot_w, axis_y, block_h,
                          win_start, win_span, now_min, today);
    prv_draw_now_cursor(ctx, state, &pal, plot_x, plot_w, arc_top, axis_y, max_arc_h,
                        win_start, win_span, now_min, is_large);
    prv_draw_axis_and_labels(ctx, &pal, plot_x, plot_w, axis_y,
                             win_start, win_span, label_step_hrs, label_font, is_round);
  }

  // Clean uppercase mode capsule (hidden in Agenda mode since pill displays "Agenda · ...")
  if (show_left_badge) {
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
    int tag_w = is_large ? 34 : 28;
    int tag_h = is_large ? 16 : 14;
    int tag_x = plot_x;
    int tag_y = plot_top;
    graphics_context_set_fill_color(ctx, pal.muted);
    graphics_fill_rect(ctx, GRect(tag_x, tag_y, tag_w, tag_h), tag_h / 2, GCornersAll);
    graphics_context_set_text_color(ctx, pal.bg);
    graphics_draw_text(ctx, tag, fonts_get_system_font(FONT_KEY_GOTHIC_14),
                       GRect(tag_x, tag_y - 2, tag_w, 16),
                       GTextOverflowModeTrailingEllipsis,
                       GTextAlignmentCenter, NULL);
  }
}
