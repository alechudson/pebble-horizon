var keys = require('message_keys');
var ics = require('./ics');
var configPage = require('./config');

var STORAGE_KEY = 'horizon_settings_v1';
var LAST_GPS_KEY = 'horizon_last_gps_v1';
var CAL_STATUS_KEY = 'horizon_cal_status_v2';
var MAX_CALENDARS = 4;
var MAX_EVENTS = 10;

var DEFAULT_SETTINGS = {
  theme: 2,            // 0=Light, 1=Dark, 2=Auto Quiet Time, 3=Auto Sunrise/Sunset
  palette: 0,          // 0=Horizon, 1=Forest, 2=Ocean, 3=Slate, 4=Monochrome, 5=Sunset
  clockStyle: 0,       // 0=Bold Modern, 1=Thin Editorial, 2=Classic LECO
  defaultMode: 0,      // 0=12H, 1=Agenda, 2=24H, 3=Steps
  autoRevert: true,
  touchEnabled: true,
  showSteps: true,
  hourlyChime: false,
  useCelsius: false,
  flickEnabled: true,
  btVibe: true,
  useGps: true,
  locationLabel: '',
  lat: '',
  lon: '',
  icsUrl: '',          // Legacy single-calendar field (auto-migrated into icsUrls)
  icsUrls: [],         // Up to 4 .ics feed URLs (e.g. Personal + Work)
  demoEvents: false
};

function normalizeCalendarUrl(url) {
  if (!url) return '';
  var trimmed = String(url).replace(/^\s+|\s+$/g, '');
  if (trimmed.indexOf('webcals://') === 0) {
    return 'https://' + trimmed.slice('webcals://'.length);
  }
  if (trimmed.indexOf('webcal://') === 0) {
    return 'https://' + trimmed.slice('webcal://'.length);
  }
  return trimmed;
}

function sanitizeCalendarUrls(list, legacyUrl) {
  var raw = [];
  if (list && list.length) {
    raw = list;
  } else if (legacyUrl) {
    raw = [legacyUrl];
  }
  var out = [];
  var seen = {};
  for (var i = 0; i < raw.length && out.length < MAX_CALENDARS; i++) {
    var u = normalizeCalendarUrl(raw[i]);
    if (u && !seen[u]) {
      seen[u] = true;
      out.push(u);
    }
  }
  return out;
}

function loadSettings() {
  var out = {};
  var k;
  for (k in DEFAULT_SETTINGS) {
    if (DEFAULT_SETTINGS.hasOwnProperty(k)) {
      out[k] = DEFAULT_SETTINGS[k];
    }
  }
  out.icsUrls = [];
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
  out.icsUrls = sanitizeCalendarUrls(out.icsUrls, out.icsUrl);
  out.icsUrl = out.icsUrls.length > 0 ? out.icsUrls[0] : '';
  return out;
}

function saveSettings(s) {
  try {
    localStorage.setItem(STORAGE_KEY, JSON.stringify(s));
  } catch (e) {
    console.log('Horizon: settings save error: ' + e);
  }
}

function loadCachedGps() {
  try {
    var raw = localStorage.getItem(LAST_GPS_KEY);
    if (raw) {
      var parsed = JSON.parse(raw);
      if (parsed && parsed.lat && parsed.lon) {
        return parsed;
      }
    }
  } catch (e) {
    // ignore
  }
  return null;
}

function saveCachedGps(lat, lon) {
  try {
    localStorage.setItem(LAST_GPS_KEY, JSON.stringify({ lat: lat, lon: lon }));
  } catch (e) {
    // ignore
  }
}

function loadCalStatuses() {
  try {
    var raw = localStorage.getItem(CAL_STATUS_KEY);
    if (raw) {
      var parsed = JSON.parse(raw);
      if (parsed && typeof parsed === 'object') {
        return parsed;
      }
    }
  } catch (e) {
    // ignore
  }
  return {};
}

function saveCalStatuses(map) {
  try {
    if (!map) {
      localStorage.removeItem(CAL_STATUS_KEY);
    } else {
      localStorage.setItem(CAL_STATUS_KEY, JSON.stringify(map));
    }
  } catch (e) {
    // ignore
  }
}

function formatShortTime(d) {
  var h = d.getHours();
  var m = d.getMinutes();
  var ap = h >= 12 ? 'p' : 'a';
  var h12 = h % 12;
  if (h12 === 0) h12 = 12;
  return h12 + ':' + (m < 10 ? '0' : '') + m + ap;
}

function httpGet(url, onOk, onErr, timeoutMs) {
  var xhr = new XMLHttpRequest();
  xhr.open('GET', url, true);
  xhr.timeout = timeoutMs || 15000;
  xhr.onload = function() {
    if (xhr.status >= 200 && xhr.status < 300) {
      onOk(xhr.responseText);
    } else {
      onErr('HTTP ' + xhr.status, true);
    }
  };
  xhr.onerror = function() { onErr('Network error', false); };
  xhr.ontimeout = function() { onErr('Timed out', false); };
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
    { startMin: base + 15, endMin: base + 75, title: 'Standup', calIdx: 1, allDay: false },
    { startMin: base + 120, endMin: base + 180, title: 'Lunch w/ Sam', calIdx: 0, allDay: false },
    { startMin: base + 210, endMin: base + 285, title: 'Design Review', calIdx: 1, allDay: false },
    { startMin: 0, endMin: 1440, title: 'Release Day', calIdx: 0, allDay: true }
  ];
}

function packEventsPayload(payload, events) {
  var list = (events || []).slice(0, MAX_EVENTS);
  var times = [];
  var meta = [];
  var titles = [];

  for (var i = 0; i < list.length; i++) {
    var ev = list[i];
    var s = ev.allDay ? 0 : Math.max(0, Math.min(2160, ev.startMin | 0));
    var e = ev.allDay ? 1440 : Math.max(s + 15, Math.min(2160, ev.endMin | 0));
    var m = ((ev.calIdx | 0) & 3) | (ev.allDay ? 0x80 : 0);
    times.push(s & 0xff, (s >> 8) & 0xff, e & 0xff, (e >> 8) & 0xff);
    meta.push(m);
    titles.push((ev.title || 'Event').replace(/\|/g, ' ').slice(0, 16));
  }

  payload[keys.EventCount] = list.length;
  if (list.length > 0) {
    payload[keys.EventTimes] = times;
    payload[keys.EventMeta] = meta;
    payload[keys.EventTitles] = titles.join('|');
  }
}

function sendPayloadToWatch(payload, attempt) {
  var tries = attempt || 0;
  Pebble.sendAppMessage(
    payload,
    function() {
      console.log('Horizon: synced to watch');
    },
    function(e) {
      console.log('Horizon: AppMessage failed (try ' + tries + '): ' + JSON.stringify(e));
      if (tries < 1) {
        setTimeout(function() {
          sendPayloadToWatch(payload, tries + 1);
        }, 1200);
      }
    }
  );
}

function fetchWeather(lat, lon, done) {
  var url = 'https://api.open-meteo.com/v1/forecast' +
    '?latitude=' + encodeURIComponent(lat) +
    '&longitude=' + encodeURIComponent(lon) +
    '&current=temperature_2m,weather_code' +
    '&hourly=precipitation_probability' +
    '&daily=sunrise,sunset,temperature_2m_max,temperature_2m_min' +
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
      if (data.daily) {
        if (data.daily.sunrise && data.daily.sunrise.length > 0) {
          out.sunriseMin = parseIsoTimeToMinutes(data.daily.sunrise[0]);
        }
        if (data.daily.sunset && data.daily.sunset.length > 0) {
          out.sunsetMin = parseIsoTimeToMinutes(data.daily.sunset[0]);
        }
        if (data.daily.temperature_2m_max && data.daily.temperature_2m_max.length > 0) {
          out.tempHighC = Math.round(data.daily.temperature_2m_max[0]);
        }
        if (data.daily.temperature_2m_min && data.daily.temperature_2m_min.length > 0) {
          out.tempLowC = Math.round(data.daily.temperature_2m_min[0]);
        }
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

function fetchSingleCalendar(url, calIdx, now, fromSave, done) {
  if (url.indexOf('https://') !== 0 && url.indexOf('http://') !== 0) {
    done({
      events: [],
      error: true,
      status: {
        ok: false,
        message: 'Invalid URL (must start with https:// or webcal://)',
        at: formatShortTime(now)
      }
    });
    return;
  }

  function runFetch(attempt) {
    httpGet(url, function(body) {
      if (!body || body.indexOf('BEGIN:VCALENDAR') === -1) {
        console.log('Horizon: ICS response missing BEGIN:VCALENDAR');
        done({
          events: [],
          error: true,
          status: {
            ok: false,
            message: 'URL did not return an .ics calendar (missing BEGIN:VCALENDAR)',
            at: formatShortTime(now)
          }
        });
        return;
      }

      try {
        var parsed = ics.parseIcsEvents(body, now, MAX_EVENTS, calIdx);
        console.log('Horizon: ICS[' + calIdx + '] ok (' + body.length + 'B, ' + parsed.length + ' upcoming)');
        done({
          events: parsed,
          error: false,
          status: {
            ok: true,
            count: parsed.length,
            message: 'Verified · ' + parsed.length + ' upcoming event' + (parsed.length === 1 ? '' : 's') + ' synced',
            at: formatShortTime(now)
          }
        });
      } catch (e) {
        console.log('Horizon: ICS parse error: ' + e);
        done({
          events: [],
          error: true,
          status: {
            ok: false,
            message: 'Could not parse .ics feed',
            at: formatShortTime(now)
          }
        });
      }
    }, function(err, isHttpError) {
      console.log('Horizon: ICS[' + calIdx + '] fetch error (try ' + attempt + '): ' + err);
      if (!isHttpError && attempt < 1) {
        setTimeout(function() { runFetch(attempt + 1); }, 1000);
        return;
      }
      done({
        events: null,
        error: fromSave || isHttpError,
        status: {
          ok: false,
          message: 'Fetch failed (' + err + ')',
          at: formatShortTime(now)
        }
      });
    }, 45000);
  }

  runFetch(0);
}

function mergeEvents(lists, maxEvents) {
  var timed = [];
  var allDay = [];
  var seen = {};
  for (var i = 0; i < lists.length; i++) {
    var arr = lists[i] || [];
    for (var j = 0; j < arr.length; j++) {
      var ev = arr[j];
      var key = (ev.allDay ? 'A|' : (ev.startMin + '|' + ev.endMin + '|')) +
        (ev.title || '').toLowerCase();
      if (!seen[key]) {
        seen[key] = true;
        if (ev.allDay) {
          allDay.push(ev);
        } else {
          timed.push(ev);
        }
      }
    }
  }
  timed.sort(function(a, b) {
    if (a.startMin !== b.startMin) return a.startMin - b.startMin;
    return a.endMin - b.endMin;
  });
  var cap = maxEvents || MAX_EVENTS;
  var keptAllDay = allDay.slice(0, 2);
  var keptTimed = timed.slice(0, Math.max(0, cap - keptAllDay.length));
  return keptTimed.concat(keptAllDay);
}

function fetchCalendars(settings, fromSave, done) {
  var now = new Date();
  var urls = sanitizeCalendarUrls(settings.icsUrls, settings.icsUrl);
  if (urls.length === 0) {
    saveCalStatuses({});
    if (settings.demoEvents) {
      done({ events: buildDemoEvents(now), error: false });
    } else {
      done({ events: [], error: false });
    }
    return;
  }

  var remaining = urls.length;
  var eventLists = [];
  var statuses = {};
  var anyError = false;
  var anySuccess = false;

  for (var i = 0; i < urls.length; i++) {
    (function(calUrl, idx) {
      fetchSingleCalendar(calUrl, idx, now, fromSave, function(res) {
        statuses[calUrl] = res.status;
        if (res.error) anyError = true;
        if (res.events !== null) {
          anySuccess = true;
          eventLists.push(res.events);
        }
        remaining -= 1;
        if (remaining <= 0) {
          saveCalStatuses(statuses);
          var merged = anySuccess ? mergeEvents(eventLists, MAX_EVENTS) : (fromSave ? [] : null);
          done({ events: merged, error: anyError });
        }
      });
    })(urls[i], i);
  }
}

function isValidCoord(val, maxAbs) {
  if (val === '' || val === null || typeof val === 'undefined') return false;
  var n = parseFloat(val);
  return !isNaN(n) && isFinite(n) && Math.abs(n) <= maxAbs;
}

function resolveCoords(settings, cb) {
  var hasManual = isValidCoord(settings.lat, 90) && isValidCoord(settings.lon, 180);
  if (!settings.useGps && hasManual) {
    cb(String(settings.lat), String(settings.lon));
    return;
  }

  function fallback() {
    if (hasManual) {
      cb(String(settings.lat), String(settings.lon));
      return;
    }
    var cached = loadCachedGps();
    if (cached) {
      cb(cached.lat, cached.lon);
      return;
    }
    cb(null, null);
  }

  if (navigator && navigator.geolocation) {
    navigator.geolocation.getCurrentPosition(
      function(pos) {
        var lat = pos.coords.latitude.toFixed(4);
        var lon = pos.coords.longitude.toFixed(4);
        saveCachedGps(lat, lon);
        cb(lat, lon);
      },
      function(err) {
        console.log('Horizon: GPS error (' + (err && err.code) + '), trying fallback');
        fallback();
      },
      { timeout: 10000, maximumAge: 1800000 }
    );
  } else {
    fallback();
  }
}

function sendSettingsNow(settings) {
  var payload = {};
  payload[keys.ConfigTheme] = settings.theme | 0;
  payload[keys.ConfigPalette] = settings.palette | 0;
  payload[keys.ConfigClockStyle] = settings.clockStyle | 0;
  payload[keys.ConfigDefaultMode] = settings.defaultMode | 0;
  payload[keys.ConfigAutoRevert] = settings.autoRevert !== false ? 1 : 0;
  payload[keys.ConfigTouchEnabled] = settings.touchEnabled !== false ? 1 : 0;
  payload[keys.ConfigShowSteps] = settings.showSteps !== false ? 1 : 0;
  payload[keys.ConfigHourlyChime] = settings.hourlyChime ? 1 : 0;
  payload[keys.ConfigUseCelsius] = settings.useCelsius ? 1 : 0;
  payload[keys.ConfigFlickEnabled] = settings.flickEnabled ? 1 : 0;
  payload[keys.ConfigBtVibe] = settings.btVibe ? 1 : 0;
  payload[keys.ConfigDemoEvents] = settings.demoEvents ? 1 : 0;
  payload[keys.CalendarError] = 0;
  sendPayloadToWatch(payload, 0);
}

function syncAll(includeSettings, fromSave) {
  var settings = loadSettings();
  var payload = {};

  if (includeSettings) {
    if (fromSave) {
      sendSettingsNow(settings);
    } else {
      payload[keys.ConfigTheme] = settings.theme | 0;
      payload[keys.ConfigPalette] = settings.palette | 0;
      payload[keys.ConfigClockStyle] = settings.clockStyle | 0;
      payload[keys.ConfigDefaultMode] = settings.defaultMode | 0;
      payload[keys.ConfigAutoRevert] = settings.autoRevert !== false ? 1 : 0;
      payload[keys.ConfigTouchEnabled] = settings.touchEnabled !== false ? 1 : 0;
      payload[keys.ConfigShowSteps] = settings.showSteps !== false ? 1 : 0;
      payload[keys.ConfigHourlyChime] = settings.hourlyChime ? 1 : 0;
      payload[keys.ConfigUseCelsius] = settings.useCelsius ? 1 : 0;
      payload[keys.ConfigFlickEnabled] = settings.flickEnabled ? 1 : 0;
      payload[keys.ConfigBtVibe] = settings.btVibe ? 1 : 0;
      payload[keys.ConfigDemoEvents] = settings.demoEvents ? 1 : 0;
    }
  }

  var pending = 2;
  function maybeSend() {
    pending -= 1;
    if (pending <= 0) {
      sendPayloadToWatch(payload, 0);
    }
  }

  resolveCoords(settings, function(lat, lon) {
    if (lat === null || lon === null) {
      payload[keys.LocationMissing] = 1;
      maybeSend();
      return;
    }
    payload[keys.LocationMissing] = 0;
    fetchWeather(lat, lon, function(w) {
      if (w) {
        if (typeof w.tempC === 'number') payload[keys.WeatherTemp] = w.tempC;
        if (typeof w.tempHighC === 'number') payload[keys.WeatherHigh] = w.tempHighC;
        if (typeof w.tempLowC === 'number') payload[keys.WeatherLow] = w.tempLowC;
        if (typeof w.weatherCode === 'number') payload[keys.WeatherCode] = w.weatherCode;
        if (typeof w.sunriseMin === 'number') payload[keys.SunriseMin] = w.sunriseMin;
        if (typeof w.sunsetMin === 'number') payload[keys.SunsetMin] = w.sunsetMin;
        if (w.precip && w.precip.length) payload[keys.PrecipData] = w.precip;
      }
      maybeSend();
    });
  });

  fetchCalendars(settings, !!fromSave, function(res) {
    payload[keys.CalendarError] = res.error ? 1 : 0;
    if (res.events !== null) {
      packEventsPayload(payload, res.events);
    }
    maybeSend();
  });
}

Pebble.addEventListener('ready', function() {
  var s = loadSettings();
  console.log('Horizon PKJS ready (' + s.icsUrls.length + ' cal)');
  syncAll(true, false);
});

Pebble.addEventListener('appmessage', function(e) {
  if (e && e.payload && e.payload.RequestRefresh) {
    syncAll(false, false);
  }
});

Pebble.addEventListener('showConfiguration', function() {
  var settings = loadSettings();
  var calStatuses = loadCalStatuses();
  console.log('Horizon: open config (' + settings.icsUrls.length + ' cal)');
  Pebble.openURL(configPage.buildConfigUrl(settings, calStatuses));
});

function parseWebviewResponse(raw) {
  try {
    return JSON.parse(raw);
  } catch (e1) {
    return JSON.parse(decodeURIComponent(raw));
  }
}

Pebble.addEventListener('webviewclosed', function(e) {
  if (!e || !e.response) {
    console.log('Horizon: webview closed empty');
    return;
  }
  try {
    var updated = parseWebviewResponse(e.response);
    var current = loadSettings();
    for (var k in updated) {
      if (updated.hasOwnProperty(k)) {
        current[k] = updated[k];
      }
    }
    var incomingList = (updated.icsUrls && updated.icsUrls.length) ? updated.icsUrls : null;
    current.icsUrls = sanitizeCalendarUrls(incomingList, updated.icsUrl || '');
    current.icsUrl = current.icsUrls.length > 0 ? current.icsUrls[0] : '';
    saveSettings(current);
    console.log('Horizon: saved config (' + current.icsUrls.length + ' cal)');
    syncAll(true, true);
  } catch (err) {
    console.log('Horizon: config parse error: ' + err);
  }
});
