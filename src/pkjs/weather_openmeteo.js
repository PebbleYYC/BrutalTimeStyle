/* Open-Meteo weather provider (no API key needed). Temperatures are sent to
   the watch in Celsius; the watch converts to Fahrenheit if asked to. */

// icon codes, must match WeatherCondition in src/c/weather.h
var ICONS = {
  CLEAR_DAY           : 0,
  CLEAR_NIGHT         : 1,
  CLOUDY_DAY          : 2,
  HEAVY_RAIN          : 3,
  HEAVY_SNOW          : 4,
  LIGHT_RAIN          : 5,
  LIGHT_SNOW          : 6,
  PARTLY_CLOUDY_NIGHT : 7,
  PARTLY_CLOUDY       : 8,
  RAINING_AND_SNOWING : 9,
  THUNDERSTORM        : 10,
  WEATHER_GENERIC     : 11
};

function iconFor(code, isNight) {
  switch (code) {
    case 0:
      return isNight ? ICONS.CLEAR_NIGHT : ICONS.CLEAR_DAY;
    case 1: case 2:
      return isNight ? ICONS.PARTLY_CLOUDY_NIGHT : ICONS.PARTLY_CLOUDY;
    case 3: case 45: case 48:
      return ICONS.CLOUDY_DAY;
    case 51: case 53: case 55: case 61: case 80:
      return ICONS.LIGHT_RAIN;
    case 63: case 65: case 81: case 82:
      return ICONS.HEAVY_RAIN;
    case 56: case 57: case 66: case 67:
      return ICONS.RAINING_AND_SNOWING;
    case 71: case 77: case 85:
      return ICONS.LIGHT_SNOW;
    case 73: case 75: case 86:
      return ICONS.HEAVY_SNOW;
    case 95: case 96: case 99:
      return ICONS.THUNDERSTORM;
    default:
      return ICONS.WEATHER_GENERIC;
  }
}

module.exports.getWeather = function(xhrRequest, lat, lon, onSuccess, onError) {
  var url = 'https://api.open-meteo.com/v1/forecast' +
    '?latitude=' + lat + '&longitude=' + lon +
    '&current=temperature_2m,weathercode,is_day,uv_index' +
    '&daily=temperature_2m_max,temperature_2m_min,weathercode' +
    '&forecast_days=1&timezone=auto';

  xhrRequest(url, function(responseText) {
    var json;
    try {
      json = JSON.parse(responseText);
    } catch (e) {
      onError('bad response');
      return;
    }

    onSuccess({
      'WeatherTemperature':       Math.round(json.current.temperature_2m),
      'WeatherCondition':         iconFor(json.current.weathercode, json.current.is_day !== 1),
      'WeatherUVIndex':           Math.round(json.current.uv_index || 0),
      'WeatherForecastHighTemp':  Math.round(json.daily.temperature_2m_max[0]),
      'WeatherForecastLowTemp':   Math.round(json.daily.temperature_2m_min[0]),
      'WeatherForecastCondition': iconFor(json.daily.weathercode[0], false)
    });
  }, onError);
};
