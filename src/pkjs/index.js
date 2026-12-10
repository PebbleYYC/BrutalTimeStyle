var Clay = require('pebble-clay');
var clayConfig = require('./config');
var messageKeys = require('message_keys');
var weather = require('./weather');

// We handle the settings page ourselves so the weather location can be
// resolved on the phone instead of being sent to the watch.
var clay = new Clay(clayConfig, null, { autoHandleEvents: false });

// widget ids that need weather data (see SidebarWidgetType in sidebar_widgets.h)
var WEATHER_WIDGETS = ['7', '8', '13'];

function readClaySettings() {
  try {
    return JSON.parse(localStorage.getItem('clay-settings')) || {};
  } catch (e) {
    return {};
  }
}

function weatherWidgetSelected(s) {
  var keys = ['SettingWidget0ID', 'SettingWidget1ID', 'SettingWidget2ID', 'SettingWidget3ID'];
  for (var i = 0; i < keys.length; i++) {
    if (WEATHER_WIDGETS.indexOf(String(s[keys[i]])) !== -1) {
      return true;
    }
  }
  return false;
}

Pebble.addEventListener('showConfiguration', function() {
  Pebble.openURL(clay.generateUrl());
});

Pebble.addEventListener('webviewclosed', function(e) {
  if (!e || !e.response) {
    return;
  }

  // converts the page's values into an AppMessage and stores them in 'clay-settings'
  var dict;
  try {
    dict = clay.getSettings(e.response);
  } catch (err) {
    console.log('Settings page closed without saving');
    return;
  }
  delete dict[messageKeys.SettingWeatherLoc];

  var s = readClaySettings();
  localStorage.setItem('disable_weather', weatherWidgetSelected(s) ? 'no' : 'yes');

  Pebble.sendAppMessage(dict, function() {
    console.log('Settings sent to watch');
    weather.setLocation(s.SettingWeatherLoc, function() {
      weather.updateWeather();
    });
  }, function(err) {
    console.log('Failed to send settings: ' + JSON.stringify(err));
  });
});

Pebble.addEventListener('ready', function() {
  console.log('PebbleKit JS ready');
  if (localStorage.getItem('disable_weather') === null) {
    localStorage.setItem('disable_weather', weatherWidgetSelected(readClaySettings()) ? 'no' : 'yes');
  }
  weather.updateWeather();
});

// The watch only messages us to ask for fresh weather.
Pebble.addEventListener('appmessage', function() {
  localStorage.setItem('disable_weather', 'no');
  weather.updateWeather();
});
