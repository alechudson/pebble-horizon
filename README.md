# Horizon (`pebble-horizon`)

A unified solar, precipitation, and agenda watchface for Pebble e-paper smartwatches—layering your sun arc, hourly rain wave, calendar bars, and live solar-anchored `NOW` cursor onto a single horizontal timeline.

## Features

- **Unified Horizon Timeline:** Plots astronomical sunrise/sunset (past vs. remaining daylight dots with subtle sky stipple, daily low–high temp, glanceable daily steps, and sunrise/sunset telemetry), cosine-interpolated hourly precipitation probability, and collision-free stacked calendar lanes (up to 3 lanes for Personal, Work, and double-booked overlaps).
- **Vector Weather & Astronomical Moon Phase:** Draws pixel-sharp custom weather icons right beside the temperature in the top bar—including a real computed moon phase on clear nights.
- **Solar-Anchored `NOW` Cursor:** Rides directly along the sun's live position on the daytime solar arc (and rests calmly on the horizon at night) so you can feel how much daylight remains at a glance.
- **Contextual Smart Pill:** Automatically surfaces the highest-priority status below the clock—Bluetooth disconnect alerts, active/imminent calendar countdowns (with `+N` conflict badges when double-booked), upcoming rain alerts, all-day events, sunrise/sunset milestones, or daily steps.
- **Selectable Clock Styles & Quiet-Time-Aware Chime:** Choose **Bold Modern**, **Thin Editorial**, or **Classic Pebble (LECO)** typography, plus optional subtle **Hourly Chime** and Bluetooth disconnect alerts (both automatically silenced during Quiet Time).
- **Touch & Wrist-Flick Modes:** On touch-capable Pebbles (`emery` / `gabbro`), **tap the lower half or swipe left/right** to switch views—or flick your wrist on any Pebble—to cycle between **12H Horizon**, **Agenda** (next 3–4 upcoming timed & all-day events), **24H Full Day**, and **Hourly Step Pace** (`PBL_HEALTH` watches) or **6H Zoom** (`aplite`). Choose your resting **Default View** and whether modes auto-revert after 15s or stay until toggled.
- **Zero-API-Key Live Weather:** Fetches current conditions, daily high/low, 36-hour precipitation probability, and sunrise/sunset directly via [Open-Meteo](https://open-meteo.com/) using phone GPS (with cached last-location fallback) or built-in multi-result city search.
- **Multi-Calendar iCal (`.ics`) Sync:** Add up to 4 Google Calendar, Apple iCloud (`webcal://`), Fastmail, or Outlook `.ics` feeds (e.g., Personal + Work) in the self-contained mobile settings page; supports up to 10 merged/deduplicated events including all-day events, daily/weekly/monthly/yearly recurrences, `INTERVAL`, `EXDATE`, `DURATION`, and automatic cleanup of noisy prefixes (`Maybe:`, `Re:`, `Fwd:`, `Invitation:`).
- **6 Curated Color Themes × Light & Dark:** Choose from **Horizon**, **Forest**, **Ocean**, **Slate**, **Monochrome**, and **Sunset**—each with dedicated Light Paper and Dark Night e-paper palettes—paired with **Auto (Quiet Time)**, **Auto (Sunrise / Sunset)**, **Light Paper**, or **Dark Night** polarity.
- **Pebble-Native Polish & Battery Efficiency:** Persistent flash caching with automatic midnight/staleness rollover, minute-only redraws, Quiet-Time suspension of overnight radio syncs & touch digitizer, dynamic accelerometer/touch subscription management, Quick View (`unobstructed_area`) layout reflow, and Quiet-Time-aware Bluetooth disconnect alerts.

## Supported Platforms

Builds cleanly with zero compiler warnings for all 7 Pebble hardware generations:
- `aplite` (Pebble Classic / Steel)
- `basalt` (Pebble Time / Time Steel)
- `chalk` (Pebble Time Round)
- `diorite` (Pebble 2)
- `emery` (Pebble Time 2 / Core Time 2)
- `flint` (Core 2 Duo)
- `gabbro` (Pebble Round 2)

## Building & Running

```sh
pebble build                            # compile build/pebble-horizon.pbw for all platforms
pebble install --emulator basalt        # run in the Pebble Time emulator
pebble emu-app-config --emulator basalt # open the mobile settings page
pebble emu-tap --emulator basalt        # simulate a wrist flick
pebble install --phone <YOUR_PHONE_IP>  # install onto a physical Pebble
```

See [PUBLISHING.md](PUBLISHING.md) for Rebble / Pebble Appstore submission assets, listing copy, and release checklist.

## Project Layout

```
src/c/
  horizon.c          Watchface lifecycle, AppMessage sync, wrist flick & Quiet Time handlers
  horizon_state.c    Persistent flash cache, staleness rollover, HealthService & smart pill logic
  horizon_draw.c     Responsive 1-bit & 64-color e-paper rendering engine
src/pkjs/
  index.js           Open-Meteo weather/solar sync, GPS caching & AppMessage packing
  ics.js             Lightweight RFC 5545 iCalendar (.ics) parser
  config.js          Self-contained mobile settings page with multi-city geocoding
resources/images/
  menu_icon.png      25x25 Pebble watchface picker icon
store/
  icon_144.png       144x144 Appstore icon
  banner_720x320.png 720x320 Appstore hero banner
  screenshots/       Native per-platform Appstore screenshots
package.json         Pebble metadata, target platforms, resources & message keys
```

## License

[MIT](LICENSE)
