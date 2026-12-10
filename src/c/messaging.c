#include <pebble.h>
#include <stdlib.h>
#include <string.h>
#include "weather.h"
#include "settings.h"
#include "messaging.h"

static void (*message_processed_callback)(bool settings_changed);

static void inbox_received_callback(DictionaryIterator *iterator, void *context);
static void inbox_dropped_callback(AppMessageResult reason, void *context);
static void outbox_failed_callback(DictionaryIterator *iterator, AppMessageResult reason, void *context);

void messaging_requestNewWeatherData() {
  // any message from the watch is treated as a weather request by the phone
  DictionaryIterator *iter;
  if (app_message_outbox_begin(&iter) != APP_MSG_OK) {
    return;
  }
  dict_write_uint8(iter, MESSAGE_KEY_RequestWeather, 1);
  app_message_outbox_send();
}

void messaging_init(void (*processed_callback)(bool settings_changed)) {
  message_processed_callback = processed_callback;

  app_message_register_inbox_received(inbox_received_callback);
  app_message_register_inbox_dropped(inbox_dropped_callback);
  app_message_register_outbox_failed(outbox_failed_callback);

  app_message_open(512, 64);
}

/*
 * Clay sends toggles and sliders as integers but selects as strings, and the
 * type has changed between versions of this face. Read either.
 */
static bool read_int(DictionaryIterator *iter, uint32_t key, int32_t *out) {
  Tuple *t = dict_find(iter, key);
  if (t == NULL) {
    return false;
  }

  switch (t->type) {
    case TUPLE_CSTRING:
      *out = atoi(t->value->cstring);
      return true;
    case TUPLE_INT:
    case TUPLE_UINT:
      switch (t->length) {
        case 1:  *out = (t->type == TUPLE_INT) ? t->value->int8  : t->value->uint8;  break;
        case 2:  *out = (t->type == TUPLE_INT) ? t->value->int16 : t->value->uint16; break;
        default: *out = t->value->int32; break;
      }
      return true;
    default:
      return false;
  }
}

#define READ_INT(KEY, TARGET, CAST) \
  if (read_int(iterator, MESSAGE_KEY_##KEY, &v)) { TARGET = (CAST)v; changed = true; }

#define READ_COLOR(KEY, TARGET) \
  if (read_int(iterator, MESSAGE_KEY_##KEY, &v)) { TARGET = GColorFromHEX(v); changed = true; }

static void inbox_received_callback(DictionaryIterator *iterator, void *context) {
  int32_t v;
  Tuple *t;

  /* ---------- weather ---------- */
  bool weatherDataUpdated = false;

  if (read_int(iterator, MESSAGE_KEY_WeatherTemperature, &v)) {
    Weather_weatherInfo.currentTemp = v;
    weatherDataUpdated = true;
  }
  if (read_int(iterator, MESSAGE_KEY_WeatherCondition, &v)) {
    Weather_setCurrentCondition(v);
    weatherDataUpdated = true;
  }
  if (read_int(iterator, MESSAGE_KEY_WeatherUVIndex, &v)) {
    Weather_weatherInfo.currentUVIndex = v;
    weatherDataUpdated = true;
  }
  if (read_int(iterator, MESSAGE_KEY_WeatherForecastCondition, &v)) {
    Weather_setForecastCondition(v);
    weatherDataUpdated = true;
  }
  if (read_int(iterator, MESSAGE_KEY_WeatherForecastHighTemp, &v)) {
    Weather_weatherInfo.todaysHighTemp = v;
    weatherDataUpdated = true;
  }
  if (read_int(iterator, MESSAGE_KEY_WeatherForecastLowTemp, &v)) {
    Weather_weatherInfo.todaysLowTemp = v;
    weatherDataUpdated = true;
  }

  if (weatherDataUpdated) {
    Weather_weatherInfo.last_updated = time(NULL);
    Weather_saveData();
  }

  /* ---------- settings ---------- */
  bool changed = false;
  bool weatherWasEnabled = dynamicSettings.weatherEnabled;

  READ_COLOR(SettingColorTime,        settings.timeColor);
  READ_COLOR(SettingColorBG,          settings.timeBgColor);
  READ_COLOR(SettingColorSidebar,     settings.sidebarColor);
  READ_COLOR(SettingSidebarTextColor, settings.sidebarTextColor);

  READ_INT(SettingLeadingZero,    settings.leadingZeroMode, uint8_t);
  READ_INT(SettingShadow,         settings.shadow,          uint8_t);
  READ_INT(SettingSeconds,        settings.secondsMode,     int16_t);
  READ_INT(SettingLanguageID,     settings.languageId,      uint8_t);

  READ_INT(SettingBluetoothVibe,  settings.btVibe,          bool);
  READ_INT(SettingHourlyVibe,     settings.hourlyVibe,      uint8_t);

  READ_INT(SettingWidget0ID,      settings.widgets[0],      uint8_t);
  READ_INT(SettingWidget1ID,      settings.widgets[1],      uint8_t);
  READ_INT(SettingWidget2ID,      settings.widgets[2],      uint8_t);
  READ_INT(SettingWidget3ID,      settings.widgets[3],      uint8_t);
  READ_INT(SettingSidebarOnLeft,  settings.sidebarOnLeft,   bool);
  READ_INT(SettingUseLargeFonts,  settings.useLargeFonts,   bool);
  READ_INT(SettingDisconnectIcon, settings.activateDisconnectIcon, bool);

  READ_INT(SettingUseMetric,          settings.useMetric,          bool);
  READ_INT(SettingShowBatteryPct,     settings.showBatteryPct,     bool);
  READ_INT(SettingDisableAutobattery, settings.disableAutobattery, bool);

  READ_INT(SettingAltClockOffset,     settings.altclockOffset,     int8_t);
  READ_INT(SettingHealthUseDistance,  settings.healthUseDistance,  bool);
  READ_INT(SettingHealthUseRestfulSleep, settings.healthUseRestfulSleep, bool);

  t = dict_find(iterator, MESSAGE_KEY_SettingAltClockName);
  if (t != NULL && t->type == TUPLE_CSTRING) {
    strncpy(settings.altclockName, t->value->cstring, sizeof(settings.altclockName) - 1);
    settings.altclockName[sizeof(settings.altclockName) - 1] = '\0';
    changed = true;
  }

  t = dict_find(iterator, MESSAGE_KEY_SettingDecimalSep);
  if (t != NULL) {
    if (t->type == TUPLE_CSTRING) {
      settings.decimalSeparator = t->value->cstring[0] ? t->value->cstring[0] : '.';
    } else {
      settings.decimalSeparator = (char)t->value->uint8;
    }
    changed = true;
  }

  // guard against out-of-range values (e.g. from an old settings page)
  if (settings.leadingZeroMode > LEADING_ZERO_HIDE) settings.leadingZeroMode = LEADING_ZERO_GHOST;
  if (settings.hourlyVibe > VIBE_EVERY_HALF_HOUR)   settings.hourlyVibe = NO_VIBE;
  if (settings.languageId > 36)                     settings.languageId = 0;

  if (changed) {
    Settings_updateDynamicSettings();
    Settings_saveToStorage();

    // a weather widget was just added: fetch data instead of waiting
    if (dynamicSettings.weatherEnabled && !weatherWasEnabled) {
      messaging_requestNewWeatherData();
    }
  }

  if (changed || weatherDataUpdated) {
    message_processed_callback(changed);
  }
}

static void inbox_dropped_callback(AppMessageResult reason, void *context) {
  APP_LOG(APP_LOG_LEVEL_ERROR, "Message dropped! Reason: %d", reason);
}

static void outbox_failed_callback(DictionaryIterator *iterator, AppMessageResult reason, void *context) {
  APP_LOG(APP_LOG_LEVEL_ERROR, "Outbox send failed! Reason: %d", reason);
}
