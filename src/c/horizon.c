#include <pebble.h>
#include <string.h>

#include "horizon_draw.h"
#include "horizon_state.h"

#define FLICK_REVERT_MS 25000
#define BADGE_HIDE_MS   4000
#define WEATHER_REFRESH_MINUTES 30

static Window *s_window;
static Layer *s_canvas_layer;
static HorizonState s_state;
static AppTimer *s_flick_revert_timer;
static AppTimer *s_badge_timer;

static void prv_mark_dirty(void) {
  if (s_canvas_layer) {
    layer_mark_dirty(s_canvas_layer);
  }
}

static void prv_request_js_refresh(void) {
  DictionaryIterator *iter = NULL;
  if (app_message_outbox_begin(&iter) == APP_MSG_OK && iter) {
    dict_write_int32(iter, MESSAGE_KEY_RequestRefresh, 1);
    app_message_outbox_send();
  }
}

static void prv_parse_event_titles(const char *packed, uint8_t count) {
  const char *p = packed;
  for (uint8_t i = 0; i < count && i < HORIZON_MAX_EVENTS; i++) {
    char *dst = s_state.events.items[i].title;
    size_t len = 0;
    while (*p != '\0' && *p != '|') {
      if (len < HORIZON_EVENT_TITLE_LEN - 1) {
        char c = *p;
        if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
        dst[len++] = c;
      }
      p++;
    }
    dst[len] = '\0';
    if (*p == '|') p++;
  }
}

static void prv_inbox_received(DictionaryIterator *iter, void *context) {
  (void)context;
  bool weather_dirty = false;
  bool events_dirty = false;
  bool settings_dirty = false;

  Tuple *t_temp = dict_find(iter, MESSAGE_KEY_WeatherTemp);
  if (t_temp) {
    s_state.weather.temp_c = (int16_t)t_temp->value->int32;
    s_state.weather.has_weather = true;
    s_state.weather.updated_at = time(NULL);
    weather_dirty = true;
  }

  Tuple *t_code = dict_find(iter, MESSAGE_KEY_WeatherCode);
  if (t_code) {
    s_state.weather.weather_code = (uint8_t)t_code->value->int32;
    weather_dirty = true;
  }

  Tuple *t_sr = dict_find(iter, MESSAGE_KEY_SunriseMin);
  if (t_sr) {
    s_state.weather.sunrise_min = (uint16_t)t_sr->value->int32;
    weather_dirty = true;
  }

  Tuple *t_ss = dict_find(iter, MESSAGE_KEY_SunsetMin);
  if (t_ss) {
    s_state.weather.sunset_min = (uint16_t)t_ss->value->int32;
    weather_dirty = true;
  }

  Tuple *t_precip = dict_find(iter, MESSAGE_KEY_PrecipData);
  if (t_precip && t_precip->length > 0) {
    size_t n = t_precip->length;
    if (n > HORIZON_PRECIP_HOURS) n = HORIZON_PRECIP_HOURS;
    memset(s_state.weather.precip, 0, sizeof(s_state.weather.precip));
    memcpy(s_state.weather.precip, t_precip->value->data, n);
    weather_dirty = true;
  }

  Tuple *t_ev_cnt = dict_find(iter, MESSAGE_KEY_EventCount);
  if (t_ev_cnt) {
    int32_t cnt = t_ev_cnt->value->int32;
    if (cnt < 0) cnt = 0;
    if (cnt > HORIZON_MAX_EVENTS) cnt = HORIZON_MAX_EVENTS;
    s_state.events.count = (uint8_t)cnt;

    Tuple *t_ev_times = dict_find(iter, MESSAGE_KEY_EventTimes);
    if (t_ev_times && t_ev_times->length >= (uint16_t)(cnt * 4)) {
      const uint8_t *b = t_ev_times->value->data;
      for (int i = 0; i < cnt; i++) {
        uint16_t s_min = (uint16_t)(b[i * 4] | (b[i * 4 + 1] << 8));
        uint16_t e_min = (uint16_t)(b[i * 4 + 2] | (b[i * 4 + 3] << 8));
        s_state.events.items[i].start_min = s_min;
        s_state.events.items[i].end_min = e_min;
      }
    }

    Tuple *t_ev_titles = dict_find(iter, MESSAGE_KEY_EventTitles);
    if (t_ev_titles) {
      prv_parse_event_titles(t_ev_titles->value->cstring, (uint8_t)cnt);
    }
    events_dirty = true;
  }

  Tuple *t_theme = dict_find(iter, MESSAGE_KEY_ConfigTheme);
  if (t_theme) {
    s_state.settings.theme = (uint8_t)t_theme->value->int32;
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
    if (!s_state.settings.flick_enabled) {
      s_state.mode = HORIZON_MODE_12H;
      s_state.show_mode_badge = false;
    }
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

  if (settings_dirty) {
    horizon_state_save_settings(&s_state);
  }
  if (weather_dirty) {
    horizon_state_save_weather(&s_state);
  }
  if (events_dirty) {
    horizon_state_save_events(&s_state);
  }

  prv_mark_dirty();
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
  s_state.mode = HORIZON_MODE_12H;
  s_state.show_mode_badge = false;
  prv_mark_dirty();
}

static void prv_tap_handler(AccelAxisType axis, int32_t direction) {
  (void)axis;
  (void)direction;
  if (!s_state.settings.flick_enabled) return;

  s_state.mode = (HorizonMode)((s_state.mode + 1) % 3);
  s_state.show_mode_badge = true;

  if (s_state.mode == HORIZON_MODE_THIRD) {
    horizon_state_refresh_health(&s_state);
  }

  if (s_flick_revert_timer) {
    app_timer_cancel(s_flick_revert_timer);
    s_flick_revert_timer = NULL;
  }
  if (s_badge_timer) {
    app_timer_cancel(s_badge_timer);
    s_badge_timer = NULL;
  }

  if (s_state.mode != HORIZON_MODE_12H) {
    s_flick_revert_timer = app_timer_register(FLICK_REVERT_MS, prv_flick_revert_cb, NULL);
  } else {
    s_badge_timer = app_timer_register(BADGE_HIDE_MS, prv_badge_timer_cb, NULL);
  }

  prv_mark_dirty();
}

static void prv_tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  (void)units_changed;

#if !defined(PBL_PLATFORM_APLITE)
  s_state.quiet_time = quiet_time_is_active();
#endif

  // Refresh health metrics every 5 minutes (lightweight)
  if ((tick_time->tm_min % 5) == 0) {
    horizon_state_refresh_health(&s_state);
  }

  // Request fresh weather/calendar from phone every 30 minutes
  if ((tick_time->tm_min % WEATHER_REFRESH_MINUTES) == 0 && s_state.bt_connected) {
    prv_request_js_refresh();
  }

  prv_mark_dirty();
}

static void prv_battery_handler(BatteryChargeState charge) {
  s_state.battery = charge;
  prv_mark_dirty();
}

static void prv_connection_handler(bool connected) {
  bool was_connected = s_state.bt_connected;
  s_state.bt_connected = connected;

  if (was_connected && !connected && s_state.settings.bt_vibe && !s_state.quiet_time) {
    vibes_double_pulse();
  } else if (!was_connected && connected) {
    prv_request_js_refresh();
  }

  prv_mark_dirty();
}

#if defined(PBL_HEALTH)
static void prv_health_handler(HealthEventType event, void *context) {
  (void)context;
  if (event == HealthEventSignificantUpdate || event == HealthEventMovementUpdate) {
    horizon_state_refresh_health(&s_state);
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
  horizon_state_init(&s_state);

  s_window = window_create();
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
  accel_tap_service_subscribe(prv_tap_handler);

#if defined(PBL_HEALTH)
  health_service_events_subscribe(prv_health_handler, NULL);
#endif

  app_message_register_inbox_received(prv_inbox_received);
  app_message_open(512, 64);
}

static void prv_deinit(void) {
  if (s_flick_revert_timer) {
    app_timer_cancel(s_flick_revert_timer);
    s_flick_revert_timer = NULL;
  }
  if (s_badge_timer) {
    app_timer_cancel(s_badge_timer);
    s_badge_timer = NULL;
  }
#if defined(PBL_HEALTH)
  health_service_events_unsubscribe();
#endif
  accel_tap_service_unsubscribe();
  connection_service_unsubscribe();
  battery_state_service_unsubscribe();
  tick_timer_service_unsubscribe();
  window_destroy(s_window);
}

int main(void) {
  prv_init();
  app_event_loop();
  prv_deinit();
}
