#include <pebble.h>
#include <string.h>
#include "settings.h"

Settings settings;
DynamicSettings dynamicSettings;

void Settings_init() {
  Settings_loadFromStorage();
}

void Settings_deinit() {
  Settings_saveToStorage();
}

// These defaults must match the defaultValue entries in src/pkjs/config.json,
// so the watch looks the same before and after the settings page is first saved.
static void set_defaults() {
  memset(&settings, 0, sizeof(settings));

  settings.timeColor = GColorBlack;
  settings.timeBgColor = GColorWhite;
  settings.sidebarColor = GColorBlack;
  settings.sidebarTextColor = GColorWhite;

  settings.leadingZeroMode = LEADING_ZERO_GHOST;
  settings.shadow = 16;
  settings.secondsMode = SECONDS_ALWAYS;

  settings.languageId = 0;

  settings.btVibe = false;
  settings.hourlyVibe = NO_VIBE;

  settings.widgets[0] = DATE;
  settings.widgets[1] = WEATHER_CURRENT;
  settings.widgets[2] = STEP_COUNTER;
  settings.widgets[3] = EMPTY;
  settings.sidebarOnLeft = false;
  settings.useLargeFonts = false;
  settings.activateDisconnectIcon = true;

  settings.useMetric = false;

  settings.showBatteryPct = true;
  settings.disableAutobattery = false;

  strncpy(settings.altclockName, "ALT", sizeof(settings.altclockName));
  settings.altclockOffset = 0;

  settings.healthUseDistance = false;
  settings.healthUseRestfulSleep = false;
  settings.decimalSeparator = '.';
}

void Settings_loadFromStorage() {
  set_defaults();

  if (persist_exists(SETTINGS_PERSIST_KEY) &&
      persist_exists(SETTINGS_VERSION_PERSIST_KEY) &&
      persist_read_int(SETTINGS_VERSION_PERSIST_KEY) == CURRENT_SETTINGS_VERSION) {
    persist_read_data(SETTINGS_PERSIST_KEY, &settings, sizeof(settings));
    settings.altclockName[sizeof(settings.altclockName) - 1] = '\0';
  }

  Settings_updateDynamicSettings();
}

void Settings_saveToStorage() {
  _Static_assert(sizeof(Settings) <= PERSIST_DATA_MAX_LENGTH, "settings struct is too large");

  persist_write_data(SETTINGS_PERSIST_KEY, &settings, sizeof(settings));
  persist_write_int(SETTINGS_VERSION_PERSIST_KEY, CURRENT_SETTINGS_VERSION);
}

void Settings_updateDynamicSettings() {
  dynamicSettings.weatherEnabled = false;
  dynamicSettings.secondsWidgetEnabled = false;
  dynamicSettings.enableAutoBatteryWidget = true;
  dynamicSettings.enableBeats = false;
  dynamicSettings.enableAltTimeZone = false;
  dynamicSettings.showLeadingZero = (settings.leadingZeroMode == LEADING_ZERO_SHOW);

  for (int i = 0; i < SIDEBAR_WIDGET_COUNT; i++) {
    switch (settings.widgets[i]) {
      case WEATHER_CURRENT:
      case WEATHER_FORECAST_TODAY:
      case WEATHER_UV_INDEX:
        dynamicSettings.weatherEnabled = true;
        break;
      case SECONDS:
        dynamicSettings.secondsWidgetEnabled = true;
        break;
      case BATTERY_METER:
        // a permanent battery widget makes the automatic one redundant
        dynamicSettings.enableAutoBatteryWidget = false;
        break;
      case BEATS:
        dynamicSettings.enableBeats = true;
        break;
      case ALT_TIME_ZONE:
        dynamicSettings.enableAltTimeZone = true;
        break;
      default:
        break;
    }
  }

  // if the sidebar is black, use inverted colors for icons
  if (gcolor_equal(settings.sidebarColor, GColorBlack)) {
    dynamicSettings.iconFillColor = GColorBlack;
    dynamicSettings.iconStrokeColor = settings.sidebarTextColor;
  } else {
    dynamicSettings.iconFillColor = GColorWhite;
    dynamicSettings.iconStrokeColor = GColorBlack;
  }
}
