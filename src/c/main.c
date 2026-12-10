#include <pebble.h>
#include <locale.h>
#include "settings.h"
#include "messaging.h"
#include "weather.h"
#include "sidebar.h"
#include "sidebar_widgets.h"
#include "brutal_clock.h"

// refresh weather when it is older than this
#define WEATHER_MAX_AGE (30 * 60)
// and don't ask the phone more often than this
#define WEATHER_RETRY_INTERVAL (10 * 60)

static Window *s_main_window;
static TimeUnits s_tick_units = 0;
static bool s_tap_subscribed = false;
static AppTimer *s_seconds_timer = NULL;
static time_t s_last_weather_request = 0;

static void tick_handler(struct tm *tick_time, TimeUnits units_changed);

/* ---------- weather ---------- */

static void maybe_request_weather() {
  if (!dynamicSettings.weatherEnabled || !connection_service_peek_pebble_app_connection()) {
    return;
  }
  time_t now = time(NULL);
  if (now - Weather_weatherInfo.last_updated < WEATHER_MAX_AGE ||
      now - s_last_weather_request < WEATHER_RETRY_INTERVAL) {
    return;
  }
  s_last_weather_request = now;
  messaging_requestNewWeatherData();
}

static void startup_weather_callback(void *data) {
  maybe_request_weather();
}

/* ---------- seconds (Seconds widget only) ---------- */

// Second ticks are only needed while the Seconds widget is visible and live.
static void update_tick_subscription() {
  TimeUnits wanted = SidebarWidgets_secondsLive ? SECOND_UNIT : MINUTE_UNIT;
  if (wanted != s_tick_units) {
    tick_timer_service_subscribe(wanted, tick_handler);
    s_tick_units = wanted;
  }
}

static void seconds_timeout(void *data) {
  s_seconds_timer = NULL;
  SidebarWidgets_secondsLive = false;
  update_tick_subscription();
  Sidebar_redraw();
}

static void tap_handler(AccelAxisType axis, int32_t direction) {
  SidebarWidgets_secondsLive = true;
  uint32_t ms = (uint32_t)settings.secondsMode * 1000;
  if (s_seconds_timer == NULL || !app_timer_reschedule(s_seconds_timer, ms)) {
    s_seconds_timer = app_timer_register(ms, seconds_timeout, NULL);
  }
  update_tick_subscription();

  time_t now = time(NULL);
  Sidebar_updateTime(localtime(&now));
  Sidebar_redraw();
}

static void update_seconds_mode() {
  bool shake_mode = dynamicSettings.secondsWidgetEnabled && settings.secondsMode > 0;

  if (shake_mode && !s_tap_subscribed) {
    accel_tap_service_subscribe(tap_handler);
    s_tap_subscribed = true;
  } else if (!shake_mode && s_tap_subscribed) {
    accel_tap_service_unsubscribe();
    s_tap_subscribed = false;
  }

  if (!shake_mode && s_seconds_timer != NULL) {
    app_timer_cancel(s_seconds_timer);
    s_seconds_timer = NULL;
  }

  if (dynamicSettings.secondsWidgetEnabled && settings.secondsMode == SECONDS_ALWAYS) {
    SidebarWidgets_secondsLive = true;
  } else if (s_seconds_timer == NULL) {
    SidebarWidgets_secondsLive = false;
  }

  update_tick_subscription();
}

/* ---------- events ---------- */

static void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  Sidebar_updateTime(tick_time);
  Sidebar_redraw();
  brutal_clock_tick(tick_time, units_changed);

  if (units_changed & MINUTE_UNIT) {
    if ((settings.hourlyVibe == VIBE_EVERY_HOUR && tick_time->tm_min == 0) ||
        (settings.hourlyVibe == VIBE_EVERY_HALF_HOUR && tick_time->tm_min % 30 == 0)) {
      vibes_short_pulse();
    }
    maybe_request_weather();
  }
}

static void app_connection_handler(bool connected) {
  if (!connected && settings.btVibe) {
    vibes_double_pulse();
  }
  if (connected) {
    // give the phone a moment before asking for weather
    app_timer_register(3000, startup_weather_callback, NULL);
  }
  Sidebar_redraw();
}

static void battery_handler(BatteryChargeState charge) {
  Sidebar_redraw();
}

static void unobstructed_change_handler(void *context) {
  GRect bounds = layer_get_unobstructed_bounds(window_get_root_layer(s_main_window));
  Sidebar_update_layout(bounds);
  brutal_clock_update_layout(bounds);
}

// called whenever the phone sent us something
static void message_processed(bool settings_changed) {
  if (settings_changed) {
    window_set_background_color(s_main_window, settings.timeBgColor);
    update_seconds_mode();

    GRect bounds = layer_get_unobstructed_bounds(window_get_root_layer(s_main_window));
    Sidebar_update_layout(bounds);
    brutal_clock_update_settings();
    brutal_clock_update_layout(bounds);

    // re-render the date strings (language may have changed)
    time_t now = time(NULL);
    Sidebar_updateTime(localtime(&now));
  }
  Sidebar_redraw();
}

/* ---------- lifecycle ---------- */

static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  window_set_background_color(window, settings.timeBgColor);

  brutal_clock_load(root);
  Sidebar_init(window);

  unobstructed_area_service_subscribe((UnobstructedAreaHandlers) {
    .did_change = unobstructed_change_handler
  }, NULL);

  GRect bounds = layer_get_unobstructed_bounds(root);
  Sidebar_update_layout(bounds);
  brutal_clock_update_layout(bounds);
}

static void window_unload(Window *window) {
  unobstructed_area_service_unsubscribe();
  Sidebar_deinit();
  brutal_clock_unload();
}

static void init() {
  setlocale(LC_ALL, "");

  Settings_init();
  Weather_init();
  messaging_init(message_processed);

  s_main_window = window_create();
  window_set_window_handlers(s_main_window, (WindowHandlers) {
    .load = window_load,
    .unload = window_unload,
  });
  window_stack_push(s_main_window, true);

  connection_service_subscribe((ConnectionHandlers) {
    .pebble_app_connection_handler = app_connection_handler
  });
  battery_state_service_subscribe(battery_handler);

  update_seconds_mode();

  time_t now = time(NULL);
  tick_handler(localtime(&now), MINUTE_UNIT | HOUR_UNIT | DAY_UNIT);

  // the phone's JS needs a few seconds to start
  app_timer_register(5000, startup_weather_callback, NULL);
}

static void deinit() {
  tick_timer_service_unsubscribe();
  if (s_tap_subscribed) accel_tap_service_unsubscribe();
  connection_service_unsubscribe();
  battery_state_service_unsubscribe();

  window_destroy(s_main_window);
  Weather_deinit();
  Settings_deinit();
}

int main() {
  init();
  app_event_loop();
  deinit();
}
