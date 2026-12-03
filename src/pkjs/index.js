var keys = require('message_keys');
var ics = require('./ics');
var configPage = require('./config');

var STORAGE_KEY = 'horizon_settings_v1';

var DEFAULT_SETTINGS = {
  theme: 2,            // 0=Light, 1=Dark, 2=Auto Quiet Time
  useCelsius: false,
  flickEnabled: true,
  btVibe: true,
  useGps: true,
  locationLabel: '',
  lat: '',
  lon: '',
  icsUrl: '',
  demoEvents: true
};

function loadSettings() {
  var out = {};
  var k;
  for (k in DEFAULT_SETTINGS) {
    if (DEFAULT_SETTINGS.hasOwnProperty(k)) {
      out[k] = DEFAULT_SETTINGS[k];
    }
  }
  try {
    var raw = localStorage.getItem(STORAGE_KEY);
    if (raw) {
      var parsed = JSON.parse(raw);
      for (k in parsed) {
        if (parsed.hasOwnProperty(k)) {
          out[k] = parsed[k];
        }
      }
    }
  } catch (e) {
    console.log('Horizon: settings load fallback: ' + e);
  }
  return out;
}

function saveSettings(s) {
  try {
    localStorage.setItem(STORAGE_KEY, JSON.stringify(s));
  } catch (e) {
    console.log('Horizon: settings save error: ' + e);
  }
}

function httpGet(url, onOk, onErr) {
  var xhr = new XMLHttpRequest();
  xhr.open('GET', url, true);
  xhr.timeout = 15000;
  xhr.onload = function() {
    if (xhr.status >= 200 && xhr.status < 300) {
      onOk(xhr.responseText);
    } else {
      onErr('HTTP ' + xhr.status);
    }
  };
  xhr.onerror = function() { onErr('Network error'); };
  xhr.ontimeout = function() { onErr('Timeout'); };
  xhr.send();
}

function parseIsoTimeToMinutes(isoStr) {
  if (!isoStr) return 0;
  var m = isoStr.match(/T(\d{2}):(\d{2})/);
  if (!m) return 0;
  return parseInt(m[1], 10) * 60 + parseInt(m[2], 10);
}

function buildDemoEvents(nowDate) {
  var nowMin = nowDate.getHours() * 60 + nowDate.getMinutes();
  var base = Math.floor(nowMin / 15) * 15;
  return [
    { startMin: base + 15, endMin: base + 75, title: 'STANDUP' },
    { startMin: base + 210, endMin: base + 285, title: 'DESIGN REV' }
  ];
}

function packEventsPayload(payload, events) {
  var list = (events || []).slice(0, 6);
  var times = [];
  var titles = [];

  for (var i = 0; i < list.length; i++) {
    var s = Math.max(0, Math.min(2160, list[i].startMin | 0));
    var e = Math.max(s + 15, Math.min(2160, list[i].endMin | 0));
    times.push(s & 0xff, (s >> 8) & 0xff, e & 0xff, (e >> 8) & 0xff);
    titles.push((list[i].title || 'EVENT').replace(/\|/g, ' ').slice(0, 16));
  }

  payload[keys.EventCount] = list.length;
  if (list.length > 0) {
    payload[keys.EventTimes] = times;
    payload[keys.EventTitles] = titles.join('|');
  }
}

function sendPayloadToWatch(payload) {
  Pebble.sendAppMessage(
    payload,
    function() {
      console.log('Horizon: synced to watch');
    },
    function(e) {
      console.log('Horizon: AppMessage failed: ' + JSON.stringify(e));
    }
  );
}

function fetchWeather(lat, lon, done) {
  var url = 'https://api.open-meteo.com/v1/forecast' +
    '?latitude=' + encodeURIComponent(lat) +
    '&longitude=' + encodeURIComponent(lon) +
    '&current=temperature_2m,weather_code' +
    '&hourly=precipitation_probability' +
    '&daily=sunrise,sunset' +
    '&timezone=auto' +
    '&forecast_days=2';

  httpGet(url, function(body) {
    try {
      var data = JSON.parse(body);
      var out = {};
      if (data.current) {
        out.tempC = Math.round(data.current.temperature_2m);
        out.weatherCode = data.current.weather_code | 0;
      }
      if (data.daily && data.daily.sunrise && data.daily.sunrise.length > 0) {
        out.sunriseMin = parseIsoTimeToMinutes(data.daily.sunrise[0]);
      }
      if (data.daily && data.daily.sunset && data.daily.sunset.length > 0) {
        out.sunsetMin = parseIsoTimeToMinutes(data.daily.sunset[0]);
      }
      var precip = [];
      var src = (data.hourly && data.hourly.precipitation_probability) || [];
      for (var i = 0; i < 36; i++) {
        var v = i < src.length && src[i] !== null ? Math.round(src[i]) : 0;
        precip.push(Math.max(0, Math.min(100, v)));
      }
      out.precip = precip;
      done(out);
    } catch (e) {
      console.log('Horizon: weather JSON parse error: ' + e);
      done(null);
    }
  }, function(err) {
    console.log('Horizon: weather fetch error: ' + err);
    done(null);
  });
}

function fetchCalendar(settings, done) {
  var now = new Date();
  if (settings.icsUrl && settings.icsUrl.indexOf('http') === 0) {
    httpGet(settings.icsUrl, function(body) {
      try {
        done(ics.parseIcsEvents(body, now, 6));
      } catch (e) {
        console.log('Horizon: ICS parse error: ' + e);
        done([]);
      }
    }, function(err) {
      console.log('Horizon: ICS fetch error: ' + err);
      done(null);
    });
    return;
  }
  if (settings.demoEvents) {
    done(buildDemoEvents(now));
  } else {
    done([]);
  }
}

function resolveCoords(settings, cb) {
  if (!settings.useGps && settings.lat !== '' && settings.lon !== '') {
    cb(settings.lat, settings.lon);
    return;
  }
  if (navigator && navigator.geolocation) {
    navigator.geolocation.getCurrentPosition(
      function(pos) {
        cb(pos.coords.latitude.toFixed(4), pos.coords.longitude.toFixed(4));
      },
      function(err) {
        console.log('Horizon: GPS error (' + err.code + '), falling back');
        if (settings.lat !== '' && settings.lon !== '') {
          cb(settings.lat, settings.lon);
        } else {
          // Default fallback (Austin, TX) when emulator has no GPS
          cb('30.2672', '-97.7431');
        }
      },
      { timeout: 10000, maximumAge: 1800000 }
    );
  } else {
    cb(settings.lat || '30.2672', settings.lon || '-97.7431');
  }
}

function syncAll(includeSettings) {
  var settings = loadSettings();
  var payload = {};

  if (includeSettings) {
    payload[keys.ConfigTheme] = settings.theme | 0;
    payload[keys.ConfigUseCelsius] = settings.useCelsius ? 1 : 0;
    payload[keys.ConfigFlickEnabled] = settings.flickEnabled ? 1 : 0;
    payload[keys.ConfigBtVibe] = settings.btVibe ? 1 : 0;
    payload[keys.ConfigDemoEvents] = settings.demoEvents ? 1 : 0;
  }

  var pending = 2;
  function maybeSend() {
    pending -= 1;
    if (pending <= 0) {
      sendPayloadToWatch(payload);
    }
  }

  resolveCoords(settings, function(lat, lon) {
    fetchWeather(lat, lon, function(w) {
      if (w) {
        if (typeof w.tempC === 'number') payload[keys.WeatherTemp] = w.tempC;
        if (typeof w.weatherCode === 'number') payload[keys.WeatherCode] = w.weatherCode;
        if (typeof w.sunriseMin === 'number') payload[keys.SunriseMin] = w.sunriseMin;
        if (typeof w.sunsetMin === 'number') payload[keys.SunsetMin] = w.sunsetMin;
        if (w.precip && w.precip.length) payload[keys.PrecipData] = w.precip;
      }
      maybeSend();
    });
  });

  fetchCalendar(settings, function(events) {
    if (events !== null) {
      packEventsPayload(payload, events);
    }
    maybeSend();
  });
}

Pebble.addEventListener('ready', function() {
  console.log('Horizon PKJS ready');
  syncAll(true);
});

Pebble.addEventListener('appmessage', function(e) {
  if (e && e.payload && e.payload.RequestRefresh) {
    syncAll(false);
  }
});

Pebble.addEventListener('showConfiguration', function() {
  var settings = loadSettings();
  Pebble.openURL(configPage.buildConfigUrl(settings));
});

Pebble.addEventListener('webviewclosed', function(e) {
  if (!e || !e.response) return;
  try {
    var updated = JSON.parse(decodeURIComponent(e.response));
    var current = loadSettings();
    for (var k in updated) {
      if (updated.hasOwnProperty(k)) {
        current[k] = updated[k];
      }
    }
    saveSettings(current);
    syncAll(true);
  } catch (err) {
    console.log('Horizon: config parse error: ' + err);
  }
});
