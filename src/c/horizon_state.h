#pragma once

#include <pebble.h>

#define HORIZON_MAX_EVENTS 6
#define HORIZON_EVENT_TITLE_LEN 18
#define HORIZON_PRECIP_HOURS 36

#define PERSIST_KEY_SETTINGS 100
#define PERSIST_KEY_WEATHER  101
#define PERSIST_KEY_EVENTS   102

typedef enum {
  HORIZON_THEME_LIGHT = 0,
  HORIZON_THEME_DARK = 1,
  HORIZON_THEME_AUTO_QT = 2
} HorizonTheme;

typedef enum {
  HORIZON_MODE_12H = 0,
  HORIZON_MODE_24H = 1,
  HORIZON_MODE_THIRD = 2  // Steps pace on PBL_HEALTH, 6H zoom on non-health
} HorizonMode;

typedef struct {
  uint8_t version;
  uint8_t theme;          // HorizonTheme
  bool use_celsius;
  bool flick_enabled;
  bool bt_vibe;
  bool demo_events;
} HorizonSettings;

typedef struct {
  uint8_t version;
  int16_t temp_c;
  uint8_t weather_code;
  bool has_weather;
  uint16_t sunrise_min;
  uint16_t sunset_min;
  uint8_t precip[HORIZON_PRECIP_HOURS];  // 0..100% for today 0..23 & tomorrow 0..11
  time_t updated_at;
} HorizonWeather;

typedef struct {
  uint16_t start_min;  // minutes since today's local midnight (0..2160)
  uint16_t end_min;
  char title[HORIZON_EVENT_TITLE_LEN];
} HorizonEvent;

typedef struct {
  uint8_t version;
  uint8_t count;
  HorizonEvent items[HORIZON_MAX_EVENTS];
} HorizonEvents;

typedef struct {
  HorizonSettings settings;
  HorizonWeather weather;
  HorizonEvents events;

  // Live runtime state
  HorizonMode mode;
  bool show_mode_badge;
  bool bt_connected;
  bool quiet_time;
  BatteryChargeState battery;
  int32_t steps_today;
  int32_t heart_rate;
  uint16_t hourly_steps[24];
  uint16_t max_hourly_steps;
} HorizonState;

void horizon_state_init(HorizonState *state);
void horizon_state_save_settings(const HorizonState *state);
void horizon_state_save_weather(const HorizonState *state);
void horizon_state_save_events(const HorizonState *state);
void horizon_state_refresh_health(HorizonState *state);
void horizon_state_apply_demo_preview(HorizonState *state, int now_min);

bool horizon_state_is_dark(const HorizonState *state);
int horizon_state_display_temp(const HorizonState *state);
uint8_t horizon_state_precip_at_minute(const HorizonState *state, int minute_of_day);
const char *horizon_state_weather_label(uint8_t wmo_code);
void horizon_state_format_pill(const HorizonState *state, const struct tm *now_tm,
                               char *out_buf, size_t out_size, bool *out_urgent);
