const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML><html>
<head>
  <title>Bluetti</title>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
  <meta name="theme-color" content="#0f1115">
  <style>
    :root {
      --bg:#0f1115; --card:#181c24; --line:#2a3140; --text:#eef2f7; --muted:#8b95a7;
      --orange:#f09a10; --on:#3dd68c; --off:#ef5b5b; --idle:#3a4254;
    }
    * { box-sizing:border-box; }
    body { margin:0; background:var(--bg); color:var(--text); font-family:-apple-system,BlinkMacSystemFont,Segoe UI,Roboto,sans-serif; }
    a { color:var(--orange); }
    header { padding:1.1rem 1.2rem .6rem; display:flex; justify-content:space-between; align-items:baseline; }
    header h1 { margin:0; font-size:1.15rem; letter-spacing:.04em; }
    header .meta { color:var(--muted); font-size:.8rem; }
    .wrap { max-width:720px; margin:0 auto; padding:0 1rem 2rem; }
    .bat {
      background:var(--card); border:1px solid var(--line); border-radius:16px; padding:1rem 1.1rem; margin-bottom:1rem;
    }
    .bat .row { display:flex; justify-content:space-between; align-items:baseline; margin-bottom:.55rem; }
    .bat .pct { font-size:2rem; font-weight:700; }
    .bat .grid { color:var(--muted); font-size:.95rem; }
    .track { height:10px; background:var(--idle); border-radius:99px; overflow:hidden; }
    .fill { height:10px; width:0; background:linear-gradient(90deg,#f09a10,#3dd68c); border-radius:99px; transition:width .4s; }
    .fill.mid { background:var(--orange); }
    .fill.low { background:var(--off); }
    .outs { display:grid; grid-template-columns:1fr 1fr; gap:.85rem; }
    @media (max-width:520px){ .outs { grid-template-columns:1fr; } }
    .out {
      background:var(--card); border:1px solid var(--line); border-radius:18px; padding:1.1rem; min-height:210px;
      display:flex; flex-direction:column; gap:.55rem;
    }
    .out.is-on { border-color:rgba(61,214,140,.45); box-shadow:0 0 0 1px rgba(61,214,140,.12); }
    .out.is-off { border-color:rgba(239,91,91,.4); }
    .out .k { display:flex; justify-content:space-between; align-items:center; color:var(--muted); font-size:.8rem; letter-spacing:.12em; text-transform:uppercase; }
    .pill { padding:.2rem .6rem; border-radius:99px; font-size:.75rem; letter-spacing:.06em; font-weight:700; background:var(--idle); color:var(--muted); }
    .is-on .pill { background:rgba(61,214,140,.16); color:var(--on); }
    .is-off .pill { background:rgba(239,91,91,.16); color:var(--off); }
    .watts { font-size:1.85rem; font-weight:700; }
    .watts span { font-size:.95rem; font-weight:500; color:var(--muted); }
    .pwr {
      margin-top:auto; align-self:stretch; border:0; border-radius:12px; padding:.95rem 1rem; font-size:1.05rem; font-weight:700;
      cursor:pointer; color:#111;
    }
    .pwr.on { background:var(--on); }
    .pwr.off { background:var(--off); color:#fff; }
    .pwr:disabled { opacity:.55; cursor:wait; }
    .hint { color:var(--muted); font-size:.78rem; min-height:2.4em; }
    .cmd { color:var(--muted); font-size:.78rem; min-height:1.1em; }
    .keep { margin:1rem 0; background:var(--card); border:1px solid var(--line); border-radius:16px; padding:1rem 1.1rem; }
    .keep h2 { margin:0 0 .5rem; font-size:.8rem; color:var(--muted); letter-spacing:.12em; text-transform:uppercase; }
    .keep p { margin:.35rem 0; font-size:.95rem; }
    details { background:var(--card); border:1px solid var(--line); border-radius:14px; margin:.7rem 0; padding:.2rem 1rem 1rem; }
    details summary { cursor:pointer; padding:.9rem 0; font-weight:600; list-style:none; }
    details summary::-webkit-details-marker { display:none; }
    .kv { display:flex; justify-content:space-between; gap:1rem; padding:.35rem 0; border-bottom:1px solid var(--line); font-size:.95rem; }
    .kv span:last-child { color:var(--muted); text-align:right; }
    #last_msg { font-size:.8rem; color:var(--muted); text-align:left; max-height:220px; overflow:auto; }
    .dot { display:inline-block; width:.55rem; height:.55rem; border-radius:99px; background:#ef5b5b; margin-right:.35rem; }
    .dot.ok { background:var(--on); }
  </style>
</head>
<body>
  <div class="wrap">
    <header>
      <h1>Bluetti</h1>
      <div class="meta">%FW_VERSION% - <a href="/update">Update</a></div>
    </header>

    <section class="bat">
      <div class="row">
        <div><span class="pct"><span id="battery">%BATTERY%</span>%%</span></div>
        <div class="grid">Grid <span id="grid_v">%GRID_V%</span> V</div>
      </div>
      <div class="track"><div id="batbar" class="fill"></div></div>
    </section>

    <section class="outs">
      <div id="ac_card" class="out">
        <div class="k">AC output <span id="ac_pill" class="pill"><span id="ac_on">%AC_ON%</span></span></div>
        <div class="watts"><span id="ac_load">%AC_LOAD%</span> <span>W</span></div>
        <div class="hint">Turning AC off pauses keep-on until you turn it on again.</div>
        <button id="ac_btn" class="pwr on" onclick="toggle('ac')">Turn on</button>
        <div id="ac_cmd" class="cmd"></div>
      </div>
      <div id="dc_card" class="out">
        <div class="k">DC output <span id="dc_pill" class="pill"><span id="dc_on">%DC_ON%</span></span></div>
        <div class="watts"><span id="dc_load">%DC_LOAD%</span> <span>W</span></div>
        <div class="hint">USB/12V are on DC. DC off kills this ESP if it is on USB.</div>
        <button id="dc_btn" class="pwr on" onclick="toggle('dc')">Turn on</button>
        <div id="dc_cmd" class="cmd"></div>
      </div>
    </section>

    <section class="keep">
      <h2>AC keep-on</h2>
      <p id="keep_on_status">%KEEP_ON_STATUS%</p>
      <p>Min battery %KEEP_ON_MIN_BAT% %% - retries <span id="keep_on_retries">%KEEP_ON_RETRIES%</span> - last <span id="keep_on_last">%KEEP_ON_LAST%</span></p>
      <p>Seen AC on: <span id="keep_on_seen">%KEEP_ON_SEEN%</span>. Turning AC off pauses keep-on until you turn AC on again.</p>
    </section>

    <details>
      <summary>System</summary>
      <div class="kv"><span>IP</span><span id="ip">%IP%</span></div>
      <div class="kv"><span>MAC</span><span id="mac">%MAC%</span></div>
      <div class="kv"><span>SSID</span><span id="ssid">%SSID%</span></div>
      <div class="kv"><span>RSSI</span><span id="rssi">%RSSI%</span></div>
      <div class="kv"><span>Uptime</span><span><span id="run_h">%RUNTIME_H%</span> h / <span id="run_d">%RUNTIME_D%</span> d</span></div>
      <div class="kv"><span>Runtime</span><span id="run">%RUNTIME%</span></div>
      <div class="kv"><span>Actions</span><span><a href="/rebootDevice">reboot</a> / <a href="/resetConfig">reset Wi-Fi</a></span></div>
    </details>
    <details>
      <summary>MQTT <span id="mqtt_dot" class="dot"></span><span id="mqtt_connected">%MQTT_CONNECTED%</span></summary>
      <div class="kv"><span>Server</span><span id="mqtt_ip">%MQTT_IP%</span></div>
      <div class="kv"><span>Port</span><span id="mqtt_port">%MQTT_PORT%</span></div>
      <div class="kv"><span>Last message</span><span id="mqtt_last_msg_time">%LAST_MQTT_MSG_TIME%</span></div>
    </details>
    <details>
      <summary>Bluetooth <span id="bt_dot" class="dot"></span><span id="bt_connected">%BT_CONNECTED%</span></summary>
      <div class="kv"><span>Device</span><span id="device_id">%DEVICE_ID%</span></div>
      <div class="kv"><span>Last message</span><span id="bt_last_msg_time">%LAST_BT_MSG_TIME%</span></div>
      <div class="kv"><span>Publish errors</span><span id="bt_error">%BT_ERROR%</span></div>
    </details>
    <details>
      <summary>Logs</summary>
      <p><a href="/switchLogging">switch logging mode</a></p>
      <div id="last_msg">%LAST_MSG%</div>
    </details>
  </div>
<script>
function batBar(){
  var n=parseInt(document.getElementById("battery").textContent,10);
  var b=document.getElementById("batbar");
  if(isNaN(n)){ b.style.width="0"; return; }
  b.style.width=Math.max(0,Math.min(100,n))+"%%";
  b.className="fill"+(n<15?" low":n<40?" mid":"");
}
function paint(kind,state){
  var card=document.getElementById(kind+"_card");
  var btn=document.getElementById(kind+"_btn");
  var on=state==="on";
  var off=state==="off";
  card.classList.toggle("is-on", on);
  card.classList.toggle("is-off", off);
  document.getElementById(kind+"_on").textContent=state;
  if(on){ btn.textContent="Turn off"; btn.className="pwr off"; }
  else { btn.textContent="Turn on"; btn.className="pwr on"; }
}
function conn(id,val){
  var ok=val==="1"||val==="true"||val==="on";
  document.getElementById(id+"_connected").textContent=ok?"connected":"offline";
  document.getElementById(id+"_dot").className="dot"+(ok?" ok":"");
}
function toggle(kind){
  var on=document.getElementById(kind+"_card").classList.contains("is-on");
  setOut(kind, on?0:1);
}
function setOut(kind,v){
  var s=document.getElementById(kind+"_cmd");
  var btn=document.getElementById(kind+"_btn");
  s.textContent="sending...";
  btn.disabled=true;
  fetch("/"+kind+"Output?state="+v).then(function(r){
    s.textContent=r.ok?(v?(kind.toUpperCase()+" on sent"):(kind==="ac"?"AC off sent (keep-on paused)":"DC off sent")):"failed";
    if(r.ok) paint(kind, v?"on":"off");
  }).catch(function(){ s.textContent="failed"; }).then(function(){ btn.disabled=false; });
}
paint("ac", document.getElementById("ac_on").textContent.trim());
paint("dc", document.getElementById("dc_on").textContent.trim());
conn("mqtt", document.getElementById("mqtt_connected").textContent.trim());
conn("bt", document.getElementById("bt_connected").textContent.trim());
batBar();
if (!!window.EventSource) {
 var source = new EventSource('/events');
 source.addEventListener('runtime', function(e) {
  document.getElementById("run").innerHTML = e.data;
  document.getElementById("run_h").innerHTML = Math.round(e.data/ 3600000,1);
  document.getElementById("run_d").innerHTML = Math.round(e.data/ 3600000/24,1);
 }, false);
 source.addEventListener('ip', function(e) { document.getElementById("ip").innerHTML = e.data; }, false);
 source.addEventListener('mac', function(e) { document.getElementById("mac").innerHTML = e.data; }, false);
 source.addEventListener('ssid', function(e) { document.getElementById("ssid").innerHTML = e.data; }, false);
 source.addEventListener('rssi', function(e) { document.getElementById("rssi").innerHTML = e.data; }, false);
 source.addEventListener('mqtt_ip', function(e) { document.getElementById("mqtt_ip").innerHTML = e.data; }, false);
 source.addEventListener('mqtt_port', function(e) { document.getElementById("mqtt_port").innerHTML = e.data; }, false);
 source.addEventListener('mqtt_connected', function(e) { conn("mqtt", e.data); }, false);
 source.addEventListener('mqtt_last_msg_time', function(e) { document.getElementById("mqtt_last_msg_time").innerHTML = e.data; }, false);
 source.addEventListener('device_id', function(e) { document.getElementById("device_id").innerHTML = e.data; }, false);
 source.addEventListener('bt_connected', function(e) { conn("bt", e.data); }, false);
 source.addEventListener('bt_last_msg_time', function(e) { document.getElementById("bt_last_msg_time").innerHTML = e.data; }, false);
 source.addEventListener('last_msg', function(e) { document.getElementById("last_msg").innerHTML = e.data; }, false);
 source.addEventListener('ac_on', function(e) { paint("ac", e.data); }, false);
 source.addEventListener('dc_on', function(e) { paint("dc", e.data); }, false);
 source.addEventListener('battery', function(e) { document.getElementById("battery").innerHTML = e.data; batBar(); }, false);
 source.addEventListener('ac_load', function(e) { document.getElementById("ac_load").innerHTML = e.data; }, false);
 source.addEventListener('dc_load', function(e) { document.getElementById("dc_load").innerHTML = e.data; }, false);
 source.addEventListener('grid_v', function(e) { document.getElementById("grid_v").innerHTML = e.data; }, false);
 source.addEventListener('keep_on_status', function(e) { document.getElementById("keep_on_status").innerHTML = e.data; }, false);
 source.addEventListener('keep_on_retries', function(e) { document.getElementById("keep_on_retries").innerHTML = e.data; }, false);
 source.addEventListener('keep_on_last', function(e) { document.getElementById("keep_on_last").innerHTML = e.data; }, false);
 source.addEventListener('keep_on_seen', function(e) { document.getElementById("keep_on_seen").innerHTML = e.data; }, false);
}
</script>
</body>
</html>)rawliteral";
