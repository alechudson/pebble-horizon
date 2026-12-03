// Self-contained mobile configuration page for Horizon (zero external dependencies)

function escapeAttr(str) {
  return String(str || '')
    .replace(/&/g, '&amp;')
    .replace(/"/g, '&quot;')
    .replace(/</g, '&lt;')
    .replace(/>/g, '&gt;');
}

function buildConfigUrl(settings) {
  var s = settings || {};
  var html = [
    '<!DOCTYPE html><html><head><meta charset="utf-8">',
    '<meta name="viewport" content="width=device-width,initial-scale=1">',
    '<title>Horizon Settings</title>',
    '<style>',
    'body{font-family:-apple-system,BlinkMacSystemFont,sans-serif;background:#f4f4f2;color:#18181b;margin:0;padding:16px;}',
    '.wrap{max-width:480px;margin:0 auto;}',
    'h1{font-size:22px;margin:0 0 4px;letter-spacing:.04em;}',
    '.sub{font-size:13px;color:#52525b;margin:0 0 16px;}',
    '.card{background:#fff;border:1px solid #d4d4d8;border-radius:10px;padding:14px;margin-bottom:12px;}',
    '.card h2{font-size:12px;text-transform:uppercase;letter-spacing:.08em;color:#71717a;margin:0 0 10px;}',
    'label{display:block;font-size:14px;font-weight:600;margin:10px 0 4px;}',
    'label.row{display:flex;align-items:center;justify-content:space-between;margin:8px 0;font-weight:500;}',
    'input[type=text],input[type=url],select{width:100%;box-sizing:border-box;padding:10px;border:1px solid #d4d4d8;border-radius:6px;font-size:14px;background:#fafafa;}',
    'input[type=checkbox]{width:20px;height:20px;accent-color:#ea580c;}',
    '.btn-row{display:flex;gap:8px;margin-top:6px;}',
    'button{cursor:pointer;border:0;border-radius:8px;font-size:14px;font-weight:600;padding:11px 14px;}',
    '.btn-sec{background:#e4e4e7;color:#18181b;white-space:nowrap;}',
    '.btn-save{width:100%;background:#18181b;color:#fff;font-size:16px;padding:14px;margin-top:6px;}',
    '.hint{font-size:12px;color:#71717a;margin-top:4px;line-height:1.35;}',
    '#geoStatus{font-size:12px;color:#ea580c;margin-top:5px;}',
    '</style></head><body><div class="wrap">',
    '<h1>HORIZON</h1>',
    '<p class="sub">Unified Solar, Rain &amp; Agenda Watchface</p>',

    '<div class="card"><h2>Display &amp; Behavior</h2>',
    '<label for="theme">Theme</label>',
    '<select id="theme">',
    '<option value="2"' + (s.theme === 2 ? ' selected' : '') + '>Auto (Dark during Quiet Time)</option>',
    '<option value="0"' + (s.theme === 0 ? ' selected' : '') + '>Light Paper</option>',
    '<option value="1"' + (s.theme === 1 ? ' selected' : '') + '>Dark Night</option>',
    '</select>',
    '<label class="row"><span>Use Celsius (&deg;C)</span><input type="checkbox" id="useCelsius"' + (s.useCelsius ? ' checked' : '') + '></label>',
    '<label class="row"><span>Wrist-Flick Modes (12H / 24H / Steps)</span><input type="checkbox" id="flickEnabled"' + (s.flickEnabled !== false ? ' checked' : '') + '></label>',
    '<label class="row"><span>Vibrate on Bluetooth Disconnect</span><input type="checkbox" id="btVibe"' + (s.btVibe !== false ? ' checked' : '') + '></label>',
    '</div>',

    '<div class="card"><h2>Weather Location (Open-Meteo)</h2>',
    '<label class="row"><span>Auto-detect via Phone GPS</span><input type="checkbox" id="useGps"' + (s.useGps !== false ? ' checked' : '') + '></label>',
    '<label for="citySearch">Or Search City (no API key needed)</label>',
    '<div class="btn-row"><input type="text" id="citySearch" placeholder="e.g. Austin, Tokyo, London" value="' + escapeAttr(s.locationLabel) + '">',
    '<button type="button" class="btn-sec" id="lookupBtn">Lookup</button></div>',
    '<div id="geoStatus"></div>',
    '<div class="btn-row">',
    '<input type="text" id="lat" placeholder="Latitude" value="' + escapeAttr(s.lat) + '">',
    '<input type="text" id="lon" placeholder="Longitude" value="' + escapeAttr(s.lon) + '">',
    '</div>',
    '</div>',

    '<div class="card"><h2>Calendar Timeline (.ics Feed)</h2>',
    '<label for="icsUrl">iCal / .ics URL (optional)</label>',
    '<input type="url" id="icsUrl" placeholder="https://calendar.google.com/calendar/ical/.../basic.ics" value="' + escapeAttr(s.icsUrl) + '">',
    '<div class="hint">Paste a Google Calendar secret iCal link, iCloud, Fastmail, or Outlook .ics URL to plot meetings directly on the Horizon track.</div>',
    '<label class="row"><span>Show Demo Events when no feed is set</span><input type="checkbox" id="demoEvents"' + (s.demoEvents !== false ? ' checked' : '') + '></label>',
    '</div>',

    '<button type="button" class="btn-save" id="saveBtn">Save &amp; Sync to Pebble</button>',
    '</div>',

    '<script>',
    'function getReturnTo(){var m=location.search.match(/return_to=([^&]+)/);return m?decodeURIComponent(m[1]):"pebblejs://close#";}',
    'document.getElementById("lookupBtn").onclick=function(){',
    '  var q=document.getElementById("citySearch").value.trim();',
    '  var st=document.getElementById("geoStatus");',
    '  if(!q){st.textContent="Enter a city name first.";return;}',
    '  st.textContent="Searching...";',
    '  var xhr=new XMLHttpRequest();',
    '  xhr.open("GET","https://geocoding-api.open-meteo.com/v1/search?count=1&name="+encodeURIComponent(q),true);',
    '  xhr.onload=function(){',
    '    try{var d=JSON.parse(xhr.responseText);',
    '      if(d.results&&d.results.length){var r=d.results[0];',
    '        document.getElementById("lat").value=r.latitude.toFixed(4);',
    '        document.getElementById("lon").value=r.longitude.toFixed(4);',
    '        document.getElementById("useGps").checked=false;',
    '        st.textContent="Found: "+r.name+(r.admin1?", "+r.admin1:"")+" ("+r.country_code+")";',
    '      }else{st.textContent="City not found.";}',
    '    }catch(e){st.textContent="Lookup failed.";}',
    '  };',
    '  xhr.onerror=function(){st.textContent="Network error.";};',
    '  xhr.send();',
    '};',
    'document.getElementById("saveBtn").onclick=function(){',
    '  var cfg={',
    '    theme:parseInt(document.getElementById("theme").value,10),',
    '    useCelsius:document.getElementById("useCelsius").checked,',
    '    flickEnabled:document.getElementById("flickEnabled").checked,',
    '    btVibe:document.getElementById("btVibe").checked,',
    '    useGps:document.getElementById("useGps").checked,',
    '    locationLabel:document.getElementById("citySearch").value.trim(),',
    '    lat:document.getElementById("lat").value.trim(),',
    '    lon:document.getElementById("lon").value.trim(),',
    '    icsUrl:document.getElementById("icsUrl").value.trim(),',
    '    demoEvents:document.getElementById("demoEvents").checked',
    '  };',
    '  location.href=getReturnTo()+encodeURIComponent(JSON.stringify(cfg));',
    '};',
    '</script></body></html>'
  ].join('');

  return 'data:text/html;charset=utf-8,' + encodeURIComponent(html);
}

module.exports = {
  buildConfigUrl: buildConfigUrl
};
