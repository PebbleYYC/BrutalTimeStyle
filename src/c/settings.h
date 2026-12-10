#pragma once
#include <pebble.h>
#include "sidebar_widgets.h"

// Bump this whenever the layout of the Settings struct changes.
// Stored settings with a different version are ignored (defaults are used
// until the user saves the settings page again).
#define CURRENT_SETTINGS_VERSION 8

// persistent storage keys
#define SETTINGS_PERSIST_KEY 100
#define SETTINGS_VERSION_PERSIST_KEY 4

#ifdef PBL_PLATFORM_EMERY
  #define SIDEBAR_WIDGET_COUNT 4
#else
  #define SIDEBAR_WIDGET_COUNT 3
#endif
// storage always holds 4 slots so the struct is identical on every platform
#define SIDEBAR_WIDGET_SLOTS 4

typedef enum {
  NO_VIBE = 0,
  VIBE_EVERY_HOUR = 1,
  VIBE_EVERY_HALF_HOUR = 2
} VibeIntervalType;

typedef enum {
  LEADING_ZERO_GHOST = 0, // Brutal style: the zero is only drawn as a dithered shadow
  LEADING_ZERO_SHOW  = 1, // the zero is drawn like any other digit
  LEADING_ZERO_HIDE  = 2  // no zero at all, not even the shadow
} LeadingZeroMode;

// "Seconds" setting: SECONDS_ALWAYS updates every second, any positive
// value means "update every second for this many seconds after a wrist shake"
#define SECONDS_ALWAYS (-1)

typedef struct {
  // colors
  GColor timeColor;
  GColor timeBgColor;
  GColor sidebarColor;
  GColor sidebarTextColor;

  // clock
  uint8_t leadingZeroMode;   // LeadingZeroMode
  uint8_t shadow;            // dither strength of the Brutal digit shadow, 0 = off
  int16_t secondsMode;       // SECONDS_ALWAYS or shake duration in seconds

  // general
  uint8_t languageId;

  // vibration
  bool btVibe;
  uint8_t hourlyVibe;        // VibeIntervalType

  // sidebar
  uint8_t widgets[SIDEBAR_WIDGET_SLOTS];
  bool sidebarOnLeft;
  bool useLargeFonts;
  bool activateDisconnectIcon;

  // weather widgets
  bool useMetric;

  // battery widget
  bool showBatteryPct;
  bool disableAutobattery;

  // alternate time zone widget
  char altclockName[8];
  int8_t altclockOffset;

  // health widgets
  bool healthUseDistance;
  bool healthUseRestfulSleep;
  char decimalSeparator;
} Settings;

// Values derived from the settings above (recomputed on every change)
typedef struct {
  bool weatherEnabled;          // a weather widget is on the sidebar
  bool secondsWidgetEnabled;    // the seconds widget is on the sidebar
  bool enableAutoBatteryWidget;
  bool enableBeats;
  bool enableAltTimeZone;
  bool showLeadingZero;         // convenience: leadingZeroMode == LEADING_ZERO_SHOW

  GColor iconFillColor;
  GColor iconStrokeColor;
} DynamicSettings;

extern Settings settings;
extern DynamicSettings dynamicSettings;

void Settings_init();
void Settings_deinit();
void Settings_loadFromStorage();
void Settings_saveToStorage();
void Settings_updateDynamicSettings();
