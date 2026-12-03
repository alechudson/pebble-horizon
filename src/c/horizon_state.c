#include "horizon_state.h"

#include <stdio.h>
#include <string.h>

#define STATE_SCHEMA_VERSION 1

static void prv_set_default_settings(HorizonSettings *s) {
  s->version = STATE_SCHEMA_VERSION;
  s->theme = HORIZON_THEME_AUTO_QT;
  s->use_celsius = false;
  s->flick_enabled = true;
  s->bt_vibe = true;
  s->demo_events = true;
}

static void prv_set_default_weather(HorizonWeather *w) {
  memset(w, 0, sizeof(*w));
  w->version = STATE_SCHEMA_VERSION;
  w->temp_c = 18;         // ~64F fallback until phone syncs
  w->weather_code = 1;    // Mostly clear
  w->has_weather = false;
  w->sunrise_min = 7 * 60 + 5;   // 07:05
  w->sunset_min = 17 * 60 + 18;  // 17:18
  w->updated_at = 0;
}

static void prv_set_default_events(HorizonEvents *e) {
  memset(e, 0, sizeof(*e));
  e->version = STATE_SCHEMA_VERSION;
  e->count = 0;
}

void horizon_state_apply_demo_preview(HorizonState *state, int now_min) {
  // Populate tasteful demo schedule & gentle afternoon rain wave only if no real data exists
  if (!state->weather.has_weather) {
    memset(state->weather.precip, 0, sizeof(state->weather.precip));
    int peak_hour = ((now_min / 60) + 4) % 24;
    if (peak_hour < 2) {
      peak_hour = 18;
    }
    int offsets[5] = {-2, -1, 0, 1, 2};
    uint8_t vals[5] = {12, 38, 65, 34, 10};
    for (int i = 0; i < 5; i++) {
      int h = peak_hour + offsets[i];
      if (h >= 0 && h < HORIZON_PRECIP_HOURS) {
        state->weather.precip[h] = vals[i];
      }
    }
  }

  if (state->settings.demo_events && state->events.count == 0) {
    int base = (now_min / 15) * 15;
    state->events.count = 2;

    // Event 1: Upcoming standup in ~15 minutes (60 min block)
    state->events.items[0].start_min = (uint16_t)(base + 15);
    state->events.items[0].end_min = (uint16_t)(base + 75);
    snprintf(state->events.items[0].title, HORIZON_EVENT_TITLE_LEN, "STANDUP");

    // Event 2: Later review block (+3.5h)
    state->events.items[1].start_min = (uint16_t)(base + 210);
    state->events.items[1].end_min = (uint16_t)(base + 285);
    snprintf(state->events.items[1].title, HORIZON_EVENT_TITLE_LEN, "DESIGN REV");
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
      state->weather = loaded;
    }
  }

  if (persist_exists(PERSIST_KEY_EVENTS)) {
    HorizonEvents loaded;
    if (persist_read_data(PERSIST_KEY_EVENTS, &loaded, sizeof(loaded)) == (int)sizeof(loaded) &&
        loaded.version == STATE_SCHEMA_VERSION &&
        loaded.count <= HORIZON_MAX_EVENTS) {
      state->events = loaded;
    }
  }

  state->mode = HORIZON_MODE_12H;
  state->show_mode_badge = false;
  state->bt_connected = connection_service_peek_pebble_app_connection();
  state->battery = battery_state_service_peek();

#if !defined(PBL_PLATFORM_APLITE)
  state->quiet_time = quiet_time_is_active();
#else
  state->quiet_time = false;
#endif

  time_t now = time(NULL);
  struct tm *t = localtime(&now);
  int now_min = t->tm_hour * 60 + t->tm_min;
  horizon_state_apply_demo_preview(state, now_min);
  horizon_state_refresh_health(state);
}

void horizon_state_save_settings(const HorizonState *state) {
  persist_write_data(PERSIST_KEY_SETTINGS, &state->settings, sizeof(state->settings));
}

void horizon_state_save_weather(const HorizonState *state) {
  persist_write_data(PERSIST_KEY_WEATHER, &state->weather, sizeof(state->weather));
}

void horizon_state_save_events(const HorizonState *state) {
  persist_write_data(PERSIST_KEY_EVENTS, &state->events, sizeof(state->events));
}

void horizon_state_refresh_health(HorizonState *state) {
#if defined(PBL_HEALTH)
  time_t now = time(NULL);
  time_t start_of_day = time_start_of_today();

  HealthServiceAccessibilityMask step_mask =
      health_service_metric_accessible(HealthMetricStepCount, start_of_day, now);
  if (step_mask & HealthServiceAccessibilityMaskAvailable) {
    state->steps_today = (int32_t)health_service_sum_today(HealthMetricStepCount);
  }

  // Sample hourly step buckets for today (up to current hour)
  struct tm *t = localtime(&now);
  int cur_hour = t->tm_hour;
  uint16_t max_h = 200;
  for (int h = 0; h < 24; h++) {
    if (h > cur_hour) {
      state->hourly_steps[h] = 0;
      continue;
    }
    time_t h_start = start_of_day + h * SECONDS_PER_HOUR;
    time_t h_end = h_start + SECONDS_PER_HOUR - 1;
    if (h_end > now) {
      h_end = now;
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

  // Heart rate if hardware supports it
  HealthServiceAccessibilityMask hr_mask =
      health_service_metric_accessible(HealthMetricHeartRateBPM, now - 600, now);
  if (hr_mask & HealthServiceAccessibilityMaskAvailable) {
    state->heart_rate = (int32_t)health_service_peek_current_value(HealthMetricHeartRateBPM);
  } else {
    state->heart_rate = 0;
  }
#else
  (void)state;
#endif
}

bool horizon_state_is_dark(const HorizonState *state) {
  if (state->settings.theme == HORIZON_THEME_DARK) {
    return true;
  }
  if (state->settings.theme == HORIZON_THEME_AUTO_QT) {
    return state->quiet_time;
  }
  return false;
}

int horizon_state_display_temp(const HorizonState *state) {
  if (state->settings.use_celsius) {
    return (int)state->weather.temp_c;
  }
  // Rounded integer conversion C -> F
  int c = (int)state->weather.temp_c;
  if (c >= 0) {
    return (c * 9 + 2) / 5 + 32;
  }
  return (c * 9 - 2) / 5 + 32;
}

uint8_t horizon_state_precip_at_minute(const HorizonState *state, int minute_of_day) {
  if (minute_of_day < 0) {
    return state->weather.precip[0];
  }
  int h0 = minute_of_day / 60;
  int rem = minute_of_day % 60;
  if (h0 >= HORIZON_PRECIP_HOURS - 1) {
    return state->weather.precip[HORIZON_PRECIP_HOURS - 1];
  }
  int p0 = state->weather.precip[h0];
  int p1 = state->weather.precip[h0 + 1];
  // Smooth cosine easing between hourly points for an organic wave silhouette
  int32_t angle = (rem * (TRIG_MAX_ANGLE / 2)) / 60;
  int32_t mu = (TRIG_MAX_RATIO - cos_lookup(angle)) / 2;  // 0 .. TRIG_MAX_RATIO
  return (uint8_t)(p0 + (((p1 - p0) * mu) / TRIG_MAX_RATIO));
}

const char *horizon_state_weather_label(uint8_t wmo_code) {
  if (wmo_code == 0) return "CLEAR";
  if (wmo_code <= 2) return "FAIR";
  if (wmo_code == 3) return "CLOUDY";
  if (wmo_code <= 48) return "FOG";
  if (wmo_code <= 57) return "DRIZZLE";
  if (wmo_code <= 67) return "RAIN";
  if (wmo_code <= 77) return "SNOW";
  if (wmo_code <= 82) return "SHOWERS";
  if (wmo_code <= 86) return "SNOW";
  return "STORM";
}

static void prv_format_duration(int mins, char *buf, size_t len) {
  if (mins < 60) {
    snprintf(buf, len, "%dM", mins);
  } else {
    int h = mins / 60;
    int m = mins % 60;
    if (m == 0) {
      snprintf(buf, len, "%dH", h);
    } else {
      snprintf(buf, len, "%dH%02d", h, m);
    }
  }
}

void horizon_state_format_pill(const HorizonState *state, const struct tm *now_tm,
                               char *out_buf, size_t out_size, bool *out_urgent) {
  int now_min = now_tm->tm_hour * 60 + now_tm->tm_min;
  *out_urgent = false;

  // Mode-specific override when user flicked to Step Pace mode
#if defined(PBL_HEALTH)
  if (state->mode == HORIZON_MODE_THIRD) {
    if (state->heart_rate > 0) {
      snprintf(out_buf, out_size, "%ld STP · %ld BPM",
               (long)state->steps_today, (long)state->heart_rate);
    } else {
      snprintf(out_buf, out_size, "%ld STEPS TODAY", (long)state->steps_today);
    }
    return;
  }
#endif

  // Priority 1: Bluetooth disconnected alert
  if (!state->bt_connected) {
    snprintf(out_buf, out_size, "BT DISCONNECTED");
    *out_urgent = true;
    return;
  }

  // Priority 2: Active or imminent calendar event (within 90 min)
  for (uint8_t i = 0; i < state->events.count; i++) {
    const HorizonEvent *ev = &state->events.items[i];
    if (now_min >= (int)ev->start_min && now_min < (int)ev->end_min) {
      int left = (int)ev->end_min - now_min;
      char dur[10];
      prv_format_duration(left, dur, sizeof(dur));
      snprintf(out_buf, out_size, "%.11s %s LEFT", ev->title, dur);
      return;
    }
    int until = (int)ev->start_min - now_min;
    if (until > 0 && until <= 90) {
      char dur[10];
      prv_format_duration(until, dur, sizeof(dur));
      snprintf(out_buf, out_size, "%.10s IN %s", ev->title, dur);
      if (until <= 15) {
        *out_urgent = true;
      }
      return;
    }
  }

  // Priority 3: Imminent rain (>= 40% within next 3 hours)
  int cur_p = horizon_state_precip_at_minute(state, now_min);
  if (cur_p >= 45) {
    snprintf(out_buf, out_size, "RAIN NOW · %d%%", cur_p);
    return;
  }
  for (int dt = 15; dt <= 180; dt += 15) {
    int p = horizon_state_precip_at_minute(state, now_min + dt);
    if (p >= 40) {
      char dur[10];
      prv_format_duration(dt, dur, sizeof(dur));
      snprintf(out_buf, out_size, "RAIN IN %s · %d%%", dur, p);
      return;
    }
  }

  // Priority 4: Next event later today
  for (uint8_t i = 0; i < state->events.count; i++) {
    const HorizonEvent *ev = &state->events.items[i];
    if ((int)ev->start_min > now_min && (int)ev->start_min < 24 * 60) {
      int eh = (ev->start_min / 60) % 24;
      int em = ev->start_min % 60;
      if (clock_is_24h_style()) {
        snprintf(out_buf, out_size, "%02d:%02d %.11s", eh, em, ev->title);
      } else {
        int h12 = eh % 12;
        if (h12 == 0) h12 = 12;
        snprintf(out_buf, out_size, "%d:%02d%c %.10s",
                 h12, em, eh >= 12 ? 'P' : 'A', ev->title);
      }
      return;
    }
  }

  // Priority 5: Upcoming sunset / sunrise milestone within 3h
  int until_sunset = (int)state->weather.sunset_min - now_min;
  if (until_sunset > 0 && until_sunset <= 180) {
    char dur[10];
    prv_format_duration(until_sunset, dur, sizeof(dur));
    snprintf(out_buf, out_size, "SUNSET IN %s", dur);
    return;
  }

  // Fallback: Weather + steps (if health available)
#if defined(PBL_HEALTH)
  if (state->steps_today > 0) {
    snprintf(out_buf, out_size, "%s · %ld STP",
             horizon_state_weather_label(state->weather.weather_code),
             (long)state->steps_today);
    return;
  }
#endif
  snprintf(out_buf, out_size, "%s · SUN %02d:%02d",
           horizon_state_weather_label(state->weather.weather_code),
           (state->weather.sunset_min / 60) % 24,
           state->weather.sunset_min % 60);
}
