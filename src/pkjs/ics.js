// Lightweight RFC 5545 iCalendar (.ics) parser for PebbleKit JS
// Extracts timed events (today / early tomorrow) and today's all-day events.
// Supports VTIMEZONE/TZID, UID + RECURRENCE-ID overrides, RDATE, EXDATE,
// DAILY/WEEKLY/MONTHLY(BYDAY & BYMONTHDAY)/YEARLY recurrences, streaming low-memory
// parsing for large feeds, and UTF-8-safe title normalization for Pebble fonts.

var DAY_CODES = ['SU', 'MO', 'TU', 'WE', 'TH', 'FR', 'SA'];

// Fallback standard offsets (minutes from UTC) only used if a TZID is referenced
// without a VTIMEZONE block in the feed.
var FALLBACK_TZ_OFFSETS = {
  'UTC': 0,
  'ETC/UTC': 0,
  'GMT': 0,
  'ETC/GMT': 0,
  'Z': 0,
  'AMERICA/PHOENIX': -420,
  'US/ARIZONA': -420,
  'PACIFIC/HONOLULU': -600,
  'ASIA/TOKYO': 540,
  'ASIA/SINGAPORE': 480,
  'ASIA/KOLKATA': 330,
  'ASIA/DUBAI': 240
};

function forEachLogicalLine(raw, cb, shouldKeepLine) {
  if (!raw) return;
  var len = raw.length;
  var pos = 0;
  var current = null;

  while (pos < len) {
    var nl = raw.indexOf('\n', pos);
    var end = (nl === -1) ? len : nl;
    var lineEnd = (end > pos && raw.charCodeAt(end - 1) === 13) ? (end - 1) : end;
    var first = (lineEnd > pos) ? raw.charCodeAt(pos) : -1;

    if (first === 32 || first === 9) {
      // RFC 5545 folded continuation line (starts with space or tab)
      if (current !== null) {
        current += raw.slice(pos + 1, lineEnd);
      }
    } else {
      if (current !== null) {
        cb(current);
      }
      if (!shouldKeepLine || shouldKeepLine(raw, pos, lineEnd)) {
        current = raw.slice(pos, lineEnd);
      } else {
        current = null;
      }
    }

    pos = (nl === -1) ? len : (nl + 1);
  }
  if (current !== null) {
    cb(current);
  }
}

var VEVENT_PROP_PREFIXES = [
  'BEGIN:', 'END:',
  'UID:', 'UID;',
  'DTSTART:', 'DTSTART;',
  'DTEND:', 'DTEND;',
  'RECURRENCE-ID:', 'RECURRENCE-ID;',
  'DURATION:', 'DURATION;',
  'SUMMARY:', 'SUMMARY;',
  'RRULE:', 'RRULE;',
  'STATUS:', 'STATUS;',
  'EXDATE:', 'EXDATE;',
  'RDATE:', 'RDATE;'
];

function isRelevantVeventLine(raw, pos, lineEnd) {
  var lineLen = lineEnd - pos;
  if (lineLen < 4) return false;
  var headLen = lineLen < 15 ? lineLen : 15;
  var head = raw.slice(pos, pos + headLen).toUpperCase();
  for (var i = 0; i < VEVENT_PROP_PREFIXES.length; i++) {
    if (head.indexOf(VEVENT_PROP_PREFIXES[i]) === 0) {
      return true;
    }
  }
  return false;
}

function extractParam(keyPart, paramName) {
  if (!keyPart || keyPart.indexOf(';') === -1) return '';
  var parts = keyPart.split(';');
  var target = paramName.toUpperCase() + '=';
  for (var i = 1; i < parts.length; i++) {
    var p = parts[i];
    if (p.toUpperCase().indexOf(target) === 0) {
      var v = p.slice(target.length).replace(/^\s+|\s+$/g, '');
      if (v.length >= 2 && v.charAt(0) === '"' && v.charAt(v.length - 1) === '"') {
        v = v.slice(1, -1);
      }
      return v;
    }
  }
  return '';
}

function parseTzOffsetMin(str) {
  if (!str) return null;
  var m = str.replace(/^\s+|\s+$/g, '').match(/^([+-])(\d{2})(\d{2})(?:\d{2})?$/);
  if (!m) return null;
  var sign = (m[1] === '-') ? -1 : 1;
  return sign * (parseInt(m[2], 10) * 60 + parseInt(m[3], 10));
}

function parseDateOnly(val) {
  if (!val) return null;
  var m = val.replace(/^\s+|\s+$/g, '').match(/^(\d{4})(\d{2})(\d{2})$/);
  if (!m) return null;
  return new Date(parseInt(m[1], 10), parseInt(m[2], 10) - 1, parseInt(m[3], 10), 0, 0, 0);
}

function parseWallClock(val) {
  if (!val) return null;
  var m = val.replace(/^\s+|\s+$/g, '').match(/^(\d{4})(\d{2})(\d{2})T(\d{2})(\d{2})(\d{2})(Z?)$/);
  if (!m) return null;
  return {
    y: parseInt(m[1], 10),
    mo: parseInt(m[2], 10) - 1,
    d: parseInt(m[3], 10),
    hh: parseInt(m[4], 10),
    mm: parseInt(m[5], 10),
    ss: parseInt(m[6], 10),
    isUtc: m[7] === 'Z'
  };
}

function nthWeekdayOfMonth(year, month0, dayIdx, nth) {
  var daysInMonth = new Date(year, month0 + 1, 0).getDate();
  if (nth > 0) {
    var firstDow = new Date(year, month0, 1).getDay();
    var delta = (dayIdx - firstDow + 7) % 7;
    var dom = 1 + delta + (nth - 1) * 7;
    if (dom > daysInMonth) return null;
    return dom;
  }
  if (nth < 0) {
    var lastDow = new Date(year, month0, daysInMonth).getDay();
    var back = (lastDow - dayIdx + 7) % 7;
    var domNeg = daysInMonth - back + (nth + 1) * 7;
    if (domNeg < 1) return null;
    return domNeg;
  }
  return 1;
}

function latestRuleTransitionMs(comp, nowDate) {
  if (!comp || !comp.dtstart) return null;
  var wc = comp.dtstart;
  var baseMs = Date.UTC(wc.y, wc.mo, wc.d, wc.hh, wc.mm, wc.ss);
  var nowMs = nowDate.getTime();
  if (baseMs > nowMs) return null;

  if (!comp.rrule || comp.rrule.FREQ !== 'YEARLY') {
    return baseMs;
  }

  var r = comp.rrule;
  var mo = r.BYMONTH ? (parseInt(r.BYMONTH, 10) - 1) : wc.mo;
  var best = baseMs;
  var yr = nowDate.getUTCFullYear();

  for (var y = yr - 1; y <= yr; y++) {
    if (y < wc.y) continue;
    var dom = wc.d;
    if (r.BYDAY) {
      var bm = r.BYDAY.match(/^([+-]?\d+)?([A-Z]{2})$/);
      if (bm) {
        var nth = bm[1] ? parseInt(bm[1], 10) : 1;
        var dIdx = DAY_CODES.indexOf(bm[2]);
        if (dIdx !== -1) {
          var calc = nthWeekdayOfMonth(y, mo, dIdx, nth);
          if (calc !== null) dom = calc;
        }
      }
    } else if (r.BYMONTHDAY) {
      dom = parseInt(r.BYMONTHDAY, 10) || wc.d;
    }
    var offFrom = (typeof comp.offsetFrom === 'number') ? comp.offsetFrom : 0;
    var tMs = Date.UTC(y, mo, dom, wc.hh, wc.mm, wc.ss) - offFrom * 60000;
    if (tMs <= nowMs && tMs > best) {
      best = tMs;
    }
  }
  return best;
}

function resolveTimezoneOffsets(vtzMap, nowDate) {
  var resolved = {};
  for (var tzid in vtzMap) {
    if (!vtzMap.hasOwnProperty(tzid)) continue;
    var comps = vtzMap[tzid];
    var bestMs = -1e18;
    var bestOff = null;
    var fallbackOff = null;

    for (var i = 0; i < comps.length; i++) {
      var c = comps[i];
      if (typeof c.offsetTo !== 'number') continue;
      if (fallbackOff === null) fallbackOff = c.offsetTo;
      var tMs = latestRuleTransitionMs(c, nowDate);
      if (tMs !== null && tMs >= bestMs) {
        bestMs = tMs;
        bestOff = c.offsetTo;
      }
    }
    if (bestOff !== null) {
      resolved[tzid] = bestOff;
      resolved[tzid.toUpperCase()] = bestOff;
    } else if (fallbackOff !== null) {
      resolved[tzid] = fallbackOff;
      resolved[tzid.toUpperCase()] = fallbackOff;
    }
  }
  return resolved;
}

function lookupTzOffsetMin(tzid, tzOffsets) {
  if (!tzid) return null;
  if (tzOffsets && typeof tzOffsets[tzid] === 'number') return tzOffsets[tzid];
  var upper = tzid.toUpperCase();
  if (tzOffsets && typeof tzOffsets[upper] === 'number') return tzOffsets[upper];
  if (typeof FALLBACK_TZ_OFFSETS[upper] === 'number') return FALLBACK_TZ_OFFSETS[upper];
  return null;
}

function parseIcsDate(val, allowDateOnly, tzid, tzOffsets) {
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

  var wc = parseWallClock(val);
  if (!wc) return null;

  if (wc.isUtc) {
    return new Date(Date.UTC(wc.y, wc.mo, wc.d, wc.hh, wc.mm, wc.ss));
  }
  if (tzid) {
    var offMin = lookupTzOffsetMin(tzid, tzOffsets);
    if (offMin !== null) {
      return new Date(Date.UTC(wc.y, wc.mo, wc.d, wc.hh, wc.mm, wc.ss) - offMin * 60000);
    }
  }
  return new Date(wc.y, wc.mo, wc.d, wc.hh, wc.mm, wc.ss);
}

function parseIcsDurationMs(val) {
  if (!val) return 0;
  var m = val.match(/^[+-]?P(?:(\d+)W)?(?:(\d+)D)?(?:T(?:(\d+)H)?(?:(\d+)M)?(?:(\d+)S)?)?$/i);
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

function utf8ByteLen(str) {
  var bytes = 0;
  for (var i = 0; i < str.length; i++) {
    var c = str.charCodeAt(i);
    if (c < 0x80) bytes += 1;
    else if (c < 0x800) bytes += 2;
    else bytes += 3;
  }
  return bytes;
}

function sliceUtf8Bytes(str, maxBytes) {
  var bytes = 0;
  var end = 0;
  for (var i = 0; i < str.length; i++) {
    var c = str.charCodeAt(i);
    var add = (c < 0x80) ? 1 : (c < 0x800 ? 2 : 3);
    if (bytes + add > maxBytes) break;
    bytes += add;
    end = i + 1;
  }
  return str.slice(0, end);
}

function cleanSummary(str) {
  if (!str) return 'Event';
  var s = str
    .replace(/\\,/g, ',')
    .replace(/\\;/g, ';')
    .replace(/\\n/gi, ' ')
    .replace(/\\\\/g, '\\')
    .replace(/\|/g, ' ')
    // Normalize typographic punctuation to ASCII so Pebble bitmap fonts render cleanly
    .replace(/[\u2018\u2019\u02BC]/g, "'")
    .replace(/[\u201C\u201D]/g, '"')
    .replace(/[\u2013\u2014\u2212]/g, '-')
    .replace(/\u2026/g, '...')
    .replace(/\u00A0/g, ' ')
    // Strip emojis (UTF-16 surrogates), dingbats, variation selectors, and ZWJ
    .replace(/[\uD800-\uDFFF]/g, '')
    .replace(/[\u2600-\u27BF\uFE0E\uFE0F\u200D]/g, '')
    .replace(/\s+/g, ' ')
    .replace(/^\s+|\s+$/g, '');

  // Strip noisy RSVP/email prefixes so watch pill shows the actual event name
  s = s.replace(/^(maybe|tentative|accepted|declined|updated invitation|invitation|reminder|canceled|cancelled|fwd?|re)\s*:\s*/i, '');
  s = s.replace(/^\s+|\s+$/g, '');

  // Trim cleanly at a word boundary while guaranteeing <= 16 UTF-8 bytes
  if (utf8ByteLen(s) > 16) {
    var cut = sliceUtf8Bytes(s, 16);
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

function matchesByDayMonthly(byDayStr, occDay) {
  var dowCode = DAY_CODES[occDay.getDay()];
  var dom = occDay.getDate();
  var daysInMonth = new Date(occDay.getFullYear(), occDay.getMonth() + 1, 0).getDate();
  var nthPos = Math.floor((dom - 1) / 7) + 1;
  var nthNeg = -Math.floor((daysInMonth - dom) / 7) - 1;

  var tokens = byDayStr.split(',');
  for (var i = 0; i < tokens.length; i++) {
    var m = tokens[i].match(/^([+-]?\d+)?([A-Z]{2})$/);
    if (!m || m[2] !== dowCode) continue;
    if (!m[1]) return true;
    var pos = parseInt(m[1], 10);
    if (pos > 0 && nthPos === pos) return true;
    if (pos < 0 && nthNeg === pos) return true;
  }
  return false;
}

function matchesRecurrenceOnDay(ev, occDay, tzOffsets) {
  var rrule = ev.rrule;
  var startDate = ev.allDay ? ev.allDayStart : ev.dtstart;
  var untilDate = rrule.UNTIL ? parseIcsDate(rrule.UNTIL, true, '', tzOffsets) : null;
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
    var wkstIdx = rrule.WKST ? DAY_CODES.indexOf(rrule.WKST) : 1; // RFC default MO
    if (wkstIdx < 0) wkstIdx = 1;
    var startOffsetInWeek = (startDate.getDay() - wkstIdx + 7) % 7;
    var diffWeeks = Math.floor((diffDays + startOffsetInWeek) / 7);
    if ((diffWeeks % interval) !== 0) return false;
    var dayCode = DAY_CODES[occDay.getDay()];
    var matchesDay = false;
    if (rrule.BYDAY) {
      var list = rrule.BYDAY.split(',');
      for (var w = 0; w < list.length; w++) {
        if (list[w].slice(-2) === dayCode) {
          matchesDay = true;
          break;
        }
      }
    } else {
      matchesDay = (occDay.getDay() === startDate.getDay());
    }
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
    if (rrule.BYDAY) {
      return matchesByDayMonthly(rrule.BYDAY, occDay);
    }
    if (rrule.BYMONTHDAY) {
      var daysInMo = new Date(occDay.getFullYear(), occDay.getMonth() + 1, 0).getDate();
      var domList = rrule.BYMONTHDAY.split(',');
      for (var d = 0; d < domList.length; d++) {
        var target = parseInt(domList[d], 10);
        if (target < 0) target = daysInMo + target + 1;
        if (occDay.getDate() === target) return true;
      }
      return false;
    }
    return occDay.getDate() === startDate.getDate();
  }
  if (freq === 'YEARLY') {
    var diffYears = occDay.getFullYear() - startDate.getFullYear();
    if (diffYears < 0 || (diffYears % interval) !== 0) return false;
    if (count > 0 && Math.floor(diffYears / interval) >= count) return false;
    var targetMo = rrule.BYMONTH ? (parseInt(rrule.BYMONTH, 10) - 1) : startDate.getMonth();
    if (occDay.getMonth() !== targetMo) return false;
    if (rrule.BYDAY) {
      return matchesByDayMonthly(rrule.BYDAY, occDay);
    }
    var targetDay = rrule.BYMONTHDAY ? parseInt(rrule.BYMONTHDAY, 10) : startDate.getDate();
    return occDay.getDate() === targetDay;
  }
  return false;
}

function parseIcsEvents(icsText, nowDate, maxEvents, calIdx) {
  var startOfToday = new Date(nowDate.getFullYear(), nowDate.getMonth(), nowDate.getDate(), 0, 0, 0);
  var todayMs = startOfToday.getTime();
  var nowMin = nowDate.getHours() * 60 + nowDate.getMinutes();
  var windowMinStart = Math.max(0, nowMin - 120);
  var windowMinEnd = 36 * 60;
  var cal = (typeof calIdx === 'number') ? (calIdx & 3) : 0;

  // Coarse keep bounds for non-recurring single events (reduces memory on multi-year feeds)
  var coarseMinMs = todayMs - 2 * 86400000;
  var coarseMaxMs = todayMs + 3 * 86400000;

  // Pass 1: jump directly to VTIMEZONE blocks (avoids scanning/allocating VEVENT lines twice)
  var vtzMap = {};
  var scanPos = 0;
  while (scanPos < icsText.length) {
    var tzStart = icsText.indexOf('BEGIN:VTIMEZONE', scanPos);
    if (tzStart === -1) break;
    if (tzStart > 0) {
      var prevCh = icsText.charCodeAt(tzStart - 1);
      if (prevCh !== 10 && prevCh !== 13) {
        scanPos = tzStart + 15;
        continue;
      }
    }
    var tzEnd = icsText.indexOf('END:VTIMEZONE', tzStart + 15);
    if (tzEnd === -1) break;
    var tzBlock = icsText.slice(tzStart, tzEnd + 13);
    scanPos = tzEnd + 13;

    var curTzid = '';
    var curTzComps = [];
    var curTzSub = null;
    forEachLogicalLine(tzBlock, function(line) {
      var trimmed = line.replace(/^\s+|\s+$/g, '');
      if (trimmed === 'BEGIN:STANDARD' || trimmed === 'BEGIN:DAYLIGHT') {
        curTzSub = {};
        return;
      }
      if (trimmed === 'END:STANDARD' || trimmed === 'END:DAYLIGHT') {
        if (curTzSub) curTzComps.push(curTzSub);
        curTzSub = null;
        return;
      }
      var colon = line.indexOf(':');
      if (colon === -1) return;
      var key = line.slice(0, colon).split(';')[0].toUpperCase();
      var val = line.slice(colon + 1);

      if (!curTzSub && key === 'TZID') {
        curTzid = val.replace(/^\s+|\s+$/g, '');
      } else if (curTzSub) {
        if (key === 'TZOFFSETTO') {
          curTzSub.offsetTo = parseTzOffsetMin(val);
        } else if (key === 'TZOFFSETFROM') {
          curTzSub.offsetFrom = parseTzOffsetMin(val);
        } else if (key === 'DTSTART') {
          curTzSub.dtstart = parseWallClock(val);
        } else if (key === 'RRULE') {
          curTzSub.rrule = parseRRule(val);
        }
      }
    });
    if (curTzid && curTzComps.length > 0) {
      vtzMap[curTzid] = curTzComps;
    }
  }

  var tzOffsets = resolveTimezoneOffsets(vtzMap, nowDate);

  // Pass 2: stream relevant VEVENT lines only (skips unfolding DESCRIPTION/ATTENDEE blobs)
  var rawEvents = [];
  var overridesByUid = {};
  var cur = null;
  var inValarm = false;

  forEachLogicalLine(icsText, function(line) {
    var trimmed = line.replace(/^\s+|\s+$/g, '');
    if (trimmed === 'BEGIN:VEVENT') {
      inValarm = false;
      cur = { exdates: {}, rdates: [] };
      return;
    }
    if (trimmed === 'END:VEVENT') {
      inValarm = false;
      if (cur) {
        // Always register RECURRENCE-ID overrides (even CANCELLED ones!) so the master RRULE
        // suppresses the moved or cancelled occurrence on that day.
        if (cur.uid && cur.recurrenceIdDate) {
          if (!overridesByUid[cur.uid]) overridesByUid[cur.uid] = {};
          overridesByUid[cur.uid][dayKey(cur.recurrenceIdDate)] = true;
        }

        if ((cur.dtstart || cur.allDayStart) && cur.status !== 'CANCELLED') {
          var keep = false;
          if (cur.rdates && cur.rdates.length > 0) {
            keep = true;
          } else if (cur.rrule && cur.rrule.FREQ) {
            // Drop long-expired recurring series early to save memory on multi-year feeds
            var untilD = cur.rrule.UNTIL ? parseIcsDate(cur.rrule.UNTIL, true, '', tzOffsets) : null;
            if (!untilD || untilD.getTime() >= coarseMinMs) {
              keep = true;
            }
          } else if (cur.allDay && cur.allDayStart) {
            var adStart = cur.allDayStart.getTime();
            var adEnd = cur.allDayEnd ? cur.allDayEnd.getTime() : (adStart + Math.max(86400000, cur.durationMs || 86400000));
            if (adEnd >= coarseMinMs && adStart <= coarseMaxMs) keep = true;
          } else if (cur.dtstart) {
            var evStart = cur.dtstart.getTime();
            var evEnd = cur.dtend ? cur.dtend.getTime() : (evStart + Math.max(1800000, cur.durationMs || 1800000));
            if (evEnd >= coarseMinMs && evStart <= coarseMaxMs) keep = true;
          }
          if (keep) {
            rawEvents.push(cur);
          }
        }
      }
      cur = null;
      return;
    }
    if (trimmed === 'BEGIN:VALARM') {
      inValarm = true;
      return;
    }
    if (trimmed === 'END:VALARM') {
      inValarm = false;
      return;
    }
    if (inValarm || !cur) return;

    var colon = line.indexOf(':');
    if (colon === -1) return;
    var keyPart = line.slice(0, colon);
    var val = line.slice(colon + 1);
    var key = keyPart.split(';')[0].toUpperCase();

    if (key === 'UID') {
      cur.uid = val.replace(/^\s+|\s+$/g, '');
    } else if (key === 'DTSTART') {
      var dateOnly = parseDateOnly(val);
      if (dateOnly) {
        cur.allDay = true;
        cur.allDayStart = dateOnly;
      } else {
        var tzid = extractParam(keyPart, 'TZID');
        cur.dtstartTzid = tzid;
        cur.dtstartWall = parseWallClock(val);
        cur.dtstart = parseIcsDate(val, false, tzid, tzOffsets);
      }
    } else if (key === 'DTEND') {
      var endDateOnly = parseDateOnly(val);
      if (endDateOnly) {
        cur.allDayEnd = endDateOnly;
      } else {
        var endTzid = extractParam(keyPart, 'TZID') || cur.dtstartTzid || '';
        cur.dtend = parseIcsDate(val, false, endTzid, tzOffsets);
      }
    } else if (key === 'RECURRENCE-ID') {
      var recDateOnly = parseDateOnly(val);
      if (recDateOnly) {
        cur.recurrenceIdDate = recDateOnly;
      } else {
        var recTzid = extractParam(keyPart, 'TZID');
        cur.recurrenceIdDate = parseIcsDate(val, true, recTzid, tzOffsets);
      }
    } else if (key === 'DURATION') {
      cur.durationMs = parseIcsDurationMs(val);
    } else if (key === 'SUMMARY') {
      cur.summary = cleanSummary(val);
    } else if (key === 'RRULE') {
      cur.rrule = parseRRule(val);
    } else if (key === 'STATUS') {
      cur.status = val.replace(/^\s+|\s+$/g, '').toUpperCase();
    } else if (key === 'EXDATE') {
      var exTzid = extractParam(keyPart, 'TZID');
      var exList = val.split(',');
      for (var ex = 0; ex < exList.length; ex++) {
        var exd = parseDateOnly(exList[ex]) || parseIcsDate(exList[ex], true, exTzid, tzOffsets);
        if (exd) {
          cur.exdates[dayKey(exd)] = true;
        }
      }
    } else if (key === 'RDATE') {
      var rTzid = extractParam(keyPart, 'TZID');
      var rList = val.split(',');
      for (var rd = 0; rd < rList.length; rd++) {
        var rdd = parseDateOnly(rList[rd]) || parseIcsDate(rList[rd], true, rTzid, tzOffsets);
        if (rdd) {
          cur.rdates.push(rdd);
        }
      }
    }
  }, isRelevantVeventLine);

  var timedResults = [];
  var allDayResults = [];

  for (var j = 0; j < rawEvents.length; j++) {
    var ev = rawEvents[j];
    var uidOverrides = (ev.uid && !ev.recurrenceIdDate) ? overridesByUid[ev.uid] : null;

    if (ev.allDay && ev.allDayStart) {
      var spanDays = 1;
      if (ev.allDayEnd) {
        spanDays = Math.max(1, daysBetweenLocal(ev.allDayStart, ev.allDayEnd));
      } else if (ev.durationMs && ev.durationMs >= 86400000) {
        spanDays = Math.max(1, Math.round(ev.durationMs / 86400000));
      }

      var happensToday = false;
      var todayKeyVal = dayKey(startOfToday);
      var suppressed = (ev.exdates && ev.exdates[todayKeyVal]) ||
        (uidOverrides && uidOverrides[todayKeyVal]);

      if (!suppressed) {
        if (!ev.rrule || !ev.rrule.FREQ) {
          var dFromStart = daysBetweenLocal(ev.allDayStart, startOfToday);
          if (dFromStart >= 0 && dFromStart < spanDays) {
            happensToday = true;
          }
        } else {
          happensToday = matchesRecurrenceOnDay(ev, startOfToday, tzOffsets);
        }
        if (!happensToday && ev.rdates && ev.rdates.length > 0) {
          for (var ra = 0; ra < ev.rdates.length; ra++) {
            if (dayKey(ev.rdates[ra]) === todayKeyVal) {
              happensToday = true;
              break;
            }
          }
        }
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
      var activeTzOff = ev.dtstartTzid ? lookupTzOffsetMin(ev.dtstartTzid, tzOffsets) : null;
      // Include yesterday (-1) in case an overnight meeting spans past midnight into today;
      // use calendar-day arithmetic so 23h/25h DST transitions never duplicate or skip a day.
      for (var dOff = -1; dOff <= 1; dOff++) {
        var targetDay = new Date(
          nowDate.getFullYear(),
          nowDate.getMonth(),
          nowDate.getDate() + dOff,
          0, 0, 0
        );
        var occ;
        if (activeTzOff !== null && ev.dtstartWall && !ev.dtstartWall.isUtc) {
          // DST-accurate wall-clock conversion in the event's own timezone
          occ = new Date(
            Date.UTC(
              targetDay.getFullYear(),
              targetDay.getMonth(),
              targetDay.getDate(),
              ev.dtstartWall.hh,
              ev.dtstartWall.mm,
              0
            ) - activeTzOff * 60000
          );
        } else {
          occ = new Date(
            targetDay.getFullYear(),
            targetDay.getMonth(),
            targetDay.getDate(),
            ev.dtstart.getHours(),
            ev.dtstart.getMinutes(),
            0
          );
        }
        if (occ.getTime() < ev.dtstart.getTime()) continue;
        if (uidOverrides && uidOverrides[dayKey(occ)]) continue;
        if (matchesRecurrenceOnDay(ev, occ, tzOffsets)) {
          candidates.push(occ);
        }
      }
    }

    if (ev.rdates && ev.rdates.length > 0) {
      for (var rt = 0; rt < ev.rdates.length; rt++) {
        var rdDate = ev.rdates[rt];
        var rdKey = dayKey(rdDate);
        if ((ev.exdates && ev.exdates[rdKey]) || (uidOverrides && uidOverrides[rdKey])) continue;
        candidates.push(rdDate);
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
  parseIcsEvents: parseIcsEvents,
  cleanSummary: cleanSummary
};
