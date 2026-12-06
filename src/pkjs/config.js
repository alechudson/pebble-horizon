// Self-contained mobile configuration page for Horizon (zero external hosting required)

function escapeAttr(str) {
  return String(str || '')
    .replace(/&/g, '&amp;')
    .replace(/"/g, '&quot;')
    .replace(/</g, '&lt;')
    .replace(/>/g, '&gt;');
}

function escapeJsonScript(obj) {
  return JSON.stringify(obj)
    .replace(/</g, '\\u003c')
    .replace(/>/g, '\\u003e')
    .replace(/&/g, '\\u0026')
    .replace(/\u2028/g, '\\u2028')
    .replace(/\u2029/g, '\\u2029');
}

function buildConfigUrl(settings, calStatuses) {
  var s = settings || {};
  var theme = (typeof s.theme === 'number') ? s.theme : 2;
  var palette = (typeof s.palette === 'number') ? s.palette : 0;
  var clockStyle = (typeof s.clockStyle === 'number') ? s.clockStyle : 0;
  var defaultMode = (typeof s.defaultMode === 'number') ? s.defaultMode : 0;

  var urls = [];
  if (s.icsUrls && s.icsUrls.length) {
    urls = s.icsUrls.slice(0, 4);
  } else if (s.icsUrl) {
    urls = [s.icsUrl];
  }
  if (urls.length === 0) {
    urls = [''];
  }

  var statuses = (calStatuses && typeof calStatuses === 'object') ? calStatuses : {};

  var palettes = [
    { id: 0, name: 'Horizon',    l: ['#000055', '#FF5500', '#00AAFF'], d: ['#555555', '#FF5500', '#FFAA00'] },
    { id: 1, name: 'Forest',     l: ['#005500', '#00AA55', '#AA5500'], d: ['#005500', '#00FF55', '#FFFFAA'] },
    { id: 2, name: 'Ocean',      l: ['#0055AA', '#0055FF', '#FFAA00'], d: ['#0055AA', '#00AAFF', '#00FFFF'] },
    { id: 3, name: 'Slate',      l: ['#5500AA', '#5500FF', '#55AAFF'], d: ['#5500AA', '#AA55FF', '#55FFFF'] },
    { id: 4, name: 'Monochrome', l: ['#000000', '#555555', '#AAAAAA'], d: ['#FFFFFF', '#AAAAAA', '#555555'] },
    { id: 5, name: 'Sunset',     l: ['#550000', '#AA0055', '#FF5500'], d: ['#550055', '#FF5500', '#FF55AA'] }
  ];

  var swHtml = [];
  for (var i = 0; i < palettes.length; i++) {
    var p = palettes[i];
    var sel = (palette === p.id) ? ' active' : '';
    swHtml.push(
      '<button type="button" class="pal' + sel + '" data-pal="' + p.id + '" ' +
      'data-l="' + p.l.join(',') + '" data-d="' + p.d.join(',') + '">' +
      '<span class="pal-dots">' +
      '<i style="background:' + p.l[0] + '"></i>' +
      '<i style="background:' + p.l[1] + '"></i>' +
      '<i style="background:' + p.l[2] + '"></i>' +
      '</span><span class="pal-name">' + p.name + '</span></button>'
    );
  }

  var html = [
    '<!DOCTYPE html><html><head><meta charset="utf-8">',
    '<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">',
    '<title>Horizon Settings</title>',
    '<style>',
    ':root{--bg:#f4f4f1;--card:#ffffff;--border:#e2e2df;--ink:#141416;--muted:#686870;--input:#f9f9f7;--accent:#ea580c;--btn:#141416;--btn-ink:#ffffff;--sec:#e7e7e4;--ok:#15803d;--ok-bg:#dcfce7;--err:#b91c1c;--err-bg:#fee2e2;}',
    '@media(prefers-color-scheme:dark){:root{--bg:#0e0f12;--card:#181a1f;--border:#2b2e36;--ink:#f4f4f6;--muted:#989aa4;--input:#111317;--accent:#f97316;--btn:#f4f4f6;--btn-ink:#111317;--sec:#262932;--ok:#4ade80;--ok-bg:#052e16;--err:#f87171;--err-bg:#450a0a;}}',
    '*{box-sizing:border-box;}',
    'body{font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif;background:var(--bg);color:var(--ink);margin:0;padding:18px 14px 32px;-webkit-font-smoothing:antialiased;}',
    '.wrap{max-width:480px;margin:0 auto;}',
    '.hdr{display:flex;align-items:baseline;justify-content:space-between;margin-bottom:4px;}',
    'h1{font-size:22px;font-weight:700;margin:0;letter-spacing:.06em;}',
    '.ver{font-size:12px;color:var(--muted);font-weight:600;}',
    '.sub{font-size:13px;color:var(--muted);margin:0 0 18px;line-height:1.4;}',
    '.card{background:var(--card);border:1px solid var(--border);border-radius:14px;padding:14px 16px;margin-bottom:14px;}',
    '.card h2{font-size:11px;font-weight:700;text-transform:uppercase;letter-spacing:.09em;color:var(--muted);margin:0 0 12px;}',
    'label.fld{display:block;font-size:13px;font-weight:600;margin:10px 0 6px;}',
    'label.fld.first{margin-top:0;}',
    'label.row{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:9px 0;border-top:1px solid var(--border);font-size:14px;font-weight:500;cursor:pointer;}',
    'label.row:first-of-type{border-top:0;padding-top:2px;}',
    'label.row.sep{border-top:1px solid var(--border);margin-top:10px;padding-top:12px;}',
    '.row-txt small{display:block;font-size:12px;color:var(--muted);font-weight:400;margin-top:2px;}',
    'input[type=text],input[type=url],select{width:100%;padding:10px 11px;border:1px solid var(--border);border-radius:9px;font-size:14px;background:var(--input);color:var(--ink);}',
    '.pal-grid{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;margin-top:4px;}',
    '.pal{display:flex;flex-direction:column;align-items:center;gap:6px;padding:10px 6px;border-radius:10px;border:2px solid var(--border);background:var(--input);color:var(--ink);font-size:12px;font-weight:600;transition:border-color .15s,background .15s;}',
    '.pal.dark-prev{background:#111317;color:#f4f4f6;}',
    '.pal.active{border-color:var(--accent);}',
    '.pal-dots{display:flex;gap:5px;}',
    '.pal-dots i{display:block;width:13px;height:13px;border-radius:50%;border:1px solid rgba(128,128,128,.35);}',
    '.clk-grid{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;margin-top:4px;}',
    '.clk{display:flex;flex-direction:column;align-items:center;gap:5px;padding:11px 6px 9px;border-radius:10px;border:2px solid var(--border);background:var(--input);color:var(--ink);transition:border-color .15s,background .15s,color .15s;}',
    '.clk.light-prev{background:#ffffff;color:#111317;}',
    '.clk.dark-prev{background:#111317;color:#f4f4f6;}',
    '.clk.active{border-color:var(--accent);}',
    '.clk-sample{height:28px;display:flex;align-items:center;justify-content:center;line-height:1;}',
    '.clk-modern{font-size:24px;font-weight:800;letter-spacing:-.04em;}',
    '.clk-thin{font-size:25px;font-weight:200;letter-spacing:.01em;font-family:-apple-system,"Helvetica Neue",Roboto,sans-serif;}',
    '.clk-pill{width:42px;height:5px;border-radius:999px;background:#000055;opacity:.9;}',
    '.clk-name{font-size:12px;font-weight:600;margin-top:1px;}',
    '.clk-sub{font-size:10px;opacity:.6;font-weight:500;}',
    'input.sw{appearance:none;-webkit-appearance:none;width:44px;height:26px;flex:0 0 44px;border-radius:999px;background:var(--border);position:relative;cursor:pointer;transition:background .15s;}',
    'input.sw:after{content:"";position:absolute;top:3px;left:3px;width:20px;height:20px;border-radius:50%;background:#fff;transition:transform .15s;box-shadow:0 1px 3px rgba(0,0,0,.25);}',
    'input.sw:checked{background:var(--accent);}',
    'input.sw:checked:after{transform:translateX(18px);}',
    '.btn-row{display:flex;gap:8px;margin-top:6px;}',
    'button{cursor:pointer;border:0;border-radius:10px;font-size:14px;font-weight:600;padding:10px 14px;}',
    '.btn-sec{background:var(--sec);color:var(--ink);white-space:nowrap;}',
    '.btn-add{width:100%;background:var(--sec);color:var(--ink);font-size:13px;padding:9px 12px;margin-top:10px;border-radius:9px;}',
    '.btn-save{width:100%;background:var(--btn);color:var(--btn-ink);font-size:16px;padding:14px;margin-top:4px;border-radius:12px;}',
    '.cal-entry{padding-top:10px;margin-top:10px;border-top:1px solid var(--border);}',
    '.cal-entry:first-child{padding-top:0;margin-top:0;border-top:0;}',
    '.cal-hdr{display:flex;align-items:center;justify-content:space-between;margin-bottom:5px;}',
    '.cal-lbl{font-size:12px;font-weight:600;color:var(--muted);}',
    '.cal-rm{background:transparent;color:var(--muted);font-size:12px;font-weight:600;padding:2px 6px;border-radius:6px;}',
    '.hint{font-size:12px;color:var(--muted);margin-top:8px;line-height:1.4;}',
    '#geoStatus{font-size:12px;color:var(--accent);margin-top:6px;min-height:16px;}',
    '.cal-st{font-size:12px;margin-top:6px;line-height:1.4;border-radius:8px;padding:0;}',
    '.cal-st.st-ok{color:var(--ok);background:var(--ok-bg);padding:7px 10px;font-weight:500;}',
    '.cal-st.st-err{color:var(--err);background:var(--err-bg);padding:7px 10px;font-weight:500;}',
    '#geoList{display:flex;flex-direction:column;gap:6px;margin-top:6px;}',
    '.geo-item{text-align:left;background:var(--input);color:var(--ink);border:1px solid var(--border);border-radius:9px;padding:8px 10px;font-size:13px;font-weight:500;}',
    '.geo-item small{display:block;color:var(--muted);font-size:11px;margin-top:2px;}',
    '.foot{text-align:center;font-size:11px;color:var(--muted);margin-top:14px;line-height:1.45;}',
    '</style></head><body><div class="wrap">',
    '<div class="hdr"><h1>HORIZON</h1><span class="ver">v1.0</span></div>',
    '<p class="sub">Unified solar arc, hourly precipitation &amp; agenda watchface.</p>',

    '<div class="card"><h2>Appearance</h2>',
    '<label class="fld first" for="theme">Light / Dark Mode</label>',
    '<select id="theme">',
    '<option value="2"' + (theme === 2 ? ' selected' : '') + '>Auto (Dark during Quiet Time)</option>',
    '<option value="3"' + (theme === 3 ? ' selected' : '') + '>Auto (Light by Day, Dark at Night)</option>',
    '<option value="0"' + (theme === 0 ? ' selected' : '') + '>Light Paper</option>',
    '<option value="1"' + (theme === 1 ? ' selected' : '') + '>Dark Night</option>',
    '</select>',
    '<label class="fld">Color Theme (Color Pebbles)</label>',
    '<div class="pal-grid" id="palGrid">' + swHtml.join('') + '</div>',
    '<div class="hint">Every color theme includes hand-tuned Light Paper &amp; Dark Night palettes.</div>',
    '<label class="fld">Clock Typeface</label>',
    '<div class="clk-grid" id="clkGrid">',
    '<button type="button" class="clk' + (clockStyle === 0 ? ' active' : '') + '" data-clk="0">' +
      '<span class="clk-sample clk-modern">10:10</span>' +
      '<span class="clk-pill"></span>' +
      '<span class="clk-name">Modern</span>' +
      '<span class="clk-sub">Bold Sans</span></button>',
    '<button type="button" class="clk' + (clockStyle === 1 ? ' active' : '') + '" data-clk="1">' +
      '<span class="clk-sample clk-thin">10:10</span>' +
      '<span class="clk-pill"></span>' +
      '<span class="clk-name">Editorial</span>' +
      '<span class="clk-sub">Bitham Light</span></button>',
    '<button type="button" class="clk' + (clockStyle === 2 ? ' active' : '') + '" data-clk="2">' +
      '<span class="clk-sample"><svg viewBox="0 0 76 26" width="66" height="22" fill="currentColor" aria-hidden="true">' +
      '<rect x="0" y="2" width="9" height="5"/><rect x="4" y="2" width="5" height="22"/>' +
      '<rect x="14" y="2" width="16" height="5"/><rect x="14" y="19" width="16" height="5"/><rect x="14" y="2" width="5" height="22"/><rect x="25" y="2" width="5" height="22"/>' +
      '<rect x="35" y="6" width="5" height="5"/><rect x="35" y="15" width="5" height="5"/>' +
      '<rect x="45" y="2" width="9" height="5"/><rect x="49" y="2" width="5" height="22"/>' +
      '<rect x="59" y="2" width="16" height="5"/><rect x="59" y="19" width="16" height="5"/><rect x="59" y="2" width="5" height="22"/><rect x="70" y="2" width="5" height="22"/>' +
      '</svg></span>' +
      '<span class="clk-pill"></span>' +
      '<span class="clk-name">Classic</span>' +
      '<span class="clk-sub">Pebble LECO</span></button>',
    '</div>',
    '</div>',

    '<div class="card"><h2>Behavior &amp; Controls</h2>',
    '<label class="fld first" for="defaultMode">Default View</label>',
    '<select id="defaultMode">',
    '<option value="0"' + (defaultMode === 0 ? ' selected' : '') + '>12H Horizon (Default)</option>',
    '<option value="1"' + (defaultMode === 1 ? ' selected' : '') + '>Agenda List</option>',
    '<option value="2"' + (defaultMode === 2 ? ' selected' : '') + '>24H Full Day</option>',
    '<option value="3"' + (defaultMode === 3 ? ' selected' : '') + '>Hourly Step Pace</option>',
    '</select>',
    '<label class="row sep"><span class="row-txt">Show Daily Steps on Horizon<small>Compact step count centered above the solar arc (health watches)</small></span><input class="sw" type="checkbox" id="showSteps"' + (s.showSteps !== false ? ' checked' : '') + '></label>',
    '<label class="row"><span class="row-txt">Hourly Chime<small>Subtle single pulse on the hour (silenced during Quiet Time)</small></span><input class="sw" type="checkbox" id="hourlyChime"' + (s.hourlyChime ? ' checked' : '') + '></label>',
    '<label class="row"><span class="row-txt">Touch Tap &amp; Swipe<small>Tap lower half or swipe left/right on touch Pebbles (Time 2 / Round 2)</small></span><input class="sw" type="checkbox" id="touchEnabled"' + (s.touchEnabled !== false ? ' checked' : '') + '></label>',
    '<label class="row"><span class="row-txt">Wrist-Flick Modes<small>Cycle 12H Horizon, Agenda, 24H Day &amp; Step Pace</small></span><input class="sw" type="checkbox" id="flickEnabled"' + (s.flickEnabled !== false ? ' checked' : '') + '></label>',
    '<label class="row"><span class="row-txt">Auto-Revert After 15s<small>Return to Default View automatically, or stay until toggled</small></span><input class="sw" type="checkbox" id="autoRevert"' + (s.autoRevert !== false ? ' checked' : '') + '></label>',
    '<label class="row"><span class="row-txt">Use Celsius (&deg;C)</span><input class="sw" type="checkbox" id="useCelsius"' + (s.useCelsius ? ' checked' : '') + '></label>',
    '<label class="row"><span class="row-txt">Bluetooth Disconnect Alert<small>Double-vibrate when phone disconnects (respects Quiet Time)</small></span><input class="sw" type="checkbox" id="btVibe"' + (s.btVibe !== false ? ' checked' : '') + '></label>',
    '</div>',

    '<div class="card"><h2>Weather Location</h2>',
    '<label class="row"><span class="row-txt">Auto-detect via Phone GPS<small>Falls back to your manual city if GPS is unavailable</small></span><input class="sw" type="checkbox" id="useGps"' + (s.useGps !== false ? ' checked' : '') + '></label>',
    '<label class="fld" for="citySearch">City Search (no API key required)</label>',
    '<div class="btn-row"><input type="text" id="citySearch" placeholder="e.g. Austin, Portland, Tokyo" value="' + escapeAttr(s.locationLabel) + '">',
    '<button type="button" class="btn-sec" id="lookupBtn">Search</button></div>',
    '<div id="geoStatus"></div>',
    '<div id="geoList"></div>',
    '<div class="btn-row">',
    '<input type="text" id="lat" placeholder="Latitude" value="' + escapeAttr(s.lat) + '">',
    '<input type="text" id="lon" placeholder="Longitude" value="' + escapeAttr(s.lon) + '">',
    '</div>',
    '</div>',

    '<div class="card"><h2>Calendar Timelines (.ics)</h2>',
    '<div id="calList"></div>',
    '<button type="button" class="btn-add" id="addCalBtn">+ Add Another Calendar</button>',
    '<div class="hint">Add up to 4 feeds (e.g. Personal + Work). Events merge automatically on sync. Supports Google Calendar secret iCal links, Apple iCloud (<code>webcal://</code>), Fastmail, and Outlook.</div>',
    '<label class="row sep"><span class="row-txt">Preview with Sample Events<small>Show demo meetings on the timeline when no feeds are set</small></span><input class="sw" type="checkbox" id="demoEvents"' + (s.demoEvents === true ? ' checked' : '') + '></label>',
    '</div>',

    '<button type="button" class="btn-save" id="saveBtn">Save &amp; Sync to Pebble</button>',
    '<div class="foot">Powered by Open-Meteo &middot; Direct phone sync &middot; Zero tracking or external servers</div>',
    '</div>',

    '<script>',
    'var selectedPal=' + palette + ';',
    'var selectedClk=' + clockStyle + ';',
    'var MAX_CALS=4;',
    'var initUrls=' + escapeJsonScript(urls) + ';',
    'var initStatuses=' + escapeJsonScript(statuses) + ';',
    'function getReturnTo(){var m=location.search.match(/return_to=([^&]+)/);return m?decodeURIComponent(m[1]):"pebblejs://close#";}',
    'function normalizeIcs(u){',
    '  u=(u||"").replace(/[\\u200B-\\u200D\\uFEFF\\r\\n\\t]/g,"").replace(/^\\s+|\\s+$/g,"").replace(/(?:%20)+$/i,"");',
    '  if(u.indexOf("webcals://")===0)u="https://"+u.slice(10);',
    '  else if(u.indexOf("webcal://")===0)u="https://"+u.slice(9);',
    '  while(/%25[0-9A-Fa-f]{2}/.test(u)){u=u.replace(/%25([0-9A-Fa-f]{2})/g,"%$1");}',
    '  u=u.replace(/\\.ics\\/+$/i,".ics");',
    '  if(u.indexOf("calendar.google.com/calendar/ical/")!==-1){u=u.replace(/([^\\/])(basic\\.ics)$/i,"$1/$2");}',
    '  return u;',
    '}',
    'function validateIcsSyntax(u){',
    '  if(!u)return null;',
    '  if(!/^https?:\\/\\/[^\\s\\/]+\\.[^\\s]+$/i.test(u)){return "Calendar URL must start with https:// or webcal:// and include a valid domain.";}',
    '  if(/calendar\\.google\\.com\\/calendar\\/(u\\/\\d+\\/)?(r|embed)/i.test(u)){return "That looks like a Google Calendar web page, not an .ics link. Copy \\"Secret address in iCal format\\" from Google Calendar settings.";}',
    '  return null;',
    '}',
    'function setRowStatus(el,cls,msg){el.className="cal-st"+(cls?" "+cls:"");el.textContent=msg||"";}',
    'function updateCalLabels(){',
    '  var entries=document.querySelectorAll(".cal-entry");',
    '  var names=["Calendar 1 (e.g. Personal)","Calendar 2 (e.g. Work)","Calendar 3","Calendar 4"];',
    '  for(var i=0;i<entries.length;i++){',
    '    entries[i].querySelector(".cal-lbl").textContent=names[i]||("Calendar "+(i+1));',
    '    entries[i].querySelector(".cal-rm").style.display=(entries.length>1)?"inline-block":"none";',
    '  }',
    '  document.getElementById("addCalBtn").style.display=(entries.length<MAX_CALS)?"block":"none";',
    '}',
    'function addCalendarRow(initialUrl){',
    '  var list=document.getElementById("calList");',
    '  if(list.children.length>=MAX_CALS)return;',
    '  var wrap=document.createElement("div");wrap.className="cal-entry";',
    '  var hdr=document.createElement("div");hdr.className="cal-hdr";',
    '  var lbl=document.createElement("span");lbl.className="cal-lbl";',
    '  var rm=document.createElement("button");rm.type="button";rm.className="cal-rm";rm.textContent="Remove";',
    '  hdr.appendChild(lbl);hdr.appendChild(rm);',
    '  var inp=document.createElement("input");inp.type="url";inp.className="cal-url";inp.placeholder="https://... or webcal://...";inp.value=initialUrl||"";',
    '  var st=document.createElement("div");st.className="cal-st";',
    '  var normInit=normalizeIcs(initialUrl||"");',
    '  if(normInit&&initStatuses[normInit]){',
    '    var is=initStatuses[normInit];',
    '    setRowStatus(st,is.ok?"st-ok":"st-err",(is.ok?"\\u2713 ":"\\u2715 ")+(is.message||"")+(is.at?" ("+is.at+")":""));',
    '  }',
    '  rm.onclick=function(){wrap.parentNode.removeChild(wrap);updateCalLabels();};',
    '  wrap.appendChild(hdr);wrap.appendChild(inp);wrap.appendChild(st);',
    '  list.appendChild(wrap);',
    '  updateCalLabels();',
    '}',
    'for(var uIdx=0;uIdx<initUrls.length;uIdx++){addCalendarRow(initUrls[uIdx]);}',
    'document.getElementById("addCalBtn").onclick=function(){addCalendarRow("");};',
    'function refreshSwatches(){',
    '  var isDark=document.getElementById("theme").value==="1";',
    '  var btns=document.querySelectorAll(".pal");',
    '  var activePillCol=isDark?"#555555":"#000055";',
    '  for(var i=0;i<btns.length;i++){',
    '    var b=btns[i];',
    '    var cols=(isDark?b.getAttribute("data-d"):b.getAttribute("data-l")).split(",");',
    '    var dots=b.querySelectorAll("i");',
    '    for(var j=0;j<dots.length&&j<cols.length;j++){dots[j].style.background=cols[j];}',
    '    if(isDark){b.classList.add("dark-prev");}else{b.classList.remove("dark-prev");}',
    '    if(parseInt(b.getAttribute("data-pal"),10)===selectedPal&&cols.length){activePillCol=cols[0];}',
    '  }',
    '  var clks=document.querySelectorAll(".clk");',
    '  for(var c=0;c<clks.length;c++){',
    '    var cb=clks[c];',
    '    cb.classList.remove("dark-prev","light-prev");',
    '    cb.classList.add(isDark?"dark-prev":"light-prev");',
    '    var pill=cb.querySelector(".clk-pill");',
    '    if(pill){pill.style.background=activePillCol;}',
    '  }',
    '}',
    'document.getElementById("theme").onchange=refreshSwatches;',
    'refreshSwatches();',
    'var palBtns=document.querySelectorAll(".pal");',
    'for(var p=0;p<palBtns.length;p++){(function(btn){',
    '  btn.onclick=function(){',
    '    selectedPal=parseInt(btn.getAttribute("data-pal"),10)||0;',
    '    for(var q=0;q<palBtns.length;q++){palBtns[q].classList.remove("active");}',
    '    btn.classList.add("active");',
    '    refreshSwatches();',
    '  };',
    '})(palBtns[p]);}',
    'var clkBtns=document.querySelectorAll(".clk");',
    'for(var ck=0;ck<clkBtns.length;ck++){(function(btn){',
    '  btn.onclick=function(){',
    '    selectedClk=parseInt(btn.getAttribute("data-clk"),10)||0;',
    '    for(var cq=0;cq<clkBtns.length;cq++){clkBtns[cq].classList.remove("active");}',
    '    btn.classList.add("active");',
    '  };',
    '})(clkBtns[ck]);}',
    'function selectCity(r){',
    '  var label=r.name+(r.admin1?", "+r.admin1:"")+(r.country_code?" ("+r.country_code+")":"");',
    '  document.getElementById("citySearch").value=label;',
    '  document.getElementById("lat").value=r.latitude.toFixed(4);',
    '  document.getElementById("lon").value=r.longitude.toFixed(4);',
    '  document.getElementById("useGps").checked=false;',
    '  document.getElementById("geoList").innerHTML="";',
    '  document.getElementById("geoStatus").textContent="Selected: "+label;',
    '}',
    'var geoReqId=0,geoXhr=null;',
    'document.getElementById("lookupBtn").onclick=function(){',
    '  var q=document.getElementById("citySearch").value.trim();',
    '  var st=document.getElementById("geoStatus");',
    '  var list=document.getElementById("geoList");',
    '  list.innerHTML="";',
    '  if(!q){st.textContent="Enter a city name first.";return;}',
    '  if(geoXhr){try{geoXhr.abort();}catch(e){}}',
    '  var reqId=++geoReqId;',
    '  st.textContent="Searching...";',
    '  var xhr=new XMLHttpRequest();',
    '  geoXhr=xhr;',
    '  xhr.open("GET","https://geocoding-api.open-meteo.com/v1/search?count=5&name="+encodeURIComponent(q),true);',
    '  xhr.timeout=12000;',
    '  xhr.onload=function(){',
    '    if(reqId!==geoReqId)return;',
    '    geoXhr=null;',
    '    if(xhr.status<200||xhr.status>=300){st.textContent="Lookup failed (HTTP "+xhr.status+").";return;}',
    '    try{var d=JSON.parse(xhr.responseText);',
    '      if(d.results&&d.results.length){',
    '        if(d.results.length===1){selectCity(d.results[0]);return;}',
    '        st.textContent="Select your city:";',
    '        for(var i=0;i<d.results.length;i++){(function(r){',
    '          var btn=document.createElement("button");',
    '          btn.type="button";btn.className="geo-item";',
    '          var sub=(r.admin1?r.admin1+", ":"")+(r.country||r.country_code||"");',
    '          var nm=document.createElement("strong");nm.textContent=r.name||"";',
    '          var sm=document.createElement("small");sm.textContent=sub+" ("+r.latitude.toFixed(2)+", "+r.longitude.toFixed(2)+")";',
    '          btn.appendChild(nm);btn.appendChild(sm);',
    '          btn.onclick=function(){selectCity(r);};',
    '          list.appendChild(btn);',
    '        })(d.results[i]);}',
    '      }else{st.textContent="City not found. Try a nearby larger city.";}',
    '    }catch(e){st.textContent="Lookup failed.";}',
    '  };',
    '  xhr.onerror=function(){if(reqId!==geoReqId)return;geoXhr=null;st.textContent="Network error while searching.";};',
    '  xhr.ontimeout=function(){if(reqId!==geoReqId)return;geoXhr=null;st.textContent="Search timed out. Try again.";};',
    '  xhr.send();',
    '};',
    'function validCoord(v,maxAbs){if(!v)return false;var n=Number(v);return !isNaN(n)&&isFinite(n)&&Math.abs(n)<=maxAbs;}',
    'document.getElementById("saveBtn").onclick=function(){',
    '  var latVal=document.getElementById("lat").value.trim();',
    '  var lonVal=document.getElementById("lon").value.trim();',
    '  var useGps=document.getElementById("useGps").checked;',
    '  if(!useGps&&(!validCoord(latVal,90)||!validCoord(lonVal,180))){',
    '    document.getElementById("geoStatus").textContent="Enter valid coordinates (lat -90..90, lon -180..180) or enable Phone GPS.";',
    '    return;',
    '  }',
    '  var entries=document.querySelectorAll(".cal-entry");',
    '  var urls=[];',
    '  var firstBad=null;',
    '  for(var i=0;i<entries.length;i++){',
    '    var inp=entries[i].querySelector(".cal-url");',
    '    var st=entries[i].querySelector(".cal-st");',
    '    var norm=normalizeIcs(inp.value);',
    '    inp.value=norm;',
    '    if(!norm){setRowStatus(st,"","");continue;}',
    '    var synErr=validateIcsSyntax(norm);',
    '    if(synErr){',
    '      setRowStatus(st,"st-err","\\u2715 "+synErr);',
    '      if(!firstBad)firstBad=inp;',
    '    }else{',
    '      if(urls.indexOf(norm)===-1)urls.push(norm);',
    '    }',
    '  }',
    '  if(firstBad){firstBad.scrollIntoView({behavior:"smooth",block:"center"});return;}',
    '  var cfg={',
    '    theme:parseInt(document.getElementById("theme").value,10),',
    '    palette:selectedPal,',
    '    clockStyle:selectedClk,',
    '    defaultMode:parseInt(document.getElementById("defaultMode").value,10)||0,',
    '    autoRevert:document.getElementById("autoRevert").checked,',
    '    touchEnabled:document.getElementById("touchEnabled").checked,',
    '    showSteps:document.getElementById("showSteps").checked,',
    '    hourlyChime:document.getElementById("hourlyChime").checked,',
    '    useCelsius:document.getElementById("useCelsius").checked,',
    '    flickEnabled:document.getElementById("flickEnabled").checked,',
    '    btVibe:document.getElementById("btVibe").checked,',
    '    useGps:useGps,',
    '    locationLabel:document.getElementById("citySearch").value.trim(),',
    '    lat:latVal,',
    '    lon:lonVal,',
    '    icsUrls:urls,',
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
