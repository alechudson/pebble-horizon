// Lightweight RFC 5545 iCalendar (.ics) parser for PebbleKit JS
// Extracts up to 6 timed events occurring today or early tomorrow.

var DAY_CODES = ['SU', 'MO', 'TU', 'WE', 'TH', 'FR', 'SA'];

function unfoldLines(raw) {
  return raw.replace(/\r\n[ \t]/g, '').replace(/\n[ \t]/g, '').split(/\r?\n/);
}

function parseIcsDate(val) {
  if (!val) return null;
  // Skip all-day dates (YYYYMMDD without T) so they don't flood the timeline ribbon
  if (val.indexOf('T') === -1) return null;

  var m = val.match(/^(\d{4})(\d{2})(\d{2})T(\d{2})(\d{2})(\d{2})(Z?)$/);
  if (!m) return null;

  var y = parseInt(m[1], 10);
  var mo = parseInt(m[2], 10) - 1;
  var d = parseInt(m[3], 10);
  var hh = parseInt(m[4], 10);
  var mm = parseInt(m[5], 10);
  var ss = parseInt(m[6], 10);

  if (m[7] === 'Z') {
    return new Date(Date.UTC(y, mo, d, hh, mm, ss));
  }
  return new Date(y, mo, d, hh, mm, ss);
}

function cleanSummary(str) {
  if (!str) return 'EVENT';
  return str
    .replace(/\\,/g, ',')
    .replace(/\\;/g, ';')
    .replace(/\\n/gi, ' ')
    .replace(/\\\\/g, '\\')
    .replace(/\|/g, ' ')
    .replace(/^\s+|\s+$/g, '')
    .toUpperCase()
    .slice(0, 16) || 'EVENT';
}

function parseRRule(rruleStr) {
  var out = {};
  if (!rruleStr) return out;
  var parts = rruleStr.split(';');
  for (var i = 0; i < parts.length; i++) {
    var kv = parts[i].split('=');
    if (kv.length === 2) {
      out[kv[0].toUpperCase()] = kv[1].toUpperCase();
    }
  }
  return out;
}

function parseIcsEvents(icsText, nowDate, maxEvents) {
  var lines = unfoldLines(icsText);
  var startOfToday = new Date(nowDate.getFullYear(), nowDate.getMonth(), nowDate.getDate(), 0, 0, 0);
  var todayMs = startOfToday.getTime();
  var nowMin = nowDate.getHours() * 60 + nowDate.getMinutes();
  var windowMinStart = Math.max(0, nowMin - 120);
  var windowMinEnd = 36 * 60; // Up to tomorrow noon

  var rawEvents = [];
  var cur = null;

  for (var i = 0; i < lines.length; i++) {
    var line = lines[i];
    if (line === 'BEGIN:VEVENT') {
      cur = {};
      continue;
    }
    if (line === 'END:VEVENT') {
      if (cur && cur.dtstart) {
        rawEvents.push(cur);
      }
      cur = null;
      continue;
    }
    if (!cur) continue;

    var colon = line.indexOf(':');
    if (colon === -1) continue;
    var keyPart = line.slice(0, colon);
    var val = line.slice(colon + 1);
    var key = keyPart.split(';')[0].toUpperCase();

    if (key === 'DTSTART') {
      cur.dtstart = parseIcsDate(val);
    } else if (key === 'DTEND') {
      cur.dtend = parseIcsDate(val);
    } else if (key === 'SUMMARY') {
      cur.summary = cleanSummary(val);
    } else if (key === 'RRULE') {
      cur.rrule = parseRRule(val);
    } else if (key === 'STATUS') {
      cur.status = val.toUpperCase();
    }
  }

  var results = [];
  for (var j = 0; j < rawEvents.length; j++) {
    var ev = rawEvents[j];
    if (ev.status === 'CANCELLED') continue;

    var durMs = ev.dtend ? (ev.dtend.getTime() - ev.dtstart.getTime()) : 30 * 60 * 1000;
    if (durMs <= 0) durMs = 30 * 60 * 1000;
    var durMin = Math.max(15, Math.min(720, Math.round(durMs / 60000)));

    var candidates = [];
    if (!ev.rrule || !ev.rrule.FREQ) {
      candidates.push(ev.dtstart);
    } else {
      var untilDate = ev.rrule.UNTIL ? parseIcsDate(ev.rrule.UNTIL) : null;
      for (var dOff = 0; dOff <= 1; dOff++) {
        var targetDay = new Date(todayMs + dOff * 86400000);
        var occ = new Date(
          targetDay.getFullYear(),
          targetDay.getMonth(),
          targetDay.getDate(),
          ev.dtstart.getHours(),
          ev.dtstart.getMinutes(),
          0
        );
        if (occ.getTime() < ev.dtstart.getTime()) continue;
        if (untilDate && occ.getTime() > untilDate.getTime()) continue;

        var freq = ev.rrule.FREQ;
        if (freq === 'DAILY') {
          candidates.push(occ);
        } else if (freq === 'WEEKLY') {
          var dayCode = DAY_CODES[occ.getDay()];
          if (ev.rrule.BYDAY) {
            if (ev.rrule.BYDAY.indexOf(dayCode) !== -1) {
              candidates.push(occ);
            }
          } else if (occ.getDay() === ev.dtstart.getDay()) {
            candidates.push(occ);
          }
        }
      }
    }

    for (var k = 0; k < candidates.length; k++) {
      var startMin = Math.round((candidates[k].getTime() - todayMs) / 60000);
      var endMin = startMin + durMin;
      if (endMin > windowMinStart && startMin < windowMinEnd) {
        results.push({
          startMin: Math.max(0, startMin),
          endMin: Math.min(2160, endMin),
          title: ev.summary || 'EVENT'
        });
      }
    }
  }

  results.sort(function(a, b) {
    return a.startMin - b.startMin;
  });

  return results.slice(0, maxEvents || 6);
}

module.exports = {
  parseIcsEvents: parseIcsEvents
};
