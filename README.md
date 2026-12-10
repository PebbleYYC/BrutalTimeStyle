# BrutalTimeStyle

A Pebble watchface that puts the big, blocky clock from **[Brutal](https://github.com/ir33k/brutal)** (by irek) next to the configurable widget sidebar from **[Time Style](https://github.com/freakified/TimeStylePebble)** (by freakified). Made with the support of both authors.

Platforms: **Basalt** (Pebble Time / Time Steel) and **Emery** (Pebble Time 2, with a fourth sidebar slot).

## Features

**Clock (from Brutal)**
- Huge pixel digits, hours above minutes, with Brutal's dithered "ghost" shadow
- Leading zero on hours: shadow only (classic Brutal), shown, or hidden
- Adjustable shadow strength (0 turns it off)
- Shrinks smoothly when a Timeline Quick View peeks in

**Sidebar (from Time Style)**
- Left or right, any colors, normal or large text
- 3 widget slots (4 on Emery): Date, Battery, Current Weather, Weather Forecast, UV Index, Bluetooth Disconnect, Week Number, Seconds, Alternate Time Zone, Swatch .beat, Steps, Sleep, Heart Rate
- Automatic battery warning (charging or under 10%) and disconnect icon take over an empty or weather slot when needed
- Day and month names in 37 languages

**Weather** comes from [Open-Meteo](https://open-meteo.com) (no API key). Use GPS or type a city / `lat,lon` on the settings page. It is only fetched when a weather or UV widget is on the sidebar, and refreshed every 30 minutes.

**Vibrations**: on phone disconnect, and every hour or half-hour.

## Settings notes

- **Seconds widget**: "Every second" is the battery-hungry option. The "after shake" options only tick for a while after a wrist flick and show `:--` otherwise. The watch only wakes every second while seconds are actually showing.
- **Upgrading from 1.x**: stored settings from older versions are not carried over. Open the settings page and tap **Save** once; your old choices are still filled in on the page where the option still exists.

## Building

Requires the Pebble SDK (`pebble-tool`).

```sh
npm install        # installs pebble-clay
pebble build
pebble install --emulator emery
```

## Project layout

| Path | What it is |
|---|---|
| `src/c/main.c` | App setup, ticks, Bluetooth / battery events, weather refresh |
| `src/c/brutal_clock.c` | The Brutal clock renderer |
| `src/c/sidebar.c`, `sidebar_widgets.c` | Time Style sidebar layout and widgets |
| `src/c/settings.c`, `messaging.c` | Stored settings and the messages from the phone |
| `src/c/weather.c` | Cached weather data and icons |
| `src/pkjs/config.js` | Settings page (Clay) |
| `src/pkjs/index.js` | Phone side: settings page, weather requests |
| `src/pkjs/weather*.js` | Location lookup and Open-Meteo provider |

When adding a setting: add a message key to `package.json`, an item to `config.js`, a field to the `Settings` struct with a default in `settings.c`, and a line in `messaging.c`. Bump `CURRENT_SETTINGS_VERSION` if you change the struct.

## Credits and license

- Brutal © irek, https://github.com/ir33k/brutal
- Time Style © freakified, https://github.com/freakified/TimeStylePebble

MIT licensed, see `LICENSE`.
