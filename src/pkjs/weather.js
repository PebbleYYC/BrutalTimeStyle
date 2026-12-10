/* Weather: finds the location (GPS or the one set on the settings page),
   asks the provider for data and sends it to the watch. */

var provider = require('./weather_openmeteo');

var MAX_RETRIES = 3;
var retries = 0;
var busy = false;

function xhrRequest(url, callback, onError) {
  var xhr = new XMLHttpRequest();
  xhr.onload = function() {
    if (xhr.status >= 200 && xhr.status < 300) {
      callback(xhr.responseText);
    } else if (onError) {
      onError('HTTP ' + xhr.status);
    }
  };
  xhr.onerror = function() { if (onError) { onError('network error'); } };
  xhr.timeout = 20000;
  xhr.ontimeout = xhr.onerror;
  xhr.open('GET', url);
  xhr.send();
}

function finished() {
  busy = false;
}

function fetchFor(lat, lon) {
  provider.getWeather(xhrRequest, lat, lon, function(dictionary) {
    sendWeatherToPebble(dictionary);
  }, function(err) {
    console.log('Weather request failed: ' + err);
    finished();
  });
}

function sendWeatherToPebble(dictionary) {
  Pebble.sendAppMessage(dictionary, function() {
    console.log('Weather sent to watch');
    retries = 0;
    finished();
  }, function() {
    finished();
    if (retries < MAX_RETRIES) {
      retries++;
      setTimeout(function() { sendWeatherToPebble(dictionary); }, 3000 + Math.random() * 7000);
    } else {
      retries = 0;
    }
  });
}

function updateWeather() {
  if (localStorage.getItem('disable_weather') === 'yes' || busy) {
    return;
  }
  busy = true;

  var lat = localStorage.getItem('weather_loc_lat');
  var lon = localStorage.getItem('weather_loc_lng');

  if (localStorage.getItem('weather_loc') && lat && lon) {
    fetchFor(lat, lon);
    return;
  }

  navigator.geolocation.getCurrentPosition(
    function(pos) { fetchFor(pos.coords.latitude, pos.coords.longitude); },
    function(err) {
      console.log('Location error: ' + (err && err.message));
      finished();
    },
    { timeout: 15000, maximumAge: 10 * 60 * 1000 }
  );
}

/*
 * Stores the location typed on the settings page. Accepts "lat,lon" or a
 * place name (looked up with Open-Meteo's geocoder). Empty means use GPS.
 */
function setLocation(text, done) {
  text = (text || '').trim();

  if (text === localStorage.getItem('weather_loc') && localStorage.getItem('weather_loc_lat')) {
    done();
    return;
  }

  localStorage.removeItem('weather_loc');
  localStorage.removeItem('weather_loc_lat');
  localStorage.removeItem('weather_loc_lng');

  if (!text) {
    done();
    return;
  }

  var m = text.match(/^\s*(-?\d+(?:\.\d+)?)\s*,\s*(-?\d+(?:\.\d+)?)\s*$/);
  if (m) {
    save(text, m[1], m[2]);
    done();
    return;
  }

  // "Calgary, AB" style input: search for the part before the comma
  var name = text.split(',')[0].trim();
  xhrRequest('https://geocoding-api.open-meteo.com/v1/search?count=1&name=' + encodeURIComponent(name),
    function(response) {
      try {
        var r = JSON.parse(response).results;
        if (r && r.length) {
          console.log('Weather location: ' + r[0].name + ', ' + r[0].country);
          save(text, r[0].latitude, r[0].longitude);
        } else {
          console.log('Location "' + text + '" not found, using GPS');
        }
      } catch (e) {
        console.log('Geocoding failed: ' + e);
      }
      done();
    },
    function(err) {
      console.log('Geocoding failed: ' + err);
      done();
    });

  function save(label, lat, lon) {
    localStorage.setItem('weather_loc', label);
    localStorage.setItem('weather_loc_lat', String(lat));
    localStorage.setItem('weather_loc_lng', String(lon));
  }
}

module.exports.xhrRequest = xhrRequest;
module.exports.updateWeather = updateWeather;
module.exports.setLocation = setLocation;
