#include <pebble.h>
#include <string.h>

#include "horizon_draw.h"
#include "horizon_state.h"

#define FLICK_REVERT_MS 15000
#define BADGE_HIDE_MS   4000
#define BT_DEBOUNCE_MS  2500
#define REFRESH_RETRY_MS 3000
#define REFRESH_RETRY_MAX 2
#define WEATHER_REFRESH_MINUTES 30

#if defined(PBL_PLATFORM_EMERY) || defined(PBL_PLATFORM_GABBRO)
#define HORIZON_HAS_TOUCH 1
#endif

static Window *s_window;
static Layer *s_canvas_layer;
static HorizonState s_state;
static AppTimer *s_flick_revert_timer;
static AppTimer *s_badge_timer;
static AppTimer *s_bt_debounce_timer;
static AppTimer *s_refresh_retry_timer;
static uint8_t s_refresh_retries;
static bool s_flick_subscribed;
static bool s_initial_tick_seen;
static bool s_bt_settled_connected;

#if defined(HORIZON_HAS_TOUCH)
static bool s_touch_subscribed;
static bool s_touch_active;
static int16_t s_touch_start_x;
static int16_t s_touch_start_y;
#endif

static void prv_mark_dirty(void) {
  if (s_canvas_layer) {
    layer_mark_dirty(s_canvas_layer);
  }
}

static void prv_cancel_mode_timers(void) {
  if (s_flick_revert_timer) {
    app_timer_cancel(s_flick_revert_timer);
    s_flick_revert_timer = NULL;
  }
  if (s_badge_timer) {
    app_timer_cancel(s_badge_timer);
    s_badge_timer = NULL;
  }
}

static void prv_badge_timer_cb(void *data) {
  (void)data;
  s_badge_timer = NULL;
  s_state.show_mode_badge = false;
  prv_mark_dirty();
}

static void prv_flick_revert_cb(void *data) {
  (void)data;
  s_flick_revert_timer = NULL;
  s_state.mode = (HorizonMode)s_state.settings.default_mode;
  s_state.show_mode_badge = false;
  prv_mark_dirty();
}

static void prv_cycle_mode(int delta) {
  int next = ((int)s_state.mode + delta + HORIZON_MODE_COUNT) % HORIZON_MODE_COUNT;
  s_state.mode = (HorizonMode)next;
  s_state.show_mode_badge = true;

  if (s_state.mode == HORIZON_MODE_THIRD) {
    horizon_state_refresh_health_detail(&s_state);
  }

  prv_cancel_mode_timers();

  if (s_state.settings.auto_revert && s_state.mode != (HorizonMode)s_state.settings.default_mode) {
    s_flick_revert_timer = app_timer_register(FLICK_REVERT_MS, prv_flick_revert_cb, NULL);
  } else {
    s_badge_timer = app_timer_register(BADGE_HIDE_MS, prv_badge_timer_cb, NULL);
  }

  prv_mark_dirty();
}

#if defined(HORIZON_HAS_TOUCH)
static void prv_touch_handler(const TouchEvent *event, void *context) {
  (void)context;
  if (!event || !s_state.settings.touch_enabled) return;

  if (event->type == TouchEvent_Touchdown) {
    s_touch_active = true;
    s_touch_start_x = event->x;
    s_touch_start_y = event->y;
  } else if (event->type == TouchEvent_Liftoff && s_touch_active) {
    s_touch_active = false;
    int16_t dx = event->x - s_touch_start_x;
    int16_t dy = event->y - s_touch_start_y;
    int16_t adx = dx < 0 ? -dx : dx;
    int16_t ady = dy < 0 ? -dy : dy;

    if (adx >= 28 && adx > ady * 2) {
      // Swipe left -> next view, swipe right -> previous view
      prv_cycle_mode(dx < 0 ? 1 : -1);
    } else if (adx < 16 && ady < 16 && s_canvas_layer) {
      // Deliberate tap on Smart Pill or lower Horizon ribbon
      GRect b = layer_get_bounds(s_canvas_layer);
      int tap_min_y = (b.size.h * 3) / 8;
      if (s_touch_start_y >= tap_min_y && event->y >= tap_min_y) {
        prv_cycle_mode(1);
      }
    }
  }
}

static void prv_sync_touch_subscription(void) {
  bool want = s_state.settings.touch_enabled && !s_state.quiet_time && touch_service_is_enabled();
  if (want && !s_touch_subscribed) {
    touch_service_subscribe(prv_touch_handler, NULL);
    s_touch_subscribed = true;
  } else if (!want && s_touch_subscribed) {
    touch_service_unsubscribe();
    s_touch_subscribed = false;
    s_touch_active = false;
  }
}
#endif

static void prv_tap_handler(AccelAxisType axis, int32_t direction);

static void prv_sync_flick_subscription(void) {
  bool want = s_state.settings.flick_enabled;
  if (want && !s_flick_subscribed) {
    accel_tap_service_subscribe(prv_tap_handler);
    s_flick_subscribed = true;
  } else if (!want && s_flick_subscribed) {
    accel_tap_service_unsubscribe();
    s_flick_subscribed = false;
  }
}

static void prv_cancel_refresh_retry(void) {
  if (s_refresh_retry_timer) {
    app_timer_cancel(s_refresh_retry_timer);
    s_refresh_retry_timer = NULL;
  }
  s_refresh_retries = 0;
}

static bool prv_can_switch_modes(void) {
#if defined(HORIZON_HAS_TOUCH)
  return s_state.settings.flick_enabled || s_state.settings.touch_enabled;
#else
  return s_state.settings.flick_enabled;
#endif
}

static void prv_enforce_mode_switch_availability(void) {
  if (!prv_can_switch_modes()) {
    prv_cancel_mode_timers();
    s_state.mode = (HorizonMode)s_state.settings.default_mode;
    s_state.show_mode_badge = false;
  }
}

static void prv_request_js_refresh(void);

static void prv_refresh_retry_cb(void *data) {
  (void)data;
  s_refresh_retry_timer = NULL;
  if (s_state.bt_connected) {
    prv_request_js_refresh();
  }
}

static void prv_schedule_refresh_retry(void) {
  if (s_refresh_retry_timer || s_refresh_retries >= REFRESH_RETRY_MAX || !s_state.bt_connected) {
    return;
  }
  s_refresh_retries++;
  s_refresh_retry_timer = app_timer_register(REFRESH_RETRY_MS, prv_refresh_retry_cb, NULL);
}

static void prv_request_js_refresh(void) {
  DictionaryIterator *iter = NULL;
  AppMessageResult res = app_message_outbox_begin(&iter);
  if (res == APP_MSG_OK && iter) {
    dict_write_int32(iter, MESSAGE_KEY_RequestRefresh, 1);
    if (app_message_outbox_send() != APP_MSG_OK) {
      prv_schedule_refresh_retry();
    }
  } else if (res == APP_MSG_BUSY) {
    prv_schedule_refresh_retry();
  }
}

static void prv_parse_event_titles(const char *packed, size_t packed_len, uint8_t count) {
  size_t pos = 0;
  for (uint8_t i = 0; i < count && i < HORIZON_MAX_EVENTS; i++) {
    char *dst = s_state.events.items[i].title;
    size_t len = 0;
    bool truncated = false;
    bool split_utf8 = false;
    while (pos < packed_len && packed[pos] != '\0' && packed[pos] != '|') {
      if (len < HORIZON_EVENT_TITLE_LEN - 1) {
        dst[len++] = packed[pos];
      } else if (!truncated) {
        truncated = true;
        split_utf8 = (((unsigned char)packed[pos] & 0xC0) == 0x80);
      }
      pos++;
    }
    // Only back up if truncation actually cut mid-character (first dropped byte was a continuation byte)
    if (split_utf8) {
      while (len > 0 && (((unsigned char)dst[len - 1] & 0xC0) == 0x80)) {
        len--;
      }
      if (len > 0 && (((unsigned char)dst[len - 1] & 0xC0) == 0xC0)) {
        len--;
      }
    }
    dst[len] = '\0';
    if (pos < packed_len && packed[pos] == '|') {
      pos++;
    }
  }
}

static void prv_inbox_received(DictionaryIterator *iter, void *context) {
  (void)context;
  prv_cancel_refresh_retry();
  bool weather_dirty = false;
  bool events_dirty = false;
  bool settings_dirty = false;
  time_t now = time(NULL);
  time_t today = time_start_of_today();

  Tuple *t_loc_missing = dict_find(iter, MESSAGE_KEY_LocationMissing);
  if (t_loc_missing) {
    s_state.location_missing = (t_loc_missing->value->int32 != 0);
  }

  Tuple *t_cal_err = dict_find(iter, MESSAGE_KEY_CalendarError);
  if (t_cal_err) {
    s_state.calendar_error = (t_cal_err->value->int32 != 0);
  }

  Tuple *t_temp = dict_find(iter, MESSAGE_KEY_WeatherTemp);
  if (t_temp) {
    s_state.weather.temp_c = (int16_t)t_temp->value->int32;
    s_state.weather.has_weather = true;
    s_state.weather.updated_at = now;
    s_state.weather.day_start = today;
    s_state.location_missing = false;
    weather_dirty = true;
  }

  Tuple *t_high = dict_find(iter, MESSAGE_KEY_WeatherHigh);
  Tuple *t_low = dict_find(iter, MESSAGE_KEY_WeatherLow);
  if (t_high && t_low) {
    s_state.weather.temp_high_c = (int16_t)t_high->value->int32;
    s_state.weather.temp_low_c = (int16_t)t_low->value->int32;
    s_state.weather.has_high_low = true;
    weather_dirty = true;
  }

  Tuple *t_code = dict_find(iter, MESSAGE_KEY_WeatherCode);
  if (t_code) {
    s_state.weather.weather_code = (uint8_t)t_code->value->int32;
    weather_dirty = true;
  }

  Tuple *t_sr = dict_find(iter, MESSAGE_KEY_SunriseMin);
  Tuple *t_ss = dict_find(iter, MESSAGE_KEY_SunsetMin);
  if (t_sr && t_ss) {
    int32_t sr = t_sr->value->int32;
    int32_t ss = t_ss->value->int32;
    if (sr >= 0 && sr < 1440 && ss > sr && ss < 1440) {
      s_state.weather.sunrise_min = (uint16_t)sr;
      s_state.weather.sunset_min = (uint16_t)ss;
      weather_dirty = true;
    }
  } else {
    if (t_sr) {
      int32_t sr = t_sr->value->int32;
      if (sr >= 0 && sr < 1440) {
        s_state.weather.sunrise_min = (uint16_t)sr;
        weather_dirty = true;
      }
    }
    if (t_ss) {
      int32_t ss = t_ss->value->int32;
      if (ss >= 0 && ss < 1440) {
        s_state.weather.sunset_min = (uint16_t)ss;
        weather_dirty = true;
      }
    }
  }

  Tuple *t_precip = dict_find(iter, MESSAGE_KEY_PrecipData);
  if (t_precip && t_precip->length > 0) {
    size_t n = t_precip->length;
    if (n > HORIZON_PRECIP_HOURS) n = HORIZON_PRECIP_HOURS;
    const uint8_t *src = t_precip->value->data;
    memset(s_state.weather.precip, 0, sizeof(s_state.weather.precip));
    for (size_t i = 0; i < n; i++) {
      uint8_t v = src[i];
      s_state.weather.precip[i] = (v > 100) ? 100 : v;
    }
    s_state.weather.day_start = today;
    weather_dirty = true;
  }

  Tuple *t_theme = dict_find(iter, MESSAGE_KEY_ConfigTheme);
  if (t_theme) {
    uint8_t theme = (uint8_t)t_theme->value->int32;
    if (theme <= HORIZON_THEME_AUTO_SOLAR) {
      s_state.settings.theme = theme;
      settings_dirty = true;
    }
  }

  Tuple *t_palette = dict_find(iter, MESSAGE_KEY_ConfigPalette);
  if (t_palette) {
    uint8_t pal = (uint8_t)t_palette->value->int32;
    if (pal < HORIZON_PALETTE_COUNT) {
      s_state.settings.palette = pal;
      settings_dirty = true;
    }
  }

  Tuple *t_clock = dict_find(iter, MESSAGE_KEY_ConfigClockStyle);
  if (t_clock) {
    uint8_t cs = (uint8_t)t_clock->value->int32;
    if (cs < HORIZON_CLOCK_COUNT) {
      s_state.settings.clock_style = cs;
      settings_dirty = true;
    }
  }

  Tuple *t_def_mode = dict_find(iter, MESSAGE_KEY_ConfigDefaultMode);
  if (t_def_mode) {
    uint8_t dm = (uint8_t)t_def_mode->value->int32;
    if (dm < HORIZON_MODE_COUNT) {
      bool changed = (s_state.settings.default_mode != dm);
      s_state.settings.default_mode = dm;
      if (changed) {
        prv_cancel_mode_timers();
        s_state.mode = (HorizonMode)dm;
        s_state.show_mode_badge = false;
        if (s_state.mode == HORIZON_MODE_THIRD) {
          horizon_state_refresh_health_detail(&s_state);
        }
      }
      settings_dirty = true;
    }
  }

  Tuple *t_revert = dict_find(iter, MESSAGE_KEY_ConfigAutoRevert);
  if (t_revert) {
    s_state.settings.auto_revert = (t_revert->value->int32 != 0);
    if (!s_state.settings.auto_revert && s_flick_revert_timer) {
      app_timer_cancel(s_flick_revert_timer);
      s_flick_revert_timer = NULL;
    }
    settings_dirty = true;
  }

  Tuple *t_touch = dict_find(iter, MESSAGE_KEY_ConfigTouchEnabled);
  if (t_touch) {
    s_state.settings.touch_enabled = (t_touch->value->int32 != 0);
#if defined(HORIZON_HAS_TOUCH)
    prv_sync_touch_subscription();
#endif
    prv_enforce_mode_switch_availability();
    settings_dirty = true;
  }

  Tuple *t_steps = dict_find(iter, MESSAGE_KEY_ConfigShowSteps);
  if (t_steps) {
    s_state.settings.show_steps = (t_steps->value->int32 != 0);
    settings_dirty = true;
  }

  Tuple *t_chime = dict_find(iter, MESSAGE_KEY_ConfigHourlyChime);
  if (t_chime) {
    s_state.settings.hourly_chime = (t_chime->value->int32 != 0);
    settings_dirty = true;
  }

  Tuple *t_celsius = dict_find(iter, MESSAGE_KEY_ConfigUseCelsius);
  if (t_celsius) {
    s_state.settings.use_celsius = (t_celsius->value->int32 != 0);
    settings_dirty = true;
  }

  Tuple *t_flick = dict_find(iter, MESSAGE_KEY_ConfigFlickEnabled);
  if (t_flick) {
    s_state.settings.flick_enabled = (t_flick->value->int32 != 0);
    prv_sync_flick_subscription();
    prv_enforce_mode_switch_availability();
    settings_dirty = true;
  }

  Tuple *t_btv = dict_find(iter, MESSAGE_KEY_ConfigBtVibe);
  if (t_btv) {
    s_state.settings.bt_vibe = (t_btv->value->int32 != 0);
    settings_dirty = true;
  }

  Tuple *t_demo = dict_find(iter, MESSAGE_KEY_ConfigDemoEvents);
  if (t_demo) {
    s_state.settings.demo_events = (t_demo->value->int32 != 0);
    settings_dirty = true;
  }

  Tuple *t_ev_cnt = dict_find(iter, MESSAGE_KEY_EventCount);
  if (t_ev_cnt) {
    int32_t cnt = t_ev_cnt->value->int32;
    if (cnt < 0) cnt = 0;
    if (cnt > HORIZON_MAX_EVENTS) cnt = HORIZON_MAX_EVENTS;

    memset(s_state.events.items, 0, sizeof(s_state.events.items));
    s_state.events.is_demo = false;
    s_state.events.day_start = today;

    if (cnt > 0) {
      Tuple *t_ev_times = dict_find(iter, MESSAGE_KEY_EventTimes);
      if (t_ev_times) {
        int32_t avail = (int32_t)(t_ev_times->length / 4);
        if (avail < cnt) cnt = avail;
        const uint8_t *b = t_ev_times->value->data;
        for (int i = 0; i < cnt; i++) {
          uint16_t s_min = (uint16_t)(b[i * 4] | (b[i * 4 + 1] << 8));
          uint16_t e_min = (uint16_t)(b[i * 4 + 2] | (b[i * 4 + 3] << 8));
          if (s_min > 2160) s_min = 2160;
          if (e_min > 2160) e_min = 2160;
          if (e_min <= s_min) {
            e_min = (s_min + 15 <= 2160) ? (uint16_t)(s_min + 15) : 2160;
          }
          s_state.events.items[i].start_min = s_min;
          s_state.events.items[i].end_min = e_min;
          s_state.events.items[i].meta = 0;
        }
      } else {
        cnt = 0;
      }

      if (cnt > 0) {
        Tuple *t_ev_meta = dict_find(iter, MESSAGE_KEY_EventMeta);
        if (t_ev_meta && t_ev_meta->length > 0) {
          int32_t m_cnt = (t_ev_meta->length < (uint16_t)cnt) ? (int32_t)t_ev_meta->length : cnt;
          const uint8_t *m = t_ev_meta->value->data;
          for (int i = 0; i < m_cnt; i++) {
            s_state.events.items[i].meta = m[i];
          }
        }

        Tuple *t_ev_titles = dict_find(iter, MESSAGE_KEY_EventTitles);
        if (t_ev_titles && t_ev_titles->length > 0) {
          prv_parse_event_titles(t_ev_titles->value->cstring, t_ev_titles->length, (uint8_t)cnt);
        }
      }
    }

    s_state.events.count = (uint8_t)cnt;
    events_dirty = true;
  }

  // Persist cleared real events before demo preview overlays is_demo=true
  if (events_dirty) {
    horizon_state_save_events(&s_state);
  }

  if (settings_dirty || (events_dirty && s_state.events.count == 0)) {
    struct tm *t = localtime(&now);
    int now_min = t ? (t->tm_hour * 60 + t->tm_min) : 0;
    horizon_state_apply_demo_preview(&s_state, now_min);
  }

  if (settings_dirty) {
    horizon_state_save_settings(&s_state);
  }
  if (weather_dirty) {
    horizon_state_save_weather(&s_state);
  }

  prv_mark_dirty();
}

static void prv_inbox_dropped(AppMessageResult reason, void *context) {
  (void)context;
  APP_LOG(APP_LOG_LEVEL_WARNING, "Horizon inbox dropped: %d", (int)reason);
}

static void prv_outbox_failed(DictionaryIterator *iter, AppMessageResult reason, void *context) {
  (void)iter;
  (void)context;
  APP_LOG(APP_LOG_LEVEL_WARNING, "Horizon outbox failed: %d", (int)reason);
  if (reason == APP_MSG_BUSY || reason == APP_MSG_SEND_TIMEOUT) {
    prv_schedule_refresh_retry();
  }
}

static void prv_tap_handler(AccelAxisType axis, int32_t direction) {
  (void)axis;
  (void)direction;
  if (!s_state.settings.flick_enabled) return;
  prv_cycle_mode(1);
}

static void prv_tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  (void)units_changed;

  // tick_timer_service_subscribe fires synchronously on launch; skip chimes & duplicate JS refresh
  if (!s_initial_tick_seen) {
    s_initial_tick_seen = true;
    prv_mark_dirty();
    return;
  }

#if !defined(PBL_PLATFORM_APLITE)
  bool was_quiet = s_state.quiet_time;
  s_state.quiet_time = quiet_time_is_active();
  if (was_quiet != s_state.quiet_time) {
#if defined(HORIZON_HAS_TOUCH)
    prv_sync_touch_subscription();
#endif
    // Fetch fresh weather & calendar immediately when waking from Quiet Time
    if (was_quiet && !s_state.quiet_time && s_state.bt_connected) {
      prv_request_js_refresh();
    }
  }
#endif

  // Optional subtle hourly chime (automatically silenced during Quiet Time)
  if (tick_time->tm_min == 0 && s_state.settings.hourly_chime && !s_state.quiet_time) {
    vibes_short_pulse();
  }

  if ((tick_time->tm_min % 5) == 0) {
    if (s_state.mode == HORIZON_MODE_THIRD) {
      horizon_state_refresh_health_detail(&s_state);
    } else {
      horizon_state_refresh_health_summary(&s_state);
    }
  }

  // Pause periodic radio syncs overnight during Quiet Time to save watch & phone battery
  if ((tick_time->tm_min % WEATHER_REFRESH_MINUTES) == 0 &&
      s_state.bt_connected && !s_state.quiet_time) {
    prv_request_js_refresh();
  }

  prv_mark_dirty();
}

static void prv_battery_handler(BatteryChargeState charge) {
  s_state.battery = charge;
  prv_mark_dirty();
}

static void prv_bt_debounce_cb(void *data) {
  (void)data;
  s_bt_debounce_timer = NULL;

  bool connected = s_state.bt_connected;
  if (connected == s_bt_settled_connected) {
    return;
  }
  s_bt_settled_connected = connected;

  if (!connected) {
    prv_cancel_refresh_retry();
    if (s_state.settings.bt_vibe && !s_state.quiet_time) {
      vibes_double_pulse();
    }
  } else if (!s_state.quiet_time) {
    prv_request_js_refresh();
  }
}

static void prv_connection_handler(bool connected) {
  s_state.bt_connected = connected;
  if (s_bt_debounce_timer) {
    app_timer_cancel(s_bt_debounce_timer);
    s_bt_debounce_timer = NULL;
  }
  if (connected != s_bt_settled_connected) {
    s_bt_debounce_timer = app_timer_register(BT_DEBOUNCE_MS, prv_bt_debounce_cb, NULL);
  }
  prv_mark_dirty();
}

#if defined(PBL_HEALTH)
static void prv_health_handler(HealthEventType event, void *context) {
  (void)context;
  // Ignore frequent HealthEventMovementUpdate to avoid redrawing every few seconds while walking
  if (event == HealthEventSignificantUpdate) {
    if (s_state.mode == HORIZON_MODE_THIRD) {
      horizon_state_refresh_health_detail(&s_state);
    } else {
      horizon_state_refresh_health_summary(&s_state);
    }
    prv_mark_dirty();
  }
}
#endif

#if !defined(PBL_PLATFORM_APLITE)
static void prv_unobstructed_change(AnimationProgress progress, void *context) {
  (void)progress;
  (void)context;
  prv_mark_dirty();
}

static void prv_unobstructed_did_change(void *context) {
  (void)context;
  prv_mark_dirty();
}
#endif

static void prv_canvas_update_proc(Layer *layer, GContext *ctx) {
  horizon_draw_watchface(ctx, layer, &s_state);
}

static void prv_window_load(Window *window) {
  Layer *window_layer = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(window_layer);

  s_canvas_layer = layer_create(bounds);
  layer_set_update_proc(s_canvas_layer, prv_canvas_update_proc);
  layer_add_child(window_layer, s_canvas_layer);

#if !defined(PBL_PLATFORM_APLITE)
  UnobstructedAreaHandlers handlers = {
    .change = prv_unobstructed_change,
    .did_change = prv_unobstructed_did_change
  };
  unobstructed_area_service_subscribe(handlers, NULL);
#endif
}

static void prv_window_unload(Window *window) {
  (void)window;
#if !defined(PBL_PLATFORM_APLITE)
  unobstructed_area_service_unsubscribe();
#endif
  layer_destroy(s_canvas_layer);
  s_canvas_layer = NULL;
}

static void prv_init(void) {
  s_initial_tick_seen = false;
  s_refresh_retries = 0;
  horizon_state_init(&s_state);
  s_bt_settled_connected = s_state.bt_connected;

  s_window = window_create();
  if (!s_window) {
    return;
  }
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = prv_window_load,
    .unload = prv_window_unload,
  });
  window_stack_push(s_window, true);

  tick_timer_service_subscribe(MINUTE_UNIT, prv_tick_handler);
  battery_state_service_subscribe(prv_battery_handler);
  connection_service_subscribe((ConnectionHandlers) {
    .pebble_app_connection_handler = prv_connection_handler
  });
  prv_sync_flick_subscription();

#if defined(HORIZON_HAS_TOUCH)
  prv_sync_touch_subscription();
#endif

#if defined(PBL_HEALTH)
  health_service_events_subscribe(prv_health_handler, NULL);
#endif

  app_message_register_inbox_received(prv_inbox_received);
  app_message_register_inbox_dropped(prv_inbox_dropped);
  app_message_register_outbox_failed(prv_outbox_failed);
  AppMessageResult am_res = app_message_open(1024, 128);
  if (am_res != APP_MSG_OK) {
    am_res = app_message_open(768, 128);
  }
  if (am_res != APP_MSG_OK) {
    am_res = app_message_open(512, 64);
  }
  if (am_res != APP_MSG_OK) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "Horizon app_message_open failed: %d", (int)am_res);
  }
}

static void prv_deinit(void) {
  prv_cancel_mode_timers();
  prv_cancel_refresh_retry();
  if (s_bt_debounce_timer) {
    app_timer_cancel(s_bt_debounce_timer);
    s_bt_debounce_timer = NULL;
  }
  app_message_deregister_callbacks();
#if defined(HORIZON_HAS_TOUCH)
  if (s_touch_subscribed) {
    touch_service_unsubscribe();
    s_touch_subscribed = false;
  }
#endif
#if defined(PBL_HEALTH)
  health_service_events_unsubscribe();
#endif
  if (s_flick_subscribed) {
    accel_tap_service_unsubscribe();
    s_flick_subscribed = false;
  }
  connection_service_unsubscribe();
  battery_state_service_unsubscribe();
  tick_timer_service_unsubscribe();
  if (s_window) {
    window_destroy(s_window);
    s_window = NULL;
  }
}

int main(void) {
  prv_init();
  app_event_loop();
  prv_deinit();
}
