# Publishing Horizon to the Rebble / Pebble Appstore

This checklist covers everything needed to submit **Horizon** (`build/pebble-horizon.pbw`) to the [Rebble Developer Portal](https://dev-portal.rebble.io/) or Pebble Appstore.

## 1. Build Verification

```sh
pebble clean && pebble build
```

Verify:
- Zero compiler warnings across all 7 platforms (`aplite`, `basalt`, `chalk`, `diorite`, `emery`, `flint`, `gabbro`).
- `aplite` RAM usage stays well below 24 KB.
- Fresh `build/pebble-horizon.pbw` is produced.

## 2. Store Listing Copy

- **App Name:** Horizon
- **Category:** Watchfaces
- **Short Description:**
  > Unified solar arc, hourly rain wave, and calendar agenda watchface for every Pebble.
- **Full Description:**
  > **Horizon** layers the three rhythms of your day—daylight, weather, and schedule—onto a single calm horizontal timeline below the clock.
  >
  > **Highlights**
  > - **Unified Horizon Timeline:** Watch the sun travel across a dotted solar arc with subtle daylight shading, daily low–high temp, glanceable daily steps, and sunrise/sunset telemetry; see hourly rain probability roll in as a sky-blue wave; and spot Personal, Work, and double-booked meetings stacked cleanly across up to 3 collision-free lanes.
  > - **Custom Weather Icons & Moon Phase:** Pixel-sharp vector weather icons sit right beside the temperature—automatically switching to your real astronomical moon phase on clear nights.
  > - **Contextual Smart Pill:** Automatically surfaces what matters most right now—Bluetooth disconnect alerts, active or imminent meeting countdowns (with `+1` double-booking conflict alerts), rain within 3 hours, all-day events, upcoming sunset/sunrise, or daily steps.
  > - **Customizable Typography & Haptics:** Pick from **Bold Modern**, **Thin Editorial**, or **Classic Pebble (LECO)** clock fonts, plus an optional Quiet-Time-aware **Hourly Chime**.
  > - **Touch & Wrist-Flick Modes:** Tap the lower half or swipe left/right on touch-capable Pebbles (`emery` / `gabbro`)—or flick your wrist on any Pebble—to switch between **12H Horizon**, **Agenda** (next 3–4 upcoming timed & all-day events), **24H Full Day**, and **Hourly Step Pace** (`PBL_HEALTH`) or **6H Zoom** (`aplite`). Pick your resting Default View and auto-revert or stay behavior in Settings.
  > - **Zero-API-Key Live Weather:** Uses Open-Meteo directly from your phone via GPS (with offline last-location fallback) or built-in multi-result city search.
  > - **Multi-Calendar iCal (`.ics`) Sync:** Combine up to 4 feeds (e.g., Personal + Work) from Google Calendar secret iCal links, Apple iCloud (`webcal://`), Fastmail, or Outlook—automatically merged, deduplicated, and cleaned up with all-day and daily/weekly/monthly/yearly recurrence support.
  > - **6 Curated Color Themes × Light & Dark:** Pick from **Horizon**, **Forest**, **Ocean**, **Slate**, **Monochrome**, and **Sunset** (each with hand-tuned Light Paper and Dark Night palettes), paired with Light, Dark, Auto (Quiet Time), or Auto (Sunrise / Sunset) modes.
  > - **Built for Every Pebble:** Native responsive layouts for Pebble Classic/Steel (`aplite`), Pebble Time/Time Steel (`basalt`), Pebble Time Round (`chalk`), Pebble 2 (`diorite`), Pebble Time 2 / Core Time 2 (`emery`), Core 2 Duo (`flint`), and Pebble Round 2 (`gabbro`), including Quick View (`unobstructed_area`) support.
  >
  > **Privacy**
  > No accounts, no API keys, and no third-party servers. Weather is fetched directly from Open-Meteo and your optional `.ics` calendar is parsed locally on your phone.

- **Release Notes (v1.0.0):**
  > Initial release of Horizon: unified solar arc with daylight shading, hourly precipitation wave, multi-calendar iCal (`.ics`) timeline with 3-lane overlap handling, custom vector weather & moon phase icons, contextual smart pill, customizable clock typography, Quiet-Time-aware haptics & battery-saving radio/sensor management, touch & wrist-flick modes (12H, Agenda, 24H, Steps), 6 color themes × Light/Dark, and native support for all 7 Pebble hardware platforms.

## 3. Store Assets Included in `store/`

| Asset | File | Dimensions |
| --- | --- | --- |
| Appstore Icon | `store/icon_144.png` | 144 × 144 PNG |
| Hero Banner | `store/banner_720x320.png` | 720 × 320 PNG |
| Watch Menu Icon | `resources/images/menu_icon.png` | 25 × 25 PNG (bundled in `.pbw`) |
| Platform Screenshots | `store/screenshots/<platform>_*.png` | Native per-platform captures (`<platform>_` prefix for `pebble publish`) |

## 4. Publishing via Pebble CLI

```sh
pebble publish \
  --pbw build/pebble-horizon.pbw \
  --no-gif-all-platforms \
  --non-interactive \
  --is-published \
  --name "Horizon" \
  --version "1.0.0" \
  --source "https://github.com/alechudson/pebble-horizon" \
  --screenshots store/screenshots/*.png
```

## 5. Pre-Upload Smoke Test Checklist

- [x] Install `build/pebble-horizon.pbw` on a physical Pebble (`emery`).
- [x] Open Settings in the Pebble/Rebble/Core phone app and test City Search + Save & Sync.
- [x] Test **Auto (Quiet Time)** and **Auto (Sunrise / Sunset)** themes.
- [x] Test pasting real `.ics` calendar feeds (including multi-calendar sync).
- [x] Verify wrist-flick / touch cycles `12H → Agenda → 24H → Steps` and auto-reverts after 15s.
- [x] Verify Quick View timeline peek reflows cleanly without clipping.
- [x] Confirm Bluetooth disconnect alert and Hourly Chime respect Quiet Time.
