var keys = require('message_keys');
var ics = require('./ics');
var configPage = require('./config');

var STORAGE_KEY = 'horizon_settings_v1';
var LAST_GPS_KEY = 'horizon_last_gps_v1';
var CAL_STATUS_KEY = 'horizon_cal_status_v2';
var CAL_CACHE_KEY = 'horizon_cal_cache_v1';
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

// Serialized AppMessage queue so settings, weather, and calendar updates never collide
var msgInFlight = false;
var queuedPayload = null;
var RETRY_DELAYS_MS = [800, 2000, 4500];
var APP_MSG_WATCHDOG_MS = 10000;

function isFiniteNum(v) {
  return typeof v === 'number' && isFinite(v);
}

function isValidCoord(val, maxAbs) {
  if (val === '' || val === null || typeof val === 'undefined') return false;
  var s = String(val).replace(/^\s+|\s+$/g, '');
  if (!s) return false;
  var n = Number(s);
  return !isNaN(n) && isFinite(n) && Math.abs(n) <= maxAbs;
}

// Sync generation counter & overlap guard so stale responses never overwrite newer saves
var syncGen = 0;
var calSyncInFlight = false;
var lastPeriodicSyncAt = 0;

function todayKey(d) {
  return d.getFullYear() * 10000 + (d.getMonth() + 1) * 100 + d.getDate();
}

function normalizeCalendarUrl(url) {
  if (!url) return '';
  var trimmed = String(url)
    .replace(/[\u200B-\u200D\uFEFF\r\n\t]/g, '')
    .replace(/^\s+|\s+$/g, '')
    .replace(/(?:%20)+$/i, '');
  if (trimmed.indexOf('webcals://') === 0) {
    trimmed = 'https://' + trimmed.slice('webcals://'.length);
  } else if (trimmed.indexOf('webcal://') === 0) {
    trimmed = 'https://' + trimmed.slice('webcal://'.length);
  }
  // Heal accidental double percent-encoding (e.g. %2540 -> %40)
  while (/%25[0-9A-Fa-f]{2}/.test(trimmed)) {
    trimmed = trimmed.replace(/%25([0-9A-Fa-f]{2})/g, '%$1');
  }
  // Strip accidental trailing slash after .ics
  trimmed = trimmed.replace(/\.ics\/+$/i, '.ics');
  // Heal missing slash before basic.ics on Google Calendar links (mobile copy/paste glitch)
  if (trimmed.indexOf('calendar.google.com/calendar/ical/') !== -1) {
    trimmed = trimmed.replace(/([^\/])(basic\.ics)$/i, '$1/$2');
  }
  return trimmed;
}

function alternateGoogleIcsUrl(url) {
  if (!url || url.indexOf('calendar.google.com/calendar/ical/') === -1) return null;
  if (/%40/i.test(url)) {
    return url.replace(/%40/gi, '@');
  }
  if (url.indexOf('@') !== -1) {
    return url.replace(/@/g, '%40');
  }
  return null;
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
  var prevJson = JSON.stringify(out.icsUrls || []);
  out.icsUrls = sanitizeCalendarUrls(out.icsUrls, out.icsUrl);
  out.icsUrl = out.icsUrls.length > 0 ? out.icsUrls[0] : '';
  if (prevJson !== JSON.stringify(out.icsUrls) && out.icsUrls.length > 0) {
    saveSettings(out);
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

function loadCachedGps() {
  try {
    var raw = localStorage.getItem(LAST_GPS_KEY);
    if (raw) {
      var parsed = JSON.parse(raw);
      if (parsed && isValidCoord(parsed.lat, 90) && isValidCoord(parsed.lon, 180)) {
        return { lat: String(parsed.lat), lon: String(parsed.lon) };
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

function loadCalCache() {
  try {
    var raw = localStorage.getItem(CAL_CACHE_KEY);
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

function saveCalCache(cache, activeUrls) {
  try {
    var pruned = {};
    if (cache && activeUrls && activeUrls.length) {
      for (var i = 0; i < activeUrls.length; i++) {
        var u = activeUrls[i];
        if (cache[u]) pruned[u] = cache[u];
      }
    }
    localStorage.setItem(CAL_CACHE_KEY, JSON.stringify(pruned));
  } catch (e) {
    // ignore
  }
}

function getCachedEventsForToday(cache, url, calIdx, now) {
  if (!cache || !cache[url]) return null;
  var entry = cache[url];
  if (!entry || entry.dayKey !== todayKey(now) || !entry.events) return null;

  var nowMin = now.getHours() * 60 + now.getMinutes();
  var windowStart = Math.max(0, nowMin - 120);
  var out = [];
  for (var i = 0; i < entry.events.length; i++) {
    var ev = entry.events[i];
    if (ev.allDay || ev.endMin > windowStart) {
      out.push({
        startMin: ev.startMin,
        endMin: ev.endMin,
        title: ev.title,
        calIdx: calIdx & 3,
        allDay: !!ev.allDay
      });
    }
  }
  return out;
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
  var limit = timeoutMs || 15000;
  var settled = false;
  var xhr = new XMLHttpRequest();
  var watchdog = null;

  function clearWatchdog() {
    if (watchdog !== null) {
      clearTimeout(watchdog);
      watchdog = null;
    }
  }

  function finishOk(body) {
    if (settled) return;
    settled = true;
    clearWatchdog();
    onOk(body);
  }

  function finishErr(msg, isPermanent) {
    if (settled) return;
    settled = true;
    clearWatchdog();
    onErr(msg, !!isPermanent);
  }

  watchdog = setTimeout(function() {
    if (settled) return;
    try { xhr.abort(); } catch (e) { /* ignore */ }
    finishErr('Timed out', false);
  }, limit + 1500);

  try {
    xhr.open('GET', url, true);
    xhr.timeout = limit;
    xhr.onload = function() {
      if (xhr.status >= 200 && xhr.status < 300) {
        finishOk(xhr.responseText);
      } else if (xhr.status === 0) {
        finishErr('Network error', false);
      } else {
        // Treat 5xx / 429 / 408 as transient so retry & cache fallback can recover cleanly
        var isPermanent = (xhr.status >= 400 && xhr.status < 500 && xhr.status !== 408 && xhr.status !== 429);
        finishErr('HTTP ' + xhr.status, isPermanent);
      }
    };
    xhr.onerror = function() { finishErr('Network error', false); };
    xhr.ontimeout = function() { finishErr('Timed out', false); };
    xhr.send();
  } catch (err) {
    finishErr('Request error: ' + err, false);
  }
}

function parseIsoTimeToMinutes(isoStr) {
  if (!isoStr) return null;
  var m = String(isoStr).match(/T(\d{2}):(\d{2})/);
  if (!m) return null;
  var h = parseInt(m[1], 10);
  var min = parseInt(m[2], 10);
  if (isNaN(h) || isNaN(min) || h < 0 || h > 23 || min < 0 || min > 59) return null;
  return h * 60 + min;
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
    titles.push(ics.cleanSummary(ev.title || 'Event'));
  }

  payload[keys.EventCount] = list.length;
  if (list.length > 0) {
    payload[keys.EventTimes] = times;
    payload[keys.EventMeta] = meta;
    payload[keys.EventTitles] = titles.join('|');
  }
}

function flushAppMessageQueue() {
  if (msgInFlight || !queuedPayload) return;
  var payload = queuedPayload;
  queuedPayload = null;
  msgInFlight = true;

  function attemptSend(tries) {
    var done = false;
    var guard = setTimeout(function() {
      if (done) return;
      done = true;
      console.log('Horizon: AppMessage watchdog timed out (try ' + tries + ')');
      if (tries < RETRY_DELAYS_MS.length) {
        setTimeout(function() {
          attemptSend(tries + 1);
        }, RETRY_DELAYS_MS[tries]);
      } else {
        msgInFlight = false;
        flushAppMessageQueue();
      }
    }, APP_MSG_WATCHDOG_MS);

    try {
      Pebble.sendAppMessage(
        payload,
        function() {
          if (done) return;
          done = true;
          clearTimeout(guard);
          console.log('Horizon: synced to watch');
          msgInFlight = false;
          flushAppMessageQueue();
        },
        function(e) {
          if (done) return;
          done = true;
          clearTimeout(guard);
          console.log('Horizon: AppMessage failed (try ' + tries + '): ' + JSON.stringify(e));
          if (tries < RETRY_DELAYS_MS.length) {
            setTimeout(function() {
              attemptSend(tries + 1);
            }, RETRY_DELAYS_MS[tries]);
          } else {
            msgInFlight = false;
            flushAppMessageQueue();
          }
        }
      );
    } catch (err) {
      if (done) return;
      done = true;
      clearTimeout(guard);
      console.log('Horizon: AppMessage threw: ' + err);
      msgInFlight = false;
      flushAppMessageQueue();
    }
  }

  attemptSend(0);
}

function enqueueAppMessage(payload) {
  if (!payload) return;
  if (!queuedPayload) {
    queuedPayload = {};
  }
  for (var k in payload) {
    if (payload.hasOwnProperty(k)) {
      queuedPayload[k] = payload[k];
    }
  }
  // Drop stale event arrays if a newer empty-calendar update overwrote a queued non-empty one
  if (payload.hasOwnProperty(keys.EventCount) && payload[keys.EventCount] === 0) {
    delete queuedPayload[keys.EventTimes];
    delete queuedPayload[keys.EventMeta];
    delete queuedPayload[keys.EventTitles];
  }
  flushAppMessageQueue();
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

  function runFetch(attempt) {
    httpGet(url, function(body) {
      try {
        var data = JSON.parse(body);
        if (!data || data.error) {
          console.log('Horizon: weather API error: ' + (data && data.reason ? data.reason : 'empty response'));
          done(null);
          return;
        }
        var out = {};
        if (data.current) {
          if (isFiniteNum(data.current.temperature_2m)) {
            out.tempC = Math.round(data.current.temperature_2m);
          }
          if (isFiniteNum(data.current.weather_code)) {
            out.weatherCode = Math.max(0, Math.min(255, data.current.weather_code | 0));
          }
        }
        if (data.daily) {
          var sr = (data.daily.sunrise && data.daily.sunrise.length > 0)
            ? parseIsoTimeToMinutes(data.daily.sunrise[0]) : null;
          var ss = (data.daily.sunset && data.daily.sunset.length > 0)
            ? parseIsoTimeToMinutes(data.daily.sunset[0]) : null;
          if (sr !== null && ss !== null && ss > sr) {
            out.sunriseMin = sr;
            out.sunsetMin = ss;
          }
          if (data.daily.temperature_2m_max && data.daily.temperature_2m_max.length > 0 &&
              isFiniteNum(data.daily.temperature_2m_max[0])) {
            out.tempHighC = Math.round(data.daily.temperature_2m_max[0]);
          }
          if (data.daily.temperature_2m_min && data.daily.temperature_2m_min.length > 0 &&
              isFiniteNum(data.daily.temperature_2m_min[0])) {
            out.tempLowC = Math.round(data.daily.temperature_2m_min[0]);
          }
        }
        var precip = [];
        var src = (data.hourly && data.hourly.precipitation_probability) || [];
        for (var i = 0; i < 36; i++) {
          var rawP = i < src.length ? src[i] : null;
          var v = isFiniteNum(rawP) ? Math.round(rawP) : 0;
          precip.push(Math.max(0, Math.min(100, v)));
        }
        out.precip = precip;
        done(out);
      } catch (e) {
        console.log('Horizon: weather JSON parse error: ' + e);
        done(null);
      }
    }, function(err, isPermanent) {
      console.log('Horizon: weather fetch error (try ' + attempt + '): ' + err);
      if (!isPermanent && attempt < 1) {
        setTimeout(function() { runFetch(attempt + 1); }, 1500);
        return;
      }
      done(null);
    });
  }

  runFetch(0);
}

function fetchSingleCalendar(url, calIdx, now, fromSave, calCache, done) {
  if (url.indexOf('https://') !== 0 && url.indexOf('http://') !== 0) {
    done({
      events: [],
      error: true,
      fresh: false,
      status: {
        ok: false,
        message: 'Invalid URL (must start with https:// or webcal://)',
        at: formatShortTime(now)
      }
    });
    return;
  }

  function runFetch(fetchUrl, attempt, triedAlt) {
    httpGet(fetchUrl, function(body) {
      if (!body || body.indexOf('BEGIN:VCALENDAR') === -1) {
        console.log('Horizon: ICS response missing BEGIN:VCALENDAR');
        done({
          events: [],
          error: true,
          fresh: false,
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
        calCache[url] = {
          dayKey: todayKey(now),
          savedAt: now.getTime(),
          events: parsed
        };
        done({
          events: parsed,
          error: false,
          fresh: true,
          status: {
            ok: true,
            count: parsed.length,
            message: 'Verified · ' + parsed.length + ' upcoming event' + (parsed.length === 1 ? '' : 's') + ' synced',
            at: formatShortTime(now)
          }
        });
      } catch (e) {
        console.log('Horizon: ICS parse error: ' + e);
        var fallback = getCachedEventsForToday(calCache, url, calIdx, now);
        done({
          events: fallback !== null ? fallback : [],
          error: true,
          fresh: false,
          status: {
            ok: false,
            message: fallback !== null ? 'Parse error (showing cached events)' : 'Could not parse .ics feed',
            at: formatShortTime(now)
          }
        });
      }
    }, function(err, isPermanent) {
      console.log('Horizon: ICS[' + calIdx + '] fetch error (try ' + attempt + '): ' + err);
      // If Google Calendar returns 404 (often caused by %40 being double-encoded to %2540 by XHR),
      // retry once with literal '@' (or vice-versa).
      if (err === 'HTTP 404' && !triedAlt) {
        var altUrl = alternateGoogleIcsUrl(fetchUrl);
        if (altUrl && altUrl !== fetchUrl) {
          console.log('Horizon: ICS[' + calIdx + '] retrying Google 404 with alternate @ encoding');
          runFetch(altUrl, attempt, true);
          return;
        }
      }
      if (!isPermanent && attempt < 1) {
        setTimeout(function() { runFetch(fetchUrl, attempt + 1, triedAlt); }, 1500);
        return;
      }
      var cachedEvents = !isPermanent ? getCachedEventsForToday(calCache, url, calIdx, now) : null;
      if (cachedEvents !== null) {
        console.log('Horizon: ICS[' + calIdx + '] using ' + cachedEvents.length + ' cached events after transient error');
      }
      done({
        events: cachedEvents,
        error: isPermanent || (fromSave && cachedEvents === null),
        fresh: false,
        status: {
          ok: false,
          message: cachedEvents !== null
            ? ('Using cached events · ' + err)
            : ('Fetch failed (' + err + ')'),
          at: formatShortTime(now)
        }
      });
    }, 45000);
  }

  runFetch(url, 0, false);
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
    saveCalCache({}, []);
    if (settings.demoEvents) {
      done({ events: buildDemoEvents(now), error: false });
    } else {
      done({ events: [], error: false });
    }
    return;
  }

  var calCache = loadCalCache();
  var remaining = urls.length;
  var eventLists = [];
  var statuses = {};
  var anyError = false;
  var anyEvents = false;

  for (var i = 0; i < urls.length; i++) {
    (function(calUrl, idx) {
      fetchSingleCalendar(calUrl, idx, now, fromSave, calCache, function(res) {
        statuses[calUrl] = res.status;
        if (res.error) anyError = true;
        if (res.events !== null) {
          anyEvents = true;
          eventLists.push(res.events);
        }
        remaining -= 1;
        if (remaining <= 0) {
          saveCalStatuses(statuses);
          saveCalCache(calCache, urls);
          var merged = anyEvents ? mergeEvents(eventLists, MAX_EVENTS) : (fromSave ? [] : null);
          done({ events: merged, error: anyError });
        }
      });
    })(urls[i], i);
  }
}

function resolveCoords(settings, cb) {
  var hasManual = isValidCoord(settings.lat, 90) && isValidCoord(settings.lon, 180);
  if (!settings.useGps) {
    if (hasManual) {
      cb(String(settings.lat).replace(/^\s+|\s+$/g, ''), String(settings.lon).replace(/^\s+|\s+$/g, ''));
    } else {
      cb(null, null);
    }
    return;
  }

  function fallback() {
    if (hasManual) {
      cb(String(settings.lat).replace(/^\s+|\s+$/g, ''), String(settings.lon).replace(/^\s+|\s+$/g, ''));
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
    var settled = false;
    var guard = setTimeout(function() {
      if (settled) return;
      settled = true;
      console.log('Horizon: GPS callback timed out, trying fallback');
      fallback();
    }, 12000);

    try {
      navigator.geolocation.getCurrentPosition(
        function(pos) {
          if (settled) return;
          settled = true;
          clearTimeout(guard);
          var lat = pos.coords.latitude.toFixed(4);
          var lon = pos.coords.longitude.toFixed(4);
          saveCachedGps(lat, lon);
          cb(lat, lon);
        },
        function(err) {
          if (settled) return;
          settled = true;
          clearTimeout(guard);
          console.log('Horizon: GPS error (' + (err && err.code) + '), trying fallback');
          fallback();
        },
        { timeout: 10000, maximumAge: 1800000 }
      );
    } catch (e) {
      if (!settled) {
        settled = true;
        clearTimeout(guard);
        fallback();
      }
    }
  } else {
    fallback();
  }
}

function buildSettingsPayload(settings) {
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
  return payload;
}

function syncAll(includeSettings, fromSave) {
  var nowMs = Date.now();
  if (!fromSave && calSyncInFlight && (nowMs - lastPeriodicSyncAt) < 15000) {
    console.log('Horizon: skipping overlapping refresh');
    return;
  }

  var myGen = ++syncGen;
  lastPeriodicSyncAt = nowMs;
  var settings = loadSettings();

  if (includeSettings) {
    var settingsPayload = buildSettingsPayload(settings);
    if (fromSave) {
      settingsPayload[keys.CalendarError] = 0;
    }
    enqueueAppMessage(settingsPayload);
  }

  // Decoupled Weather Sync — delivers immediately without waiting on slow .ics feeds
  resolveCoords(settings, function(lat, lon) {
    if (myGen !== syncGen) return;
    if (lat === null || lon === null) {
      var missPayload = {};
      missPayload[keys.LocationMissing] = 1;
      enqueueAppMessage(missPayload);
      return;
    }
    fetchWeather(lat, lon, function(w) {
      if (myGen !== syncGen) return;
      if (!w) return;
      var wPayload = {};
      wPayload[keys.LocationMissing] = 0;
      if (isFiniteNum(w.tempC)) wPayload[keys.WeatherTemp] = w.tempC;
      if (isFiniteNum(w.tempHighC)) wPayload[keys.WeatherHigh] = w.tempHighC;
      if (isFiniteNum(w.tempLowC)) wPayload[keys.WeatherLow] = w.tempLowC;
      if (isFiniteNum(w.weatherCode)) wPayload[keys.WeatherCode] = w.weatherCode;
      if (isFiniteNum(w.sunriseMin)) wPayload[keys.SunriseMin] = w.sunriseMin;
      if (isFiniteNum(w.sunsetMin)) wPayload[keys.SunsetMin] = w.sunsetMin;
      if (w.precip && w.precip.length) wPayload[keys.PrecipData] = w.precip;
      enqueueAppMessage(wPayload);
    });
  });

  // Decoupled Calendar Sync — per-calendar cache fallback + generation guard
  calSyncInFlight = true;
  fetchCalendars(settings, !!fromSave, function(res) {
    if (myGen === syncGen) {
      calSyncInFlight = false;
      var cPayload = {};
      cPayload[keys.CalendarError] = res.error ? 1 : 0;
      if (res.events !== null) {
        packEventsPayload(cPayload, res.events);
      }
      enqueueAppMessage(cPayload);
    }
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
  if (!e || !e.response || e.response === 'CANCELLED') {
    console.log('Horizon: webview closed without changes');
    return;
  }
  try {
    var updated = parseWebviewResponse(e.response);
    if (!updated || typeof updated !== 'object') {
      console.log('Horizon: ignoring non-object config payload');
      return;
    }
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
