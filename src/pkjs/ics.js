// Lightweight RFC 5545 iCalendar (.ics) parser for PebbleKit JS
// Extracts timed events (today / early tomorrow) and today's all-day events.

var DAY_CODES = ['SU', 'MO', 'TU', 'WE', 'TH', 'FR', 'SA'];

function unfoldLines(raw) {
  return raw.replace(/\r\n[ \t]/g, '').replace(/\n[ \t]/g, '').split(/\r?\n/);
}

function parseDateOnly(val) {
  if (!val) return null;
  var m = val.replace(/^\s+|\s+$/g, '').match(/^(\d{4})(\d{2})(\d{2})$/);
  if (!m) return null;
  return new Date(parseInt(m[1], 10), parseInt(m[2], 10) - 1, parseInt(m[3], 10), 0, 0, 0);
}

function parseIcsDate(val, allowDateOnly) {
  if (!val) return null;
  val = val.replace(/^\s+|\s+$/g, '');

  var dm = val.match(/^(\d{4})(\d{2})(\d{2})$/);
  if (dm) {
    if (!allowDateOnly) return null;
    return new Date(
      parseInt(dm[1], 10),
      parseInt(dm[2], 10) - 1,
      parseInt(dm[3], 10),
      23, 59, 59
    );
  }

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

function parseIcsDurationMs(val) {
  if (!val) return 0;
  var m = val.match(/^P(?:(\d+)W)?(?:(\d+)D)?(?:T(?:(\d+)H)?(?:(\d+)M)?(?:(\d+)S)?)?$/i);
  if (!m) return 0;
  var weeks = parseInt(m[1] || '0', 10);
  var days = parseInt(m[2] || '0', 10);
  var hours = parseInt(m[3] || '0', 10);
  var mins = parseInt(m[4] || '0', 10);
  var secs = parseInt(m[5] || '0', 10);
  return (((weeks * 7 + days) * 24 + hours) * 60 + mins) * 60000 + secs * 1000;
}

function dayKey(d) {
  return d.getFullYear() * 10000 + (d.getMonth() + 1) * 100 + d.getDate();
}

function daysBetweenLocal(a, b) {
  var utcA = Date.UTC(a.getFullYear(), a.getMonth(), a.getDate());
  var utcB = Date.UTC(b.getFullYear(), b.getMonth(), b.getDate());
  return Math.round((utcB - utcA) / 86400000);
}

function cleanSummary(str) {
  if (!str) return 'Event';
  var s = str
    .replace(/\\,/g, ',')
    .replace(/\\;/g, ';')
    .replace(/\\n/gi, ' ')
    .replace(/\\\\/g, '\\')
    .replace(/\|/g, ' ')
    .replace(/\s+/g, ' ')
    .replace(/^\s+|\s+$/g, '');

  // Strip noisy RSVP/email prefixes so watch pill shows the actual event name
  s = s.replace(/^(maybe|tentative|accepted|declined|updated invitation|invitation|reminder|fwd?|re)\s*:\s*/i, '');
  s = s.replace(/^\s+|\s+$/g, '');

  // Trim cleanly at a word boundary when longer than 16 chars to avoid orphan trailing letters
  if (s.length > 16) {
    var cut = s.slice(0, 16);
    var lastSpace = cut.lastIndexOf(' ');
    if (lastSpace >= 7) {
      s = cut.slice(0, lastSpace);
    } else {
      s = cut;
    }
    s = s.replace(/[\s,:\-\/]+$/, '');
  }
  return s || 'Event';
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

function matchesRecurrenceOnDay(ev, occDay) {
  var rrule = ev.rrule;
  var startDate = ev.allDay ? ev.allDayStart : ev.dtstart;
  var untilDate = rrule.UNTIL ? parseIcsDate(rrule.UNTIL, true) : null;
  if (untilDate && occDay.getTime() > untilDate.getTime()) return false;
  if (ev.exdates && ev.exdates[dayKey(occDay)]) return false;

  var diffDays = daysBetweenLocal(startDate, occDay);
  if (diffDays < 0) return false;

  var interval = Math.max(1, parseInt(rrule.INTERVAL || '1', 10) || 1);
  var count = rrule.COUNT ? parseInt(rrule.COUNT, 10) : 0;
  var freq = rrule.FREQ;

  if (freq === 'DAILY') {
    if ((diffDays % interval) !== 0) return false;
    if (count > 0 && Math.floor(diffDays / interval) >= count) return false;
    return true;
  }
  if (freq === 'WEEKLY') {
    var startWeekSun = diffDays + startDate.getDay();
    var diffWeeks = Math.floor(startWeekSun / 7);
    if ((diffWeeks % interval) !== 0) return false;
    var dayCode = DAY_CODES[occDay.getDay()];
    var matchesDay = rrule.BYDAY
      ? (rrule.BYDAY.indexOf(dayCode) !== -1)
      : (occDay.getDay() === startDate.getDay());
    if (!matchesDay) return false;
    if (count > 0) {
      var perWeek = rrule.BYDAY ? rrule.BYDAY.split(',').length : 1;
      if (Math.floor(diffWeeks / interval) * perWeek >= count) return false;
    }
    return true;
  }
  if (freq === 'MONTHLY') {
    var diffMonths = (occDay.getFullYear() - startDate.getFullYear()) * 12 +
      (occDay.getMonth() - startDate.getMonth());
    if (diffMonths < 0 || (diffMonths % interval) !== 0) return false;
    if (count > 0 && Math.floor(diffMonths / interval) >= count) return false;
    var targetDom = rrule.BYMONTHDAY ? parseInt(rrule.BYMONTHDAY, 10) : startDate.getDate();
    return occDay.getDate() === targetDom;
  }
  if (freq === 'YEARLY') {
    var diffYears = occDay.getFullYear() - startDate.getFullYear();
    if (diffYears < 0 || (diffYears % interval) !== 0) return false;
    if (count > 0 && Math.floor(diffYears / interval) >= count) return false;
    var targetMo = rrule.BYMONTH ? (parseInt(rrule.BYMONTH, 10) - 1) : startDate.getMonth();
    var targetDay = rrule.BYMONTHDAY ? parseInt(rrule.BYMONTHDAY, 10) : startDate.getDate();
    return occDay.getMonth() === targetMo && occDay.getDate() === targetDay;
  }
  return false;
}

function parseIcsEvents(icsText, nowDate, maxEvents, calIdx) {
  var lines = unfoldLines(icsText);
  var startOfToday = new Date(nowDate.getFullYear(), nowDate.getMonth(), nowDate.getDate(), 0, 0, 0);
  var todayMs = startOfToday.getTime();
  var nowMin = nowDate.getHours() * 60 + nowDate.getMinutes();
  var windowMinStart = Math.max(0, nowMin - 120);
  var windowMinEnd = 36 * 60;
  var cal = (typeof calIdx === 'number') ? (calIdx & 3) : 0;

  var rawEvents = [];
  var cur = null;

  for (var i = 0; i < lines.length; i++) {
    var line = lines[i];
    if (line === 'BEGIN:VEVENT') {
      cur = { exdates: {} };
      continue;
    }
    if (line === 'END:VEVENT') {
      if (cur && (cur.dtstart || cur.allDayStart)) {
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
      var dateOnly = parseDateOnly(val);
      if (dateOnly) {
        cur.allDay = true;
        cur.allDayStart = dateOnly;
      } else {
        cur.dtstart = parseIcsDate(val, false);
      }
    } else if (key === 'DTEND') {
      var endDateOnly = parseDateOnly(val);
      if (endDateOnly) {
        cur.allDayEnd = endDateOnly;
      } else {
        cur.dtend = parseIcsDate(val, false);
      }
    } else if (key === 'DURATION') {
      cur.durationMs = parseIcsDurationMs(val);
    } else if (key === 'SUMMARY') {
      cur.summary = cleanSummary(val);
    } else if (key === 'RRULE') {
      cur.rrule = parseRRule(val);
    } else if (key === 'STATUS') {
      cur.status = val.toUpperCase();
    } else if (key === 'EXDATE') {
      var exList = val.split(',');
      for (var ex = 0; ex < exList.length; ex++) {
        var exd = parseIcsDate(exList[ex], true);
        if (exd) {
          cur.exdates[dayKey(exd)] = true;
        }
      }
    }
  }

  var timedResults = [];
  var allDayResults = [];

  for (var j = 0; j < rawEvents.length; j++) {
    var ev = rawEvents[j];
    if (ev.status === 'CANCELLED') continue;

    if (ev.allDay && ev.allDayStart) {
      var spanDays = 1;
      if (ev.allDayEnd) {
        spanDays = Math.max(1, daysBetweenLocal(ev.allDayStart, ev.allDayEnd));
      } else if (ev.durationMs && ev.durationMs >= 86400000) {
        spanDays = Math.max(1, Math.round(ev.durationMs / 86400000));
      }

      var happensToday = false;
      if (!ev.rrule || !ev.rrule.FREQ) {
        var dFromStart = daysBetweenLocal(ev.allDayStart, startOfToday);
        if (dFromStart >= 0 && dFromStart < spanDays && !(ev.exdates && ev.exdates[dayKey(startOfToday)])) {
          happensToday = true;
        }
      } else {
        happensToday = matchesRecurrenceOnDay(ev, startOfToday);
      }

      if (happensToday && allDayResults.length < 2) {
        allDayResults.push({
          startMin: 0,
          endMin: 1440,
          title: ev.summary || 'Event',
          calIdx: cal,
          allDay: true
        });
      }
      continue;
    }

    if (!ev.dtstart) continue;

    var durMs = 30 * 60 * 1000;
    if (ev.dtend) {
      durMs = ev.dtend.getTime() - ev.dtstart.getTime();
    } else if (ev.durationMs && ev.durationMs > 0) {
      durMs = ev.durationMs;
    }
    if (durMs <= 0) durMs = 30 * 60 * 1000;
    var durMin = Math.max(15, Math.min(720, Math.round(durMs / 60000)));

    var candidates = [];
    if (!ev.rrule || !ev.rrule.FREQ) {
      candidates.push(ev.dtstart);
    } else {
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
        if (matchesRecurrenceOnDay(ev, occ)) {
          candidates.push(occ);
        }
      }
    }

    for (var k = 0; k < candidates.length; k++) {
      var startMin = Math.round((candidates[k].getTime() - todayMs) / 60000);
      var endMin = startMin + durMin;
      if (endMin > windowMinStart && startMin < windowMinEnd) {
        timedResults.push({
          startMin: Math.max(0, startMin),
          endMin: Math.min(2160, endMin),
          title: ev.summary || 'Event',
          calIdx: cal,
          allDay: false
        });
      }
    }
  }

  timedResults.sort(function(a, b) {
    return a.startMin - b.startMin;
  });

  var cap = maxEvents || 10;
  var timedCap = Math.max(0, cap - allDayResults.length);
  return timedResults.slice(0, timedCap).concat(allDayResults);
}

module.exports = {
  parseIcsEvents: parseIcsEvents
};
