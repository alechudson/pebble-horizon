# Horizon (`pebble-horizon`)

A unified solar, precipitation, and agenda watchface for Pebble e-paper smartwatches—layering your sun arc, hourly rain wave, calendar blocks, and live `NOW` cursor onto a single horizontal timeline.

## Features

- **Unified Horizon Timeline:** Plots astronomical sunrise/sunset (dotted solar arc), smooth cosine-interpolated hourly precipitation probability (Bayer-dithered rain wave), and calendar event blocks on one shared time axis.
- **Contextual Smart Pill:** Automatically surfaces the highest-priority status below the clock—Bluetooth disconnect alerts, active/imminent calendar countdowns, upcoming rain alerts, sunset milestones, or daily steps.
- **Wrist-Flick Zoom & Pace Modes:** Flick your wrist to cycle between **12H Horizon** (default), **24H Full Day**, and **Hourly Step Pace** (`PBL_HEALTH` watches) or **6H Zoom** (`aplite`), automatically reverting after 25 seconds.
- **Zero-API-Key Live Weather:** Fetches current conditions, 36-hour precipitation probability, and sunrise/sunset via [Open-Meteo](https://open-meteo.com/) using phone GPS or built-in city search.
- **iCal (`.ics`) Calendar Sync:** Paste any Google Calendar, iCloud, Fastmail, or Outlook `.ics` URL in the settings page to plot timed meetings (including daily/weekly recurrences) directly on the timeline.
- **Pebble-Native Polish:** Persistent flash caching for instant launch, automatic Dark Night mode during Quiet Time, Quick View (`unobstructed_area`) layout reflow, and optional Bluetooth disconnect vibration.

## Supported Platforms

Builds cleanly for all 7 Pebble hardware generations:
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

## Project Layout

```
src/c/
  horizon.c         Watchface lifecycle, AppMessage sync, wrist flick & Quiet Time handlers
  horizon_state.c   Persistent flash cache, HealthService sampling & smart pill logic
  horizon_draw.c    Responsive 1-bit & 64-color e-paper rendering engine
src/pkjs/
  index.js          Open-Meteo weather/solar sync & AppMessage packing
  ics.js            Lightweight RFC 5545 iCalendar (.ics) parser
  config.js         Self-contained mobile settings page with city geocoding
package.json        Pebble metadata, target platforms & message keys
```
