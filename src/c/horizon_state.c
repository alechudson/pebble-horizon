#include "horizon_state.h"

#include <stdio.h>
#include <string.h>

#define STATE_SCHEMA_VERSION 6
#define WEATHER_STALE_SECONDS (6 * 3600)

_Static_assert(sizeof(HorizonSettings) <= PERSIST_DATA_MAX_LENGTH, "HorizonSettings exceeds persist limit");
_Static_assert(sizeof(HorizonWeather) <= PERSIST_DATA_MAX_LENGTH, "HorizonWeather exceeds persist limit");
_Static_assert(sizeof(HorizonEvents) <= PERSIST_DATA_MAX_LENGTH, "HorizonEvents exceeds persist limit");

static void prv_set_default_settings(HorizonSettings *s) {
  s->version = STATE_SCHEMA_VERSION;
  s->theme = HORIZON_THEME_AUTO_QT;
  s->palette = HORIZON_PALETTE_HORIZON;
  s->clock_style = HORIZON_CLOCK_MODERN;
  s->default_mode = HORIZON_MODE_12H;
  s->auto_revert = true;
  s->touch_enabled = true;
  s->show_steps = true;
  s->hourly_chime = false;
  s->use_celsius = false;
  s->flick_enabled = true;
  s->bt_vibe = true;
  s->demo_events = false;
}

static void prv_set_default_weather(HorizonWeather *w) {
  memset(w, 0, sizeof(*w));
  w->version = STATE_SCHEMA_VERSION;
  w->temp_c = 0;
  w->temp_high_c = 0;
  w->temp_low_c = 0;
  w->has_high_low = false;
  w->weather_code = 1;
  w->has_weather = false;
  w->sunrise_min = 7 * 60 + 0;
  w->sunset_min = 18 * 60 + 0;
  w->updated_at = 0;
  w->day_start = 0;
}

static void prv_set_default_events(HorizonEvents *e) {
  memset(e, 0, sizeof(*e));
  e->version = STATE_SCHEMA_VERSION;
  e->count = 0;
  e->is_demo = false;
  e->day_start = 0;
}

bool horizon_state_has_fresh_weather(const HorizonState *state, time_t now) {
  if (!state->weather.has_weather || state->weather.updated_at <= 0) {
    return false;
  }
  time_t age = now - state->weather.updated_at;
  if (age < -3600 || age > WEATHER_STALE_SECONDS) {
    return false;
  }
  return true;
}

bool horizon_state_events_valid_for_day(const HorizonState *state, time_t today) {
  if (state->events.count == 0) {
    return false;
  }
  if (state->events.is_demo) {
    return state->settings.demo_events;
  }
  return state->events.day_start == today;
}

bool horizon_state_events_valid_today(const HorizonState *state) {
  return horizon_state_events_valid_for_day(state, time_start_of_today());
}

void horizon_state_apply_demo_preview(HorizonState *state, int now_min) {
  if (!state->settings.demo_events) {
    if (state->events.is_demo) {
      prv_set_default_events(&state->events);
    }
    return;
  }

  // Only populate sample rain wave if no real weather is cached
  if (!state->weather.has_weather) {
    memset(state->weather.precip, 0, sizeof(state->weather.precip));
    state->weather.day_start = time_start_of_today();
    int peak_hour = ((now_min / 60) + 4) % 24;
    if (peak_hour < 2) {
      peak_hour = 18;
    }
    int offsets[5] = {-2, -1, 0, 1, 2};
    uint8_t vals[5] = {15, 42, 68, 36, 12};
    for (int i = 0; i < 5; i++) {
      int h = peak_hour + offsets[i];
      if (h >= 0 && h < HORIZON_PRECIP_HOURS) {
        state->weather.precip[h] = vals[i];
      }
    }
  }

  // Populate dual-calendar sample schedule only when no real events exist for today
  if (!horizon_state_events_valid_today(state) || state->events.is_demo) {
    int base = (now_min / 15) * 15;
    state->events.version = STATE_SCHEMA_VERSION;
    state->events.count = 4;
    state->events.is_demo = true;
    state->events.day_start = time_start_of_today();

    // Work calendar (cal 1)
    state->events.items[0].start_min = (uint16_t)(base + 15);
    state->events.items[0].end_min = (uint16_t)(base + 75);
    state->events.items[0].meta = 1;
    snprintf(state->events.items[0].title, HORIZON_EVENT_TITLE_LEN, "Standup");

    // Personal calendar (cal 0)
    state->events.items[1].start_min = (uint16_t)(base + 120);
    state->events.items[1].end_min = (uint16_t)(base + 180);
    state->events.items[1].meta = 0;
    snprintf(state->events.items[1].title, HORIZON_EVENT_TITLE_LEN, "Lunch w/ Sam");

    // Work calendar (cal 1)
    state->events.items[2].start_min = (uint16_t)(base + 210);
    state->events.items[2].end_min = (uint16_t)(base + 285);
    state->events.items[2].meta = 1;
    snprintf(state->events.items[2].title, HORIZON_EVENT_TITLE_LEN, "Design Review");

    // All-day event (cal 0)
    state->events.items[3].start_min = 0;
    state->events.items[3].end_min = 1440;
    state->events.items[3].meta = HORIZON_EVENT_FLAG_ALLDAY | 0;
    snprintf(state->events.items[3].title, HORIZON_EVENT_TITLE_LEN, "Release Day");
  }
}

void horizon_state_init(HorizonState *state) {
  memset(state, 0, sizeof(*state));
  prv_set_default_settings(&state->settings);
  prv_set_default_weather(&state->weather);
  prv_set_default_events(&state->events);

  if (persist_exists(PERSIST_KEY_SETTINGS)) {
    HorizonSettings loaded;
    if (persist_read_data(PERSIST_KEY_SETTINGS, &loaded, sizeof(loaded)) == (int)sizeof(loaded) &&
        loaded.version == STATE_SCHEMA_VERSION) {
      state->settings = loaded;
    }
  }

  if (persist_exists(PERSIST_KEY_WEATHER)) {
    HorizonWeather loaded;
    if (persist_read_data(PERSIST_KEY_WEATHER, &loaded, sizeof(loaded)) == (int)sizeof(loaded) &&
        loaded.version == STATE_SCHEMA_VERSION) {
      if (loaded.sunrise_min >= 1440 || loaded.sunset_min >= 1440 ||
          loaded.sunset_min <= loaded.sunrise_min) {
        loaded.sunrise_min = 7 * 60;
        loaded.sunset_min = 18 * 60;
      }
      for (int i = 0; i < HORIZON_PRECIP_HOURS; i++) {
        if (loaded.precip[i] > 100) {
          loaded.precip[i] = 100;
        }
      }
      state->weather = loaded;
    }
  }

  if (persist_exists(PERSIST_KEY_EVENTS)) {
    HorizonEvents loaded;
    if (persist_read_data(PERSIST_KEY_EVENTS, &loaded, sizeof(loaded)) == (int)sizeof(loaded) &&
        loaded.version == STATE_SCHEMA_VERSION &&
        loaded.count <= HORIZON_MAX_EVENTS &&
        !loaded.is_demo &&
        loaded.day_start == time_start_of_today()) {
      for (uint8_t i = 0; i < loaded.count; i++) {
        loaded.items[i].title[HORIZON_EVENT_TITLE_LEN - 1] = '\0';
      }
      state->events = loaded;
    }
  }

  if (state->settings.theme > HORIZON_THEME_AUTO_SOLAR) {
    state->settings.theme = HORIZON_THEME_AUTO_QT;
  }
  if (state->settings.palette >= HORIZON_PALETTE_COUNT) {
    state->settings.palette = HORIZON_PALETTE_HORIZON;
  }
  if (state->settings.clock_style >= HORIZON_CLOCK_COUNT) {
    state->settings.clock_style = HORIZON_CLOCK_MODERN;
  }
  if (state->settings.default_mode >= HORIZON_MODE_COUNT) {
    state->settings.default_mode = HORIZON_MODE_12H;
  }
  state->mode = (HorizonMode)state->settings.default_mode;
  state->show_mode_badge = false;
  state->location_missing = false;
  state->calendar_error = false;
  state->bt_connected = connection_service_peek_pebble_app_connection();
  state->battery = battery_state_service_peek();

#if !defined(PBL_PLATFORM_APLITE)
  state->quiet_time = quiet_time_is_active();
#else
  state->quiet_time = false;
#endif

  time_t now = time(NULL);
  struct tm *t = localtime(&now);
  int now_min = t ? (t->tm_hour * 60 + t->tm_min) : 0;
  horizon_state_apply_demo_preview(state, now_min);
  if (state->mode == HORIZON_MODE_THIRD) {
    horizon_state_refresh_health_detail(state);
  } else {
    horizon_state_refresh_health_summary(state);
  }
}

void horizon_state_save_settings(const HorizonState *state) {
  persist_write_data(PERSIST_KEY_SETTINGS, &state->settings, sizeof(state->settings));
}

void horizon_state_save_weather(const HorizonState *state) {
  persist_write_data(PERSIST_KEY_WEATHER, &state->weather, sizeof(state->weather));
}

void horizon_state_save_events(const HorizonState *state) {
  if (state->events.is_demo) {
    return;
  }
  persist_write_data(PERSIST_KEY_EVENTS, &state->events, sizeof(state->events));
}

void horizon_state_refresh_health_summary(HorizonState *state) {
#if defined(PBL_HEALTH)
  time_t now = time(NULL);
  time_t start_of_day = time_start_of_today();

  HealthServiceAccessibilityMask step_mask =
      health_service_metric_accessible(HealthMetricStepCount, start_of_day, now);
  if (step_mask & HealthServiceAccessibilityMaskAvailable) {
    state->steps_today = (int32_t)health_service_sum_today(HealthMetricStepCount);
  }
#else
  (void)state;
#endif
}

void horizon_state_refresh_health_detail(HorizonState *state) {
#if defined(PBL_HEALTH)
  horizon_state_refresh_health_summary(state);

  time_t now = time(NULL);
  time_t start_of_day = time_start_of_today();
  struct tm *t = localtime(&now);
  if (!t) {
    return;
  }
  int cur_hour = t->tm_hour;
  uint16_t max_h = 200;

  for (int h = 0; h < 24; h++) {
    time_t h_start = start_of_day + h * SECONDS_PER_HOUR;
    if (h > cur_hour || h_start >= now) {
      state->hourly_steps[h] = 0;
      continue;
    }
    time_t h_end = h_start + SECONDS_PER_HOUR - 1;
    if (h_end > now) {
      h_end = now;
    }
    if (h_end <= h_start) {
      state->hourly_steps[h] = 0;
      continue;
    }
    HealthServiceAccessibilityMask hm =
        health_service_metric_accessible(HealthMetricStepCount, h_start, h_end);
    if (hm & HealthServiceAccessibilityMaskAvailable) {
      int32_t v = (int32_t)health_service_sum(HealthMetricStepCount, h_start, h_end);
      if (v < 0) v = 0;
      if (v > 65535) v = 65535;
      state->hourly_steps[h] = (uint16_t)v;
      if (state->hourly_steps[h] > max_h) {
        max_h = state->hourly_steps[h];
      }
    } else {
      state->hourly_steps[h] = 0;
    }
  }
  state->max_hourly_steps = max_h;

  time_t hr_start = (now > 600) ? (now - 600) : 0;
  HealthServiceAccessibilityMask hr_mask =
      health_service_metric_accessible(HealthMetricHeartRateBPM, hr_start, now);
  if (hr_mask & HealthServiceAccessibilityMaskAvailable) {
    state->heart_rate = (int32_t)health_service_peek_current_value(HealthMetricHeartRateBPM);
  } else {
    state->heart_rate = 0;
  }
#else
  (void)state;
#endif
}

bool horizon_state_is_dark(const HorizonState *state, int now_min) {
  if (state->settings.theme == HORIZON_THEME_DARK) {
    return true;
  }
  if (state->settings.theme == HORIZON_THEME_AUTO_QT) {
    return state->quiet_time;
  }
  if (state->settings.theme == HORIZON_THEME_AUTO_SOLAR) {
    if (state->weather.sunset_min > state->weather.sunrise_min) {
      return (now_min < (int)state->weather.sunrise_min ||
              now_min >= (int)state->weather.sunset_min);
    }
    return state->quiet_time;
  }
  return false;
}

int horizon_state_convert_temp(const HorizonState *state, int16_t temp_c) {
  if (state->settings.use_celsius) {
    return (int)temp_c;
  }
  int c = (int)temp_c;
  if (c >= 0) {
    return (c * 9 + 2) / 5 + 32;
  }
  return (c * 9 - 2) / 5 + 32;
}

int horizon_state_display_temp(const HorizonState *state) {
  return horizon_state_convert_temp(state, state->weather.temp_c);
}

uint8_t horizon_state_precip_at_minute_for_day(const HorizonState *state, time_t today, int minute_of_day) {
  if (state->weather.day_start == 0) {
    return 0;
  }

  int32_t day_diff_min = (int32_t)((today - state->weather.day_start) / 60);
  if (day_diff_min < -60 || day_diff_min >= HORIZON_PRECIP_HOURS * 60) {
    return 0;
  }

  int aligned_min = minute_of_day + day_diff_min;
  if (aligned_min < 0) {
    return 0;
  }
  int h0 = aligned_min / 60;
  int rem = aligned_min % 60;
  if (h0 >= HORIZON_PRECIP_HOURS) {
    return 0;
  }
  if (h0 == HORIZON_PRECIP_HOURS - 1) {
    uint8_t last = state->weather.precip[HORIZON_PRECIP_HOURS - 1];
    return last > 100 ? 100 : last;
  }
  int p0 = state->weather.precip[h0];
  int p1 = state->weather.precip[h0 + 1];
  if (p0 > 100) p0 = 100;
  if (p1 > 100) p1 = 100;
  int32_t angle = (rem * (TRIG_MAX_ANGLE / 2)) / 60;
  int32_t mu = (TRIG_MAX_RATIO - cos_lookup(angle)) / 2;
  int res = p0 + (((p1 - p0) * mu) / TRIG_MAX_RATIO);
  if (res < 0) res = 0;
  if (res > 100) res = 100;
  return (uint8_t)res;
}

uint8_t horizon_state_precip_at_minute(const HorizonState *state, int minute_of_day) {
  return horizon_state_precip_at_minute_for_day(state, time_start_of_today(), minute_of_day);
}

const char *horizon_state_weather_label(uint8_t wmo_code) {
  if (wmo_code == 0) return "Clear";
  if (wmo_code <= 2) return "Fair";
  if (wmo_code == 3) return "Cloudy";
  if (wmo_code <= 48) return "Fog";
  if (wmo_code <= 57) return "Drizzle";
  if (wmo_code <= 67) return "Rain";
  if (wmo_code <= 77) return "Snow";
  if (wmo_code <= 82) return "Showers";
  if (wmo_code <= 86) return "Snow";
  return "Storm";
}

static void prv_format_duration(int mins, char *buf, size_t len) {
  if (mins < 60) {
    snprintf(buf, len, "%dm", mins);
  } else {
    int h = mins / 60;
    int m = mins % 60;
    if (m == 0) {
      snprintf(buf, len, "%dh", h);
    } else {
      snprintf(buf, len, "%dh%02d", h, m);
    }
  }
}

void horizon_state_format_clock_min(int total_min, char *buf, size_t len) {
  int m = ((total_min % 1440) + 1440) % 1440;
  int eh = m / 60;
  int em = m % 60;
  if (clock_is_24h_style()) {
    snprintf(buf, len, "%02d:%02d", eh, em);
  } else {
    int h12 = eh % 12;
    if (h12 == 0) h12 = 12;
    snprintf(buf, len, "%d:%02d%c", h12, em, eh >= 12 ? 'p' : 'a');
  }
}

#if defined(PBL_HEALTH)
static void prv_format_steps(int32_t steps, char *buf, size_t len) {
  if (steps >= 1000) {
    snprintf(buf, len, "%ld,%03ld", (long)(steps / 1000), (long)(steps % 1000));
  } else {
    snprintf(buf, len, "%ld", (long)steps);
  }
}
#endif

static int prv_utf8_prefix_len(const char *s, size_t max_bytes) {
  size_t len = strlen(s);
  if (len <= max_bytes) {
    return (int)len;
  }
  size_t cut = max_bytes;
  // Back up if cut lands on a UTF-8 continuation byte (10xxxxxx) or splits a multi-byte sequence
  while (cut > 0 && ((unsigned char)s[cut] & 0xC0) == 0x80) {
    cut--;
  }
  return (int)cut;
}

static int prv_count_overlaps(const HorizonState *state, uint8_t target_idx) {
  const HorizonEvent *target = &state->events.items[target_idx];
  int overlaps = 0;
  for (uint8_t j = 0; j < state->events.count; j++) {
    if (j == target_idx) continue;
    const HorizonEvent *other = &state->events.items[j];
    if (horizon_event_is_allday(other)) continue;
    if ((int)other->start_min < (int)target->end_min &&
        (int)other->end_min > (int)target->start_min) {
      overlaps++;
    }
  }
  return overlaps;
}

void horizon_state_format_pill(const HorizonState *state, const struct tm *now_tm,
                               char *out_buf, size_t out_size, bool *out_urgent) {
  time_t now = time(NULL);
  time_t today = time_start_of_today();
  int now_min = now_tm->tm_hour * 60 + now_tm->tm_min;
  bool fresh_weather = horizon_state_has_fresh_weather(state, now);
  bool has_events = horizon_state_events_valid_for_day(state, today);
  *out_urgent = false;

  // Mode-specific override when user flicked to Agenda mode
  if (state->mode == HORIZON_MODE_AGENDA) {
    int upcoming = 0;
    if (has_events) {
      for (uint8_t i = 0; i < state->events.count; i++) {
        const HorizonEvent *ev = &state->events.items[i];
        if (horizon_event_is_allday(ev) || (int)ev->end_min > now_min) {
          upcoming++;
        }
      }
    }
    if (upcoming > 0) {
      snprintf(out_buf, out_size, "Agenda · %d upcoming", upcoming);
    } else {
      snprintf(out_buf, out_size, "Agenda · Clear");
    }
    return;
  }

  // Mode-specific override when user flicked to Step Pace mode
#if defined(PBL_HEALTH)
  if (state->mode == HORIZON_MODE_THIRD) {
    char stp_buf[12];
    prv_format_steps(state->steps_today, stp_buf, sizeof(stp_buf));
    if (state->heart_rate > 0) {
      snprintf(out_buf, out_size, "%s stp · %ld bpm", stp_buf, (long)state->heart_rate);
    } else {
      snprintf(out_buf, out_size, "%s steps today", stp_buf);
    }
    return;
  }
#endif

  // Priority 1: Bluetooth disconnected alert
  if (!state->bt_connected) {
    snprintf(out_buf, out_size, "BT disconnected");
    *out_urgent = true;
    return;
  }

  // Priority 1b: Configured calendar link failed validation/fetch
  if (state->calendar_error) {
    snprintf(out_buf, out_size, "Calendar link error");
    *out_urgent = true;
    return;
  }

  // Priority 2: Active or imminent timed calendar event (within 90 min)
  if (has_events) {
    for (uint8_t i = 0; i < state->events.count; i++) {
      const HorizonEvent *ev = &state->events.items[i];
      if (horizon_event_is_allday(ev)) continue;
      if (now_min >= (int)ev->start_min && now_min < (int)ev->end_min) {
        int left = (int)ev->end_min - now_min;
        int ov = prv_count_overlaps(state, i);
        char dur[10];
        prv_format_duration(left, dur, sizeof(dur));
        if (ov > 0) {
          int n = prv_utf8_prefix_len(ev->title, 11);
          snprintf(out_buf, out_size, "%.*s +%d · %s", n, ev->title, ov, dur);
        } else {
          int n = prv_utf8_prefix_len(ev->title, 15);
          snprintf(out_buf, out_size, "%.*s · %s", n, ev->title, dur);
        }
        return;
      }
      int until = (int)ev->start_min - now_min;
      if (until > 0 && until <= 90) {
        int ov = prv_count_overlaps(state, i);
        char dur[10];
        prv_format_duration(until, dur, sizeof(dur));
        if (ov > 0) {
          int n = prv_utf8_prefix_len(ev->title, 10);
          snprintf(out_buf, out_size, "%.*s +%d in %s", n, ev->title, ov, dur);
        } else {
          int n = prv_utf8_prefix_len(ev->title, 14);
          snprintf(out_buf, out_size, "%.*s in %s", n, ev->title, dur);
        }
        if (until <= 15) {
          *out_urgent = true;
        }
        return;
      }
    }
  }

  // Priority 3: Imminent rain (>= 40% within next 3 hours)
  int cur_p = horizon_state_precip_at_minute_for_day(state, today, now_min);
  if (cur_p >= 45) {
    snprintf(out_buf, out_size, "Rain now · %d%%", cur_p);
    return;
  }
  for (int dt = 15; dt <= 180; dt += 15) {
    int p = horizon_state_precip_at_minute_for_day(state, today, now_min + dt);
    if (p >= 40) {
      char dur[10];
      prv_format_duration(dt, dur, sizeof(dur));
      snprintf(out_buf, out_size, "Rain in %s · %d%%", dur, p);
      return;
    }
  }

  // Priority 4: Next timed event later today
  if (has_events) {
    for (uint8_t i = 0; i < state->events.count; i++) {
      const HorizonEvent *ev = &state->events.items[i];
      if (horizon_event_is_allday(ev)) continue;
      if ((int)ev->start_min > now_min && (int)ev->start_min < 24 * 60) {
        int ov = prv_count_overlaps(state, i);
        char tbuf[8];
        horizon_state_format_clock_min((int)ev->start_min, tbuf, sizeof(tbuf));
        if (ov > 0) {
          int n = prv_utf8_prefix_len(ev->title, 12);
          snprintf(out_buf, out_size, "%s %.*s +%d", tbuf, n, ev->title, ov);
        } else {
          int n = prv_utf8_prefix_len(ev->title, 16);
          snprintf(out_buf, out_size, "%s %.*s", tbuf, n, ev->title);
        }
        return;
      }
    }
    // Priority 4b: All-day event today (birthday, travel, holiday)
    for (uint8_t i = 0; i < state->events.count; i++) {
      const HorizonEvent *ev = &state->events.items[i];
      if (horizon_event_is_allday(ev)) {
        int n = prv_utf8_prefix_len(ev->title, 15);
        snprintf(out_buf, out_size, "Today · %.*s", n, ev->title);
        return;
      }
    }
  }

  // Priority 5: Location missing prompt
  if (!fresh_weather && state->location_missing) {
    snprintf(out_buf, out_size, "Set city in settings");
    return;
  }

  // Priority 6: Upcoming sunset or sunrise milestone within 3h
  int until_sunset = (int)state->weather.sunset_min - now_min;
  if (until_sunset > 0 && until_sunset <= 180) {
    char dur[10];
    prv_format_duration(until_sunset, dur, sizeof(dur));
    snprintf(out_buf, out_size, "Sunset in %s", dur);
    return;
  }
  int until_sunrise = (int)state->weather.sunrise_min - now_min;
  if (until_sunrise > 0 && until_sunrise <= 180) {
    char dur[10];
    prv_format_duration(until_sunrise, dur, sizeof(dur));
    snprintf(out_buf, out_size, "Sunrise in %s", dur);
    return;
  }

  // Fallback: Weather + steps or next solar milestone
#if defined(PBL_HEALTH)
  if (state->steps_today > 0) {
    char stp_buf[12];
    prv_format_steps(state->steps_today, stp_buf, sizeof(stp_buf));
    if (fresh_weather) {
      snprintf(out_buf, out_size, "%s · %s stp",
               horizon_state_weather_label(state->weather.weather_code), stp_buf);
    } else {
      snprintf(out_buf, out_size, "%s steps today", stp_buf);
    }
    return;
  }
#endif

  if (fresh_weather) {
    char sun_buf[8];
    bool show_sunset = (now_min >= (int)state->weather.sunrise_min &&
                        now_min < (int)state->weather.sunset_min);
    horizon_state_format_clock_min(
        show_sunset ? state->weather.sunset_min : state->weather.sunrise_min,
        sun_buf, sizeof(sun_buf));
    snprintf(out_buf, out_size, "%s · %s %s",
             horizon_state_weather_label(state->weather.weather_code),
             show_sunset ? "Set" : "Rise",
             sun_buf);
    return;
  }

  snprintf(out_buf, out_size, "Syncing weather...");
}
