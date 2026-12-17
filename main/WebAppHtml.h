#pragma once
#include <Arduino.h>

static const char WEB_APP_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<meta name="theme-color" content="#0b0f19">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
<link rel="manifest" href="/manifest.json">
<link rel="apple-touch-icon" href="/icon-192.png">
<link rel="icon" href="/icon-192.png" type="image/png">
<title>MochiBot Studio</title>
<style>
:root{
  --bg:#0b0f19;--card:rgba(22,29,47,.82);--border:rgba(148,163,184,.16);
  --text:#f1f5f9;--muted:#94a3b8;--accent:#38bdf8;--accent2:#a855f7;
  --good:#22c55e;--warn:#f59e0b;--bad:#ef4444;
}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
body{
  margin:0;padding:14px 14px 36px;font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif;
  background:radial-gradient(circle at top right,#1e1b4b,var(--bg) 55%);
  color:var(--text);min-height:100vh;
}
.wrap{max-width:520px;margin:0 auto}
header{display:flex;align-items:center;justify-content:space-between;margin-bottom:12px}
.brand{display:flex;align-items:center;gap:10px}
.logo{
  width:38px;height:38px;border-radius:12px;background:linear-gradient(135deg,var(--accent),var(--accent2));
  display:grid;place-items:center;font-weight:800;font-size:15px;color:#08101e;box-shadow:0 6px 18px rgba(56,189,248,.28);
}
h1{font-size:18px;margin:0;letter-spacing:.2px}
.sub{font-size:12px;color:var(--muted);margin-top:2px}
.pill{
  font-size:11px;font-weight:600;padding:4px 10px;border-radius:999px;
  background:rgba(56,189,248,.14);border:1px solid rgba(56,189,248,.35);color:var(--accent);
}
.tabs{
  display:grid;grid-template-columns:repeat(3,1fr);gap:6px;padding:5px;border-radius:14px;
  background:rgba(15,23,42,.85);border:1px solid var(--border);margin-bottom:14px;
}
.tab{
  border:0;background:transparent;color:var(--muted);padding:9px 6px;border-radius:10px;
  font-weight:600;font-size:13px;cursor:pointer;transition:.18s;
}
.tab.active{background:linear-gradient(135deg,rgba(56,189,248,.22),rgba(168,85,247,.22));color:var(--text);border:1px solid rgba(56,189,248,.35)}
.panel{display:none}.panel.active{display:block}
.card{
  background:var(--card);backdrop-filter:blur(12px);border:1px solid var(--border);
  border-radius:16px;padding:14px;margin-bottom:12px;
}
.card h2{font-size:13px;text-transform:uppercase;letter-spacing:.8px;color:var(--muted);margin:0 0 10px}
.joy-row{display:flex;align-items:center;gap:14px;flex-wrap:wrap}
.joy-pad{
  position:relative;width:154px;height:154px;border-radius:50%;flex-shrink:0;
  background:radial-gradient(circle,rgba(56,189,248,.12),rgba(15,23,42,.95));
  border:1px solid rgba(56,189,248,.35);touch-action:none;user-select:none;margin:0 auto;
}
.joy-cross-h,.joy-cross-v{position:absolute;background:rgba(148,163,184,.16);pointer-events:none}
.joy-cross-h{left:12px;right:12px;top:50%;height:1px}
.joy-cross-v{top:12px;bottom:12px;left:50%;width:1px}
.joy-knob{
  position:absolute;width:44px;height:44px;border-radius:50%;left:50%;top:50%;
  transform:translate(-50%,-50%);pointer-events:none;
  background:linear-gradient(135deg,var(--accent),var(--accent2));
  box-shadow:0 4px 14px rgba(56,189,248,.45);border:2px solid #fff;
}
.joy-side{flex:1;min-width:140px;display:flex;flex-direction:column;gap:8px}
.btn{
  border:1px solid var(--border);background:rgba(30,41,59,.85);color:var(--text);
  padding:10px 12px;border-radius:11px;font-size:13px;font-weight:600;cursor:pointer;
  transition:.15s;text-align:center;
}
.btn:active{transform:scale(.96)}
.btn.primary{background:linear-gradient(135deg,rgba(56,189,248,.25),rgba(168,85,247,.25));border-color:rgba(56,189,248,.5)}
.btn.active{background:linear-gradient(135deg,var(--accent),var(--accent2));color:#07101f;border-color:transparent}
.btn.danger{border-color:rgba(239,68,68,.45);color:#fca5a5}
.grid-4{display:grid;grid-template-columns:repeat(2,1fr);gap:8px}
@media(min-width:420px){.grid-4{grid-template-columns:repeat(4,1fr)}}
.grid-3{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
.grid-2{display:grid;grid-template-columns:repeat(2,1fr);gap:8px}
.row{display:flex;gap:8px;align-items:center}
input[type=text],input[type=password],select{
  width:100%;padding:10px 12px;border-radius:10px;border:1px solid var(--border);
  background:rgba(15,23,42,.9);color:var(--text);font-size:13px;outline:none;
}
input[type=range]{width:100%;accent-color:var(--accent)}
.chips{display:flex;flex-wrap:wrap;gap:6px;margin-top:8px}
.chip{
  font-size:11px;padding:5px 9px;border-radius:999px;border:1px solid var(--border);
  background:rgba(30,41,59,.7);color:var(--muted);cursor:pointer;
}
.chip:active{color:var(--text);border-color:var(--accent)}
.toggle-row{display:flex;justify-content:space-between;align-items:center;padding:6px 0;font-size:13px}
.pomo-time{font-size:28px;font-weight:800;font-variant-numeric:tabular-nums;color:var(--accent);text-align:center;margin:4px 0 10px}
.oled-canvas{
  width:100%;max-width:384px;aspect-ratio:2/1;display:block;margin:0 auto 10px;
  background:#000;border:1px solid rgba(56,189,248,.45);border-radius:10px;
  image-rendering:pixelated;touch-action:none;cursor:crosshair;
}
.kv{display:flex;justify-content:space-between;padding:6px 0;border-bottom:1px solid rgba(148,163,184,.08);font-size:13px}
.kv:last-child{border-bottom:0}
.kv span:first-child{color:var(--muted)}
.prog-wrap{height:10px;border-radius:999px;background:rgba(15,23,42,.9);border:1px solid var(--border);overflow:hidden;margin-top:8px}
.prog-bar{height:100%;width:0%;background:linear-gradient(90deg,var(--accent),var(--good));transition:width .15s}
.toast{
  position:fixed;left:50%;bottom:14px;transform:translateX(-50%);
  background:#0f172a;border:1px solid var(--accent);color:var(--text);
  padding:8px 14px;border-radius:999px;font-size:12px;opacity:0;pointer-events:none;transition:.2s;
}
.toast.show{opacity:1}
</style>
</head>
<body>
<div class="wrap">
  <header>
    <div class="brand">
      <div class="logo">^_^</div>
      <div>
        <h1 id="brandTitle">MochiBot Studio</h1>
        <div class="sub" id="subStatus">Connecting...</div>
      </div>
    </div>
    <div class="pill" id="modePill">--</div>
  </header>

  <div class="tabs">
    <button class="tab active" onclick="openTab('ctrl',this)">Control</button>
    <button class="tab" onclick="openTab('studio',this)">Studio</button>
    <button class="tab" onclick="openTab('sys',this)">System &amp; OTA</button>
  </div>

  <!-- CONTROL TAB -->
  <div id="tab-ctrl" class="panel active">
    <div class="card">
      <h2>Gaze Joystick</h2>
      <div class="joy-row">
        <div class="joy-pad" id="joyPad">
          <div class="joy-cross-h"></div>
          <div class="joy-cross-v"></div>
          <div class="joy-knob" id="joyKnob"></div>
        </div>
        <div class="joy-side">
          <div style="font-size:12px;color:var(--muted)" id="gazeReadout">X: 0.00 | Y: 0.00</div>
          <div class="grid-2">
            <button class="btn" onclick="centerGaze()">Center</button>
            <button class="btn primary" onclick="joyTap()">Tap</button>
          </div>
          <label class="toggle-row" style="padding:2px 0">
            <span>Spring Return</span>
            <input type="checkbox" id="springChk" checked>
          </label>
          <label class="toggle-row" style="padding:2px 0">
            <span>Xbox / Gamepad</span>
            <input type="checkbox" id="gpChk" onchange="toggleGamepad(this.checked)">
          </label>
          <div style="font-size:11px;color:var(--muted)" id="gpStatus">Gamepad: off</div>
        </div>
      </div>
    </div>

    <div class="card">
      <h2>Expressions</h2>
      <div class="grid-4" id="emoGrid">
        <button class="btn" data-emo="0" onclick="setEmotion(0)">Idle</button>
        <button class="btn" data-emo="1" onclick="setEmotion(1)">Happy</button>
        <button class="btn" data-emo="2" onclick="setEmotion(2)">Angry</button>
        <button class="btn" data-emo="3" onclick="setEmotion(3)">Sus</button>
        <button class="btn" data-emo="4" onclick="setEmotion(4)">Love</button>
        <button class="btn" data-emo="5" onclick="setEmotion(5)">Surprised</button>
        <button class="btn" data-emo="6" onclick="setEmotion(6)">Dizzy</button>
        <button class="btn" data-emo="7" onclick="setEmotion(7)">Sleepy</button>
        <button class="btn" data-emo="8" onclick="setEmotion(8)">Crying</button>
        <button class="btn" data-emo="9" onclick="setEmotion(9)">Wink</button>
        <button class="btn" data-emo="10" onclick="setEmotion(10)">Shy</button>
        <button class="btn" data-emo="11" onclick="setEmotion(11)">Hungry</button>
      </div>
      <div class="grid-2" style="margin-top:10px">
        <button class="btn primary" id="feedBtn" onclick="doAction('feed')">Feed Mochi</button>
        <button class="btn primary" onclick="doAction('blink')">Blink</button>
        <button class="btn primary" onclick="doAction('tap')">Boop / Tap</button>
        <button class="btn primary" onclick="doAction('shake')">Shake &rarr; Dizzy</button>
        <button class="btn" id="livingBtn" onclick="doAction('living')">Living: ON</button>
        <button class="btn" id="autoBtn" onclick="doAction('autodemo')">Auto-Demo: OFF</button>
      </div>
    </div>

    <div class="card">
      <h2>OLED Banner Messenger</h2>
      <div class="row">
        <input type="text" id="bannerMsg" maxlength="23" placeholder="Say something (max 23)...">
        <select id="bannerMs" style="width:88px;flex-shrink:0">
          <option value="2000">2s</option>
          <option value="4000" selected>4s</option>
          <option value="8000">8s</option>
        </select>
        <button class="btn primary" style="flex-shrink:0" onclick="sendBanner()">Send</button>
      </div>
      <div class="chips">
        <span class="chip" onclick="quickBanner('HI MOCHI!')">HI MOCHI!</span>
        <span class="chip" onclick="quickBanner('LOVE U <3')">LOVE U &lt;3</span>
        <span class="chip" onclick="quickBanner('CODING...')">CODING...</span>
        <span class="chip" onclick="quickBanner('BRB')">BRB</span>
        <span class="chip" onclick="quickBanner('FEED ME!')">FEED ME!</span>
      </div>
    </div>
  </div>

  <!-- STUDIO TAB -->
  <div id="tab-studio" class="panel">
    <div class="card">
      <h2>Mini-Games Arcade (TTP223 4-Tap)</h2>
      <div style="font-size:12px;color:var(--muted);margin-bottom:8px" id="gameBest">High Scores: --</div>
      <div class="grid-2" style="margin-bottom:8px">
        <button class="btn primary" onclick="gameCmd('jump')">Mochi Jump</button>
        <button class="btn primary" onclick="gameCmd('reflex')">Reaction Reflex</button>
        <button class="btn primary" onclick="gameCmd('flappy')">Flappy Mochi</button>
        <button class="btn primary" onclick="gameCmd('stacker')">Tower Stacker</button>
        <button class="btn primary" onclick="gameCmd('breakout')">Tilt Breakout</button>
        <button class="btn primary" onclick="gameCmd('space')">Space Shooter</button>
      </div>
      <div class="grid-2">
        <button class="btn active" onclick="gameCmd('tap')">TAP / FIRE</button>
        <button class="btn danger" onclick="gameCmd('face')">Back to Eyes</button>
      </div>
    </div>

    <div class="card">
      <h2>Desk Clock &amp; Weather View</h2>
      <div class="grid-2">
        <button class="btn primary" id="clockBtn" onclick="toggleClock(true)">Clock &amp; Weather</button>
        <button class="btn" onclick="toggleClock(false)">Back to Face</button>
      </div>
    </div>

    <div class="card">
      <h2>Bot &amp; Owner Name (Boot Greeting)</h2>
      <div style="display:flex;flex-direction:column;gap:8px">
        <input type="text" id="botNameInp" maxlength="14" placeholder="Bot Name (e.g. MOCHI)">
        <input type="text" id="userNameInp" maxlength="14" placeholder="Your Name (e.g. SWAPN)">
        <button class="btn primary" onclick="saveIdentity()">Save Names</button>
      </div>
    </div>

    <div class="card">
      <h2>Image-to-OLED &amp; Sketchpad (128&times;64)</h2>
      <canvas id="bmpCanvas" class="oled-canvas" width="128" height="64"></canvas>
      <div class="row" style="margin-bottom:8px">
        <input type="file" id="imgPick" accept="image/*" style="font-size:12px">
      </div>
      <div class="toggle-row">
        <span>Threshold</span>
        <span id="threshVal" style="color:var(--accent)">128</span>
      </div>
      <input type="range" id="threshRange" min="30" max="225" value="128"
             oninput="document.getElementById('threshVal').textContent=this.value;reprocessImg()">
      <div class="grid-3" style="margin:8px 0">
        <label class="toggle-row" style="justify-content:flex-start;gap:6px">
          <input type="checkbox" id="ditherChk" checked onchange="reprocessImg()"><span>Dither</span>
        </label>
        <label class="toggle-row" style="justify-content:flex-start;gap:6px">
          <input type="checkbox" id="invertChk" onchange="reprocessImg()"><span>Invert</span>
        </label>
        <label class="toggle-row" style="justify-content:flex-start;gap:6px">
          <input type="checkbox" id="eraseChk"><span>Eraser</span>
        </label>
      </div>
      <div class="grid-3">
        <button class="btn primary" onclick="sendBitmap()">Send OLED</button>
        <button class="btn" onclick="clearCanvas()">Blank</button>
        <button class="btn danger" onclick="clearBitmap()">Show Eyes</button>
      </div>
    </div>

    <div class="card">
      <h2>Emote Macros (Skits)</h2>
      <div class="grid-2">
        <button class="btn primary" onclick="playMacro(0)">Wake Up</button>
        <button class="btn primary" onclick="playMacro(1)">Tsundere</button>
        <button class="btn primary" onclick="playMacro(2)">Sugar Rush</button>
        <button class="btn primary" onclick="playMacro(3)">Sus Scan</button>
      </div>
    </div>

    <div class="card">
      <h2>Pomodoro Desk Buddy</h2>
      <div class="pomo-time" id="pomoDisplay">READY</div>
      <div class="grid-4">
        <button class="btn" onclick="startPomo(5)">5m</button>
        <button class="btn" onclick="startPomo(15)">15m</button>
        <button class="btn" onclick="startPomo(25)">25m</button>
        <button class="btn danger" onclick="startPomo(0)">Stop</button>
      </div>
    </div>

    <div class="card">
      <h2>Display &amp; Personality (Saved to Flash)</h2>
      <div class="toggle-row">
        <span>OLED Brightness</span>
        <span id="contrastVal" style="color:var(--accent)">200</span>
      </div>
      <input type="range" id="contrastRange" min="10" max="255" value="200"
             oninput="document.getElementById('contrastVal').textContent=this.value"
             onchange="saveSettings()">

      <div class="toggle-row" style="margin-top:8px">
        <span>Auto-Demo Speed</span>
        <span id="demoVal" style="color:var(--accent)">4.0s</span>
      </div>
      <input type="range" id="demoRange" min="1500" max="15000" step="500" value="4000"
             oninput="document.getElementById('demoVal').textContent=(this.value/1000).toFixed(1)+'s'"
             onchange="saveSettings()">

      <div class="toggle-row" style="margin-top:8px">
        <span>Feed Me Frequency</span>
        <select id="hungrySel" style="width:155px" onchange="saveSettings()">
          <option value="0">Off (Never)</option>
          <option value="1">Every 1 min</option>
          <option value="2" selected>Every 2 min</option>
          <option value="5">Every 5 min</option>
          <option value="15">Every 15 min</option>
          <option value="30">Every 30 min</option>
          <option value="60">Every 60 min</option>
        </select>
      </div>

      <div class="toggle-row" style="margin-top:8px">
        <span>TTP223 Single-Tap</span>
        <select id="touchModeSel" style="width:155px" onchange="saveSettings()">
          <option value="0">Cycle Emotions</option>
          <option value="1">Pet (Love)</option>
          <option value="2">Boop (Annoy)</option>
        </select>
      </div>

      <div class="toggle-row" style="margin-top:4px">
        <span>IMU Mode</span>
        <select id="imuModeSel" style="width:155px" onchange="saveSettings()">
          <option value="0">Auto (Smart)</option>
          <option value="1">Desk (Boop On)</option>
          <option value="2">Keychain (Travel)</option>
        </select>
      </div>

      <button class="btn primary" style="width:100%;margin-top:8px" onclick="calibrateImu()">Calibrate IMU (Keep Flat)</button>

      <label class="toggle-row" style="margin-top:8px">
        <span>Flip Display 180&deg;</span>
        <input type="checkbox" id="flipChk" onchange="saveSettings()">
      </label>

      <label class="toggle-row">
        <span>Low Wi-Fi TX Power (Save Battery)</span>
        <input type="checkbox" id="lowPwrChk" checked onchange="saveSettings()">
      </label>
    </div>
  </div>

  <!-- SYSTEM & OTA TAB -->
  <div id="tab-sys" class="panel">
    <div class="card">
      <h2>Live Telemetry</h2>
      <div class="kv"><span>Wi-Fi Mode</span><span id="tMode">--</span></div>
      <div class="kv"><span>IP / Host</span><span id="tIp">--</span></div>
      <div class="kv"><span>Signal (RSSI)</span><span id="tRssi">--</span></div>
      <div class="kv"><span>CPU Clock</span><span id="tCpu">--</span></div>
      <div class="kv"><span>MPU-6050 IMU</span><span id="tImu">--</span></div>
      <div class="kv"><span>Battery (GPIO0)</span><span id="tBatt">--</span></div>
      <div class="kv"><span>Free Heap</span><span id="tHeap">--</span></div>
      <div class="kv"><span>Uptime</span><span id="tUp">--</span></div>
      <div class="kv"><span>Firmware</span><span id="tFw">--</span></div>
    </div>

    <div class="card">
      <h2>Wireless Web OTA Update</h2>
      <div style="font-size:12px;color:var(--muted);margin-bottom:8px">
        In Arduino IDE: <b>Sketch &rarr; Export Compiled Binary</b>, then upload the <code>.ino.bin</code> file below.
      </div>
      <input type="file" id="otaFile" accept=".bin" style="font-size:12px;margin-bottom:10px;width:100%">
      <button class="btn primary" style="width:100%" onclick="uploadOta()">Flash Firmware (.bin)</button>
      <div class="prog-wrap"><div class="prog-bar" id="otaBar"></div></div>
      <div style="font-size:12px;color:var(--muted);margin-top:6px" id="otaStatus">Idle</div>
    </div>

    <div class="card">
      <h2>Wi-Fi Settings</h2>
      <div style="display:flex;flex-direction:column;gap:8px">
        <input type="text" id="wifiSsid" placeholder="Home Wi-Fi SSID">
        <input type="password" id="wifiPass" placeholder="Wi-Fi Password">
        <div class="grid-2">
          <button class="btn primary" onclick="saveWifi()">Save &amp; Reboot</button>
          <button class="btn danger" onclick="resetWifi()">Reset to AP</button>
        </div>
      </div>
    </div>
  </div>
</div>
<div class="toast" id="toast"></div>

<script>
const EMO_NAMES=['Idle','Happy','Angry','Sus','Love','Surprised','Dizzy','Sleepy','Crying','Wink','Shy','Hungry','Eating'];
let toastT=null;
function toast(m){
  const el=document.getElementById('toast');
  el.textContent=m;el.classList.add('show');
  clearTimeout(toastT);toastT=setTimeout(()=>el.classList.remove('show'),1800);
}
function openTab(id,btn){
  document.querySelectorAll('.panel').forEach(p=>p.classList.remove('active'));
  document.querySelectorAll('.tab').forEach(t=>t.classList.remove('active'));
  document.getElementById('tab-'+id).classList.add('active');
  btn.classList.add('active');
}
async function post(url,params){
  const body=new URLSearchParams(params);
  try{
    const r=await fetch(url,{method:'POST',body});
    return r.ok;
  }catch(e){return false;}
}
function setEmotion(id){
  post('/api/emotion',{id}).then(()=>refreshStatus());
}
function doAction(type){
  post('/api/action',{type}).then(()=>refreshStatus());
}
function playMacro(id){
  post('/api/macro',{id}).then(()=>toast('Playing macro!'));
}
function startPomo(min){
  post('/api/pomodoro',{min}).then(()=>refreshStatus());
}
function gameCmd(mode){
  post('/api/game',{mode}).then(()=>refreshStatus());
}
function sendBanner(){
  const msg=document.getElementById('bannerMsg').value.trim();
  const ms=document.getElementById('bannerMs').value;
  if(!msg)return;
  post('/api/banner',{msg,ms}).then(()=>toast('Banner sent'));
}
function quickBanner(txt){
  document.getElementById('bannerMsg').value=txt;
  sendBanner();
}
function saveSettings(){
  const contrast=document.getElementById('contrastRange').value;
  const demoMs=document.getElementById('demoRange').value;
  const hungryMin=document.getElementById('hungrySel').value;
  const touchMode=document.getElementById('touchModeSel').value;
  const imuMode=document.getElementById('imuModeSel').value;
  const flip=document.getElementById('flipChk').checked?1:0;
  const wifiLowPwr=document.getElementById('lowPwrChk').checked?1:0;
  post('/api/settings',{contrast,demoMs,hungryMin,touchMode,imuMode,flip,wifiLowPwr}).then(()=>toast('Saved settings'));
}
function calibrateImu(){
  post('/api/calibrate',{}).then(ok=>toast(ok?'IMU Calibrated!':'IMU not detected'));
}
function toggleClock(open){
  post('/api/clock',{open:open?1:0}).then(ok=>{
    toast(ok?(open?'Clock & Weather ON':'Back to Face'):'Connect home Wi-Fi first');
    refreshStatus();
  });
}
function saveIdentity(){
  const botName=document.getElementById('botNameInp').value.trim();
  const userName=document.getElementById('userNameInp').value.trim();
  post('/api/identity',{botName,userName}).then(ok=>{
    if(ok){toast('Names saved!');refreshStatus();}
  });
}
function saveWifi(){
  const ssid=document.getElementById('wifiSsid').value.trim();
  const pass=document.getElementById('wifiPass').value;
  if(!ssid){toast('Enter SSID');return;}
  post('/api/wifi',{ssid,pass}).then(()=>toast('Saved! Rebooting to join Wi-Fi...'));
}
function resetWifi(){
  post('/api/wifi/reset',{}).then(()=>toast('Resetting to MochiBot-Setup AP...'));
}

// 2D Gaze Joystick
const pad=document.getElementById('joyPad'),knob=document.getElementById('joyKnob'),readout=document.getElementById('gazeReadout');
let dragging=false,lastGazeSend=0;
function sendGaze(x,y,force){
  const now=Date.now();
  if(!force && now-lastGazeSend<65)return;
  lastGazeSend=now;
  post('/api/gaze',{x:x.toFixed(2),y:y.toFixed(2)});
}
function updateJoy(cx,cy){
  const rect=pad.getBoundingClientRect();
  const rx=rect.width/2,ry=rect.height/2,maxR=rx-22;
  let dx=cx-(rect.left+rx),dy=cy-(rect.top+ry);
  const d=Math.hypot(dx,dy);
  if(d>maxR){dx=dx*maxR/d;dy=dy*maxR/d;}
  knob.style.left=(rx+dx)+'px';
  knob.style.top=(ry+dy)+'px';
  const nx=dx/maxR,ny=dy/maxR;
  readout.textContent=`X: ${nx.toFixed(2)} | Y: ${ny.toFixed(2)}`;
  sendGaze(nx,ny,false);
}
function centerGaze(){
  knob.style.left='50%';knob.style.top='50%';
  readout.textContent='X: 0.00 | Y: 0.00';
  post('/api/gaze',{center:1});
}
function joyTap(){
  if(curModeId>=2&&curModeId<=7)gameCmd('tap');
  else doAction('tap');
}
pad.addEventListener('pointerdown',e=>{dragging=true;pad.setPointerCapture(e.pointerId);updateJoy(e.clientX,e.clientY);});
pad.addEventListener('pointermove',e=>{if(dragging)updateJoy(e.clientX,e.clientY);});
function endJoy(){
  if(!dragging)return;dragging=false;
  if(document.getElementById('springChk').checked)centerGaze();
}
pad.addEventListener('pointerup',endJoy);
pad.addEventListener('pointercancel',endJoy);

// Browser Gamepad / Xbox Controller Polling
let curModeId=0;
let gpEnabled=false,gpRaf=null,gpLastSend=0,gpCentered=true,gpPrevBtns=[];
function toggleGamepad(on){
  gpEnabled=on;
  if(on){gpLoop();}
  else{cancelAnimationFrame(gpRaf);document.getElementById('gpStatus').textContent='Gamepad: off';}
}
function gpLoop(){
  if(!gpEnabled)return;
  const pads=navigator.getGamepads?navigator.getGamepads():[];
  let gp=null;for(const p of pads){if(p){gp=p;break;}}
  const st=document.getElementById('gpStatus');
  if(gp){
    st.textContent='Connected: '+gp.id.slice(0,22);
    const now=Date.now();
    const ax=Math.abs(gp.axes[0]||0)>0.18?gp.axes[0]:0;
    const ay=Math.abs(gp.axes[1]||0)>0.18?gp.axes[1]:0;
    if(ax!==0||ay!==0){
      if(now-gpLastSend>70){gpLastSend=now;gpCentered=false;post('/api/gaze',{x:ax.toFixed(2),y:ay.toFixed(2)});}
    }else if(!gpCentered){gpCentered=true;centerGaze();}
    const pressed=i=>gp.buttons[i]&&gp.buttons[i].pressed;
    const edge=i=>pressed(i)&&!gpPrevBtns[i];
    if(edge(0)){if(curModeId>=2&&curModeId<=7)gameCmd('tap');else doAction('blink');}
    if(edge(1))doAction('tap');
    if(edge(2))doAction('shake');
    if(edge(3))doAction('next');
    if(edge(12))setEmotion(1);
    if(edge(13))setEmotion(7);
    if(edge(14))setEmotion(3);
    if(edge(15))setEmotion(2);
    gpPrevBtns=gp.buttons.map(b=>b.pressed);
  }else{st.textContent='Press any button on Xbox/Gamepad...';}
  gpRaf=requestAnimationFrame(gpLoop);
}

// 128x64 Image-to-OLED Ditherer & Sketchpad
const bmpC=document.getElementById('bmpCanvas'),bmpCtx=bmpC.getContext('2d');
let loadedImg=null,drawing=false,lastPx=null;
function clearCanvas(){
  loadedImg=null;
  bmpCtx.fillStyle='#000';bmpCtx.fillRect(0,0,128,64);
}
clearCanvas();
document.getElementById('imgPick').addEventListener('change',e=>{
  const f=e.target.files[0];if(!f)return;
  const img=new Image();
  img.onload=()=>{loadedImg=img;reprocessImg();URL.revokeObjectURL(img.src);};
  img.src=URL.createObjectURL(f);
});
function reprocessImg(){
  if(!loadedImg)return;
  bmpCtx.fillStyle='#000';bmpCtx.fillRect(0,0,128,64);
  const s=Math.min(128/loadedImg.width,64/loadedImg.height);
  const w=Math.round(loadedImg.width*s),h=Math.round(loadedImg.height*s);
  bmpCtx.drawImage(loadedImg,Math.floor((128-w)/2),Math.floor((64-h)/2),w,h);
  const imgD=bmpCtx.getImageData(0,0,128,64),d=imgD.data;
  const gray=new Float32Array(128*64);
  const thr=Number(document.getElementById('threshRange').value);
  const inv=document.getElementById('invertChk').checked;
  const dith=document.getElementById('ditherChk').checked;
  for(let i=0;i<128*64;i++){
    let g=0.299*d[i*4]+0.587*d[i*4+1]+0.114*d[i*4+2];
    gray[i]=inv?(255-g):g;
  }
  for(let y=0;y<64;y++){
    for(let x=0;x<128;x++){
      const idx=y*128+x,old=gray[idx],nv=old>=thr?255:0,err=old-nv;
      gray[idx]=nv;
      if(dith){
        if(x+1<128)gray[idx+1]+=err*7/16;
        if(y+1<64){
          if(x>0)gray[idx+127]+=err*3/16;
          gray[idx+128]+=err*5/16;
          if(x+1<128)gray[idx+129]+=err/16;
        }
      }
      const p=idx*4;d[p]=d[p+1]=d[p+2]=nv;d[p+3]=255;
    }
  }
  bmpCtx.putImageData(imgD,0,0);
}
function canvasPos(e){
  const r=bmpC.getBoundingClientRect();
  return [Math.floor((e.clientX-r.left)*128/r.width),Math.floor((e.clientY-r.top)*64/r.height)];
}
function paintPt(x,y){
  const erase=document.getElementById('eraseChk').checked;
  bmpCtx.fillStyle=erase?'#000':'#fff';
  bmpCtx.fillRect(x-1,y-1,2,2);
}
bmpC.addEventListener('pointerdown',e=>{drawing=true;bmpC.setPointerCapture(e.pointerId);const [x,y]=canvasPos(e);lastPx=[x,y];paintPt(x,y);});
bmpC.addEventListener('pointermove',e=>{
  if(!drawing)return;
  const [x,y]=canvasPos(e);
  if(lastPx){
    const steps=Math.max(Math.abs(x-lastPx[0]),Math.abs(y-lastPx[1]),1);
    for(let i=0;i<=steps;i++)paintPt(Math.round(lastPx[0]+(x-lastPx[0])*i/steps),Math.round(lastPx[1]+(y-lastPx[1])*i/steps));
  }
  lastPx=[x,y];
});
bmpC.addEventListener('pointerup',()=>{drawing=false;lastPx=null;});
bmpC.addEventListener('pointercancel',()=>{drawing=false;lastPx=null;});

function sendBitmap(){
  const d=bmpCtx.getImageData(0,0,128,64).data;
  let hex='';
  for(let y=0;y<64;y++){
    for(let bx=0;bx<16;bx++){
      let byte=0;
      for(let bit=0;bit<8;bit++){
        const idx=(y*128+(bx*8+bit))*4;
        if(d[idx]>127)byte|=(1<<bit);
      }
      hex+=byte.toString(16).padStart(2,'0');
    }
  }
  post('/api/bitmap',{hex}).then(ok=>toast(ok?'Sent to OLED!':'Upload failed'));
}
function clearBitmap(){
  post('/api/bitmap',{clear:1}).then(()=>toast('Back to Mochi eyes'));
}

// Web OTA Upload
function uploadOta(){
  const inp=document.getElementById('otaFile');
  if(!inp.files.length){toast('Choose a .bin file first');return;}
  const fd=new FormData();
  fd.append('update',inp.files[0]);
  const xhr=new XMLHttpRequest();
  const bar=document.getElementById('otaBar'),st=document.getElementById('otaStatus');
  xhr.upload.onprogress=e=>{
    if(e.lengthComputable){
      const p=Math.round((e.loaded/e.total)*100);
      bar.style.width=p+'%';
      st.textContent=`Uploading... ${p}%`;
    }
  };
  xhr.onload=()=>{
    if(xhr.status===200){
      bar.style.width='100%';
      st.textContent='Flash complete! Rebooting (reloading in 6s)...';
      setTimeout(()=>location.reload(),6000);
    }else{
      st.textContent='OTA failed: '+xhr.responseText;
    }
  };
  xhr.onerror=()=>{st.textContent='Upload error';};
  xhr.open('POST','/api/ota',true);
  xhr.send(fd);
}

// Live Status Sync
async function refreshStatus(){
  try{
    const r=await fetch('/api/status');
    if(!r.ok)return;
    const d=await r.json();
    document.querySelectorAll('#emoGrid button').forEach(b=>{
      b.classList.toggle('active',Number(b.dataset.emo)===d.emotion);
    });
    document.getElementById('autoBtn').textContent='Auto-Demo: '+(d.autoDemo?'ON':'OFF');
    document.getElementById('autoBtn').classList.toggle('active',d.autoDemo);
    document.getElementById('livingBtn').textContent='Living: '+(d.living?'ON':'OFF');
    document.getElementById('livingBtn').classList.toggle('active',d.living);
    if(d.botName){
      document.getElementById('brandTitle').textContent=d.botName+' Studio';
      document.getElementById('feedBtn').textContent='Feed '+d.botName;
      document.title=d.botName+' Studio';
    }
    curModeId=d.modeId||0;
    document.getElementById('clockBtn').classList.toggle('active',!!d.clockActive);
    document.getElementById('modePill').textContent=d.mode;
    document.getElementById('subStatus').textContent=EMO_NAMES[d.emotion]+' \u2022 '+d.ip;
    document.getElementById('gameBest').textContent=
      `Jump:${d.bestJump} Flap:${d.bestFlappy} Stack:${d.bestStack} Brk:${d.bestBreakout} Spc:${d.bestSpace} Rfx:${d.bestReflex?d.bestReflex+'ms':'--'}`;
    if(d.pomodoroActive){
      const m=String(Math.floor(d.pomodoroSec/60)).padStart(2,'0');
      const s=String(d.pomodoroSec%60).padStart(2,'0');
      document.getElementById('pomoDisplay').textContent=`${m}:${s}`;
    }else{
      document.getElementById('pomoDisplay').textContent='READY';
    }
    const act=document.activeElement?document.activeElement.tagName:'';
    if(act!=='INPUT'&&act!=='SELECT'){
      document.getElementById('contrastRange').value=d.contrast;
      document.getElementById('contrastVal').textContent=d.contrast;
      document.getElementById('demoRange').value=d.demoMs;
      document.getElementById('demoVal').textContent=(d.demoMs/1000).toFixed(1)+'s';
      if(d.hungryMin!==undefined)document.getElementById('hungrySel').value=String(d.hungryMin);
      document.getElementById('touchModeSel').value=d.touchMode;
      document.getElementById('imuModeSel').value=d.imuMode;
      document.getElementById('flipChk').checked=d.flip;
      document.getElementById('lowPwrChk').checked=d.wifiLowPwr;
      if(d.botName!==undefined)document.getElementById('botNameInp').value=d.botName;
      if(d.userName!==undefined)document.getElementById('userNameInp').value=d.userName;
    }
    document.getElementById('tMode').textContent=d.mode;
    document.getElementById('tIp').textContent=d.ip+' (mochi.local)';
    document.getElementById('tRssi').textContent=d.mode==='AP'?'SoftAP':(d.rssi+' dBm');
    document.getElementById('tCpu').textContent=d.cpuMhz+' MHz';
    document.getElementById('tImu').textContent=d.imu?(d.deskActive?'Desk (0x68)':'Travel (0x68)'):'Not detected';
    document.getElementById('tBatt').textContent=d.battPresent?(d.battPct+'% ('+(d.battMv/1000).toFixed(2)+'V) \u2022 '+d.battState):'Not wired';
    document.getElementById('tHeap').textContent=Math.round(d.heap/1024)+' KB';
    document.getElementById('tUp').textContent=d.uptime+'s';
    document.getElementById('tFw').textContent='v'+d.fw;
  }catch(e){}
}
refreshStatus();
setInterval(refreshStatus,1000);
if('serviceWorker' in navigator){navigator.serviceWorker.register('/sw.js').catch(()=>{});}
</script>
</body>
</html>)rawliteral";
