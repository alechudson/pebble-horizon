#pragma once

#include <pebble.h>

#define HORIZON_MAX_EVENTS 10
#define HORIZON_EVENT_TITLE_LEN 18
#define HORIZON_PRECIP_HOURS 36

#define HORIZON_EVENT_FLAG_ALLDAY 0x80
#define HORIZON_EVENT_CAL_MASK    0x03

#define PERSIST_KEY_SETTINGS 100
#define PERSIST_KEY_WEATHER  101
#define PERSIST_KEY_EVENTS   102

typedef enum {
  HORIZON_THEME_LIGHT = 0,
  HORIZON_THEME_DARK = 1,
  HORIZON_THEME_AUTO_QT = 2,
  HORIZON_THEME_AUTO_SOLAR = 3
} HorizonTheme;

typedef enum {
  HORIZON_PALETTE_HORIZON = 0,
  HORIZON_PALETTE_FOREST = 1,
  HORIZON_PALETTE_OCEAN = 2,
  HORIZON_PALETTE_SLATE = 3,
  HORIZON_PALETTE_MONO = 4,
  HORIZON_PALETTE_SUNSET = 5,
  HORIZON_PALETTE_COUNT = 6
} HorizonPaletteId;

typedef enum {
  HORIZON_CLOCK_MODERN = 0,
  HORIZON_CLOCK_THIN = 1,
  HORIZON_CLOCK_CLASSIC = 2,
  HORIZON_CLOCK_COUNT = 3
} HorizonClockStyle;

typedef enum {
  HORIZON_MODE_12H = 0,
  HORIZON_MODE_AGENDA = 1,
  HORIZON_MODE_24H = 2,
  HORIZON_MODE_THIRD = 3,  // Steps pace on PBL_HEALTH, 6H zoom on non-health
  HORIZON_MODE_COUNT = 4
} HorizonMode;

typedef struct {
  uint8_t version;
  uint8_t theme;          // HorizonTheme (polarity: Light/Dark/Auto)
  uint8_t palette;        // HorizonPaletteId (color theme)
  uint8_t clock_style;    // HorizonClockStyle (Modern/Thin/Classic LECO)
  uint8_t default_mode;   // HorizonMode resting screen
  bool auto_revert;       // Revert to default_mode after 15s
  bool touch_enabled;     // Tap/swipe lower half on touch hardware (emery/gabbro)
  bool show_steps;        // Show compact daily steps on the horizon sub-header
  bool hourly_chime;      // Subtle pulse on the hour (respects Quiet Time)
  bool use_celsius;
  bool flick_enabled;
  bool bt_vibe;
  bool demo_events;
} HorizonSettings;

typedef struct {
  uint8_t version;
  int16_t temp_c;
  int16_t temp_high_c;
  int16_t temp_low_c;
  bool has_high_low;
  uint8_t weather_code;
  bool has_weather;
  uint16_t sunrise_min;
  uint16_t sunset_min;
  uint8_t precip[HORIZON_PRECIP_HOURS];  // 0..100% starting at day_start midnight
  time_t updated_at;
  time_t day_start;                      // local midnight epoch for precip[0]
} HorizonWeather;

typedef struct {
  uint16_t start_min;  // minutes since day_start local midnight (0..2160)
  uint16_t end_min;
  uint8_t meta;        // bits 0..1 = cal_idx (0..3), bit 7 = HORIZON_EVENT_FLAG_ALLDAY
  char title[HORIZON_EVENT_TITLE_LEN];
} HorizonEvent;

typedef struct {
  uint8_t version;
  uint8_t count;
  bool is_demo;
  time_t day_start;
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
  bool location_missing;
  bool calendar_error;
  BatteryChargeState battery;
  int32_t steps_today;
  int32_t heart_rate;
  uint16_t hourly_steps[24];
  uint16_t max_hourly_steps;
} HorizonState;

static inline bool horizon_event_is_allday(const HorizonEvent *ev) {
  return (ev->meta & HORIZON_EVENT_FLAG_ALLDAY) != 0;
}

static inline uint8_t horizon_event_cal_idx(const HorizonEvent *ev) {
  return (uint8_t)(ev->meta & HORIZON_EVENT_CAL_MASK);
}

void horizon_state_init(HorizonState *state);
void horizon_state_save_settings(const HorizonState *state);
void horizon_state_save_weather(const HorizonState *state);
void horizon_state_save_events(const HorizonState *state);
void horizon_state_refresh_health_summary(HorizonState *state);
void horizon_state_refresh_health_detail(HorizonState *state);
void horizon_state_apply_demo_preview(HorizonState *state, int now_min);

bool horizon_state_has_fresh_weather(const HorizonState *state, time_t now);
bool horizon_state_events_valid_for_day(const HorizonState *state, time_t today);
bool horizon_state_events_valid_today(const HorizonState *state);
bool horizon_state_is_dark(const HorizonState *state, int now_min);
int horizon_state_convert_temp(const HorizonState *state, int16_t temp_c);
int horizon_state_display_temp(const HorizonState *state);
uint8_t horizon_state_precip_at_minute_for_day(const HorizonState *state, time_t today, int minute_of_day);
uint8_t horizon_state_precip_at_minute(const HorizonState *state, int minute_of_day);
const char *horizon_state_weather_label(uint8_t wmo_code);
void horizon_state_format_clock_min(int total_min, char *buf, size_t len);
void horizon_state_format_pill(const HorizonState *state, const struct tm *now_tm,
                               char *out_buf, size_t out_size, bool *out_urgent);
