#pragma once
#include <Arduino.h>

static const char WEB_APP_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<meta name="theme-color" content="#0b0f19">
<link rel="manifest" href="/manifest.json">
<link rel="apple-touch-icon" href="/icon-192.png">
<link rel="icon" href="/icon-192.png" type="image/png">
<title>QBit Console</title>
<style>
:root{
  --bg:#090d16;--card:rgba(19,26,42,.92);--border:rgba(148,163,184,.16);
  --text:#f1f5f9;--muted:#94a3b8;--accent:#38bdf8;--accent2:#a855f7;
  --good:#34d399;--bad:#ef4444;
}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
body{
  margin:0;padding:12px 12px 32px;font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif;
  background:radial-gradient(circle at top right,#171c36,var(--bg) 52%);
  color:var(--text);min-height:100vh;
}
.wrap{max-width:560px;margin:0 auto}
header{display:flex;align-items:center;justify-content:space-between;margin-bottom:10px;gap:8px}
.brand{display:flex;align-items:center;gap:9px;min-width:0}
.logo{
  width:34px;height:34px;border-radius:10px;flex-shrink:0;
  background:linear-gradient(135deg,var(--accent),var(--accent2));
  display:grid;place-items:center;font-weight:800;font-size:13px;color:#060b14;
}
h1{font-size:16px;margin:0;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.sub{font-size:11px;color:var(--muted);margin-top:1px}
.pill{
  font-size:11px;font-weight:700;padding:4px 10px;border-radius:999px;white-space:nowrap;
  background:rgba(56,189,248,.14);border:1px solid rgba(56,189,248,.35);color:var(--accent);
}
.tabs{
  display:grid;grid-template-columns:1fr 1fr;gap:6px;padding:4px;border-radius:12px;
  background:rgba(15,23,42,.9);border:1px solid var(--border);margin-bottom:12px;
}
.tab{
  border:0;background:transparent;color:var(--muted);padding:8px;border-radius:9px;
  font-weight:600;font-size:13px;cursor:pointer;
}
.tab.active{background:rgba(56,189,248,.18);color:var(--text);border:1px solid rgba(56,189,248,.38)}
.panel{display:none}.panel.active{display:block}
.card{
  background:var(--card);border:1px solid var(--border);border-radius:14px;
  padding:12px;margin-bottom:10px;
}
.card h2{
  font-size:11px;text-transform:uppercase;letter-spacing:.8px;color:var(--muted);
  margin:0 0 8px;display:flex;justify-content:space-between;align-items:center;
}
.metrics{display:grid;grid-template-columns:repeat(2,1fr);gap:6px}
.m{
  background:rgba(11,16,28,.85);border:1px solid rgba(148,163,184,.1);
  border-radius:9px;padding:6px 8px;min-width:0;
}
.m .k{font-size:10px;color:var(--muted);text-transform:uppercase;letter-spacing:.4px}
.m .v{
  font-size:12px;font-weight:600;font-family:ui-monospace,SFMono-Regular,Consolas,monospace;
  white-space:nowrap;overflow:hidden;text-overflow:ellipsis;margin-top:2px;
}
.ok{color:var(--good)}.bad{color:#fca5a5}.acc{color:var(--accent)}
.btn{
  border:1px solid var(--border);background:rgba(30,41,59,.88);color:var(--text);
  padding:8px 10px;border-radius:9px;font-size:12px;font-weight:600;cursor:pointer;text-align:center;
}
.btn:active{transform:scale(.96)}
.btn.primary{background:rgba(56,189,248,.18);border-color:rgba(56,189,248,.48)}
.btn.active{background:linear-gradient(135deg,var(--accent),var(--accent2));color:#060b14;border-color:transparent}
.btn.danger{border-color:rgba(239,68,68,.45);color:#fca5a5}
.g4{display:grid;grid-template-columns:repeat(4,1fr);gap:6px}
.g3{display:grid;grid-template-columns:repeat(3,1fr);gap:6px}
.g2{display:grid;grid-template-columns:repeat(2,1fr);gap:6px}
@media(max-width:380px){.g4{grid-template-columns:repeat(3,1fr)}}
.row{display:flex;gap:6px;align-items:center}
input[type=text],input[type=password],input[type=number],select{
  width:100%;padding:8px 10px;border-radius:9px;border:1px solid var(--border);
  background:rgba(11,16,28,.95);color:var(--text);font-size:12px;outline:none;
}
input[type=range]{width:100%;accent-color:var(--accent)}
.tr{display:flex;justify-content:space-between;align-items:center;padding:5px 0;font-size:12px;gap:8px}
.pomo{
  font-size:20px;font-weight:800;font-variant-numeric:tabular-nums;
  font-family:ui-monospace,SFMono-Regular,Consolas,monospace;color:var(--accent);
}
.wifi-item{
  display:flex;justify-content:space-between;align-items:center;padding:6px 8px;
  border-radius:8px;background:rgba(11,16,28,.75);border:1px solid rgba(148,163,184,.1);
  font-size:12px;gap:8px;
}
.prog{height:8px;border-radius:999px;background:rgba(11,16,28,.9);border:1px solid var(--border);overflow:hidden;margin-top:7px}
.prog>div{height:100%;width:0%;background:linear-gradient(90deg,var(--accent),var(--good));transition:width .15s}
.toast{
  position:fixed;left:50%;bottom:14px;transform:translateX(-50%);
  background:#0f172a;border:1px solid var(--accent);color:var(--text);
  padding:7px 14px;border-radius:999px;font-size:12px;opacity:0;pointer-events:none;transition:.2s;
}
.toast.show{opacity:1}
</style>
</head>
<body>
<div class="wrap">
  <header>
    <div class="brand">
      <div class="logo">^_^</div>
      <div style="min-width:0">
        <h1 id="brandTitle">QBit Console</h1>
        <div class="sub" id="subStatus">Connecting...</div>
      </div>
    </div>
    <div class="pill" id="modePill">--</div>
  </header>

  <div class="tabs">
    <button class="tab active" onclick="openTab('main',this)">Monitor &amp; Control</button>
    <button class="tab" onclick="openTab('cfg',this)">Config &amp; OTA</button>
  </div>

  <!-- TAB 1: MONITOR & CONTROL -->
  <div id="tab-main" class="panel active">
    <div class="card">
      <h2><span>Live Telemetry</span><span class="acc" id="tFw">--</span></h2>
      <div class="metrics">
        <div class="m"><div class="k">HTTP RTT</div><div class="v acc" id="tRtt">--</div></div>
        <div class="m"><div class="k">Wi-Fi / RSSI</div><div class="v" id="tWifi">--</div></div>
        <div class="m"><div class="k">IP / Host</div><div class="v" id="tIp">--</div></div>
        <div class="m"><div class="k">Cloud MQTT</div><div class="v" id="tCloud">--</div></div>
        <div class="m"><div class="k">Battery</div><div class="v" id="tBatt">--</div></div>
        <div class="m"><div class="k">IMU (0x68)</div><div class="v" id="tImu">--</div></div>
        <div class="m"><div class="k">CPU / Heap</div><div class="v" id="tHeap">--</div></div>
        <div class="m"><div class="k">UDP / Buf</div><div class="v" id="tUdp">--</div></div>
        <div class="m"><div class="k">Uptime</div><div class="v" id="tUp">--</div></div>
        <div class="m"><div class="k">Device ID</div><div class="v" id="tDev">--</div></div>
      </div>
    </div>

    <div class="card">
      <h2>Expressions &amp; Actions</h2>
      <div class="g4" id="emoGrid">
        <button class="btn" data-emo="0" onclick="setEmo(0)">Idle</button>
        <button class="btn" data-emo="1" onclick="setEmo(1)">Happy</button>
        <button class="btn" data-emo="2" onclick="setEmo(2)">Angry</button>
        <button class="btn" data-emo="3" onclick="setEmo(3)">Sus</button>
        <button class="btn" data-emo="4" onclick="setEmo(4)">Love</button>
        <button class="btn" data-emo="5" onclick="setEmo(5)">Wow</button>
        <button class="btn" data-emo="6" onclick="setEmo(6)">Dizzy</button>
        <button class="btn" data-emo="7" onclick="setEmo(7)">Sleepy</button>
        <button class="btn" data-emo="8" onclick="setEmo(8)">Cry</button>
        <button class="btn" data-emo="9" onclick="setEmo(9)">Wink</button>
        <button class="btn" data-emo="10" onclick="setEmo(10)">Shy</button>
        <button class="btn" data-emo="11" onclick="setEmo(11)">Hungry</button>
      </div>
      <div class="g3" style="margin-top:8px">
        <button class="btn primary" onclick="act('feed')">Feed</button>
        <button class="btn primary" onclick="act('drink')">Hydrate</button>
        <button class="btn" onclick="act('blink')">Blink</button>
        <button class="btn" onclick="act('tap')">Boop</button>
        <button class="btn" onclick="act('shake')">Shake</button>
        <button class="btn" onclick="act('wake')">Wake</button>
      </div>
      <div class="g3" style="margin-top:6px">
        <button class="btn" id="livingBtn" onclick="act('living')">Living: ON</button>
        <button class="btn" id="autoBtn" onclick="act('autodemo')">Demo: OFF</button>
        <button class="btn" id="clockBtn" onclick="toggleClock()">Clock</button>
      </div>
    </div>

    <div class="card">
      <h2>Banner &amp; Pomodoro</h2>
      <div class="row" style="margin-bottom:8px">
        <input type="text" id="bannerMsg" maxlength="23" placeholder="Speech bubble (max 23)...">
        <button class="btn primary" style="flex-shrink:0" onclick="sendBanner()">Send</button>
      </div>
      <div class="tr" style="padding:2px 0 6px">
        <span style="color:var(--muted)">Pomodoro</span>
        <span class="pomo" id="pomoDisplay">READY</span>
      </div>
      <div class="g4" style="grid-template-columns:repeat(5,1fr)">
        <button class="btn" onclick="pomo(5)">5m</button>
        <button class="btn" onclick="pomo(15)">15m</button>
        <button class="btn" onclick="pomo(25)">25m</button>
        <button class="btn" onclick="pomo(45)">45m</button>
        <button class="btn danger" onclick="pomo(0)">Stop</button>
      </div>
      <div class="g4" style="margin-top:8px">
        <button class="btn" onclick="act('water')">Water</button>
        <button class="btn" id="karaokeBtn" onclick="act('karaoke')">Karaoke</button>
        <button class="btn" onclick="act('battlow')">Low Batt</button>
        <button class="btn" onclick="act('battfull')">Full Batt</button>
      </div>
    </div>
  </div>

  <!-- TAB 2: CONFIG & OTA -->
  <div id="tab-cfg" class="panel">
    <div class="card">
      <h2>Display, Reminders &amp; Names</h2>
      <div class="tr"><span>OLED Brightness</span><span class="acc" id="cVal">200</span></div>
      <input type="range" id="cRange" min="10" max="255" value="200"
             oninput="g('cVal').textContent=this.value" onchange="saveSettings()">
      <div class="tr">
        <span>Feed Me</span>
        <select id="hungrySel" style="width:130px" onchange="saveSettings()">
          <option value="0">Off</option><option value="1">1m</option><option value="2">2m</option>
          <option value="5">5m</option><option value="15">15m</option><option value="30">30m</option><option value="60">60m</option>
        </select>
      </div>
      <div class="tr">
        <span>Water Reminder</span>
        <select id="waterSel" style="width:130px" onchange="saveSettings()">
          <option value="0">Off</option><option value="30">30m</option><option value="45">45m</option>
          <option value="60">60m</option><option value="90">90m</option><option value="120">120m</option>
        </select>
      </div>
      <div class="tr">
        <span>Single-Tap</span>
        <select id="touchSel" style="width:130px" onchange="saveSettings()">
          <option value="0">Cycle</option><option value="1">Pet</option><option value="2">Boop</option>
        </select>
      </div>
      <div class="tr">
        <span>IMU Mode</span>
        <select id="imuSel" style="width:130px" onchange="saveSettings()">
          <option value="0">Auto</option><option value="1">Desk</option><option value="2">Keychain</option>
        </select>
      </div>
      <div class="g2" style="margin-top:6px">
        <label class="tr" style="justify-content:flex-start"><input type="checkbox" id="flipChk" onchange="saveSettings()"><span>Flip 180&deg;</span></label>
        <label class="tr" style="justify-content:flex-start"><input type="checkbox" id="lowPwrChk" onchange="saveSettings()"><span>Low Wi-Fi TX</span></label>
      </div>
      <button class="btn primary" style="width:100%;margin:6px 0" onclick="calImu()">Calibrate IMU (Keep Flat)</button>
      <div class="g2" style="margin-top:4px">
        <input type="text" id="botInp" maxlength="14" placeholder="Bot Name">
        <input type="text" id="usrInp" maxlength="14" placeholder="Your Name">
      </div>
      <button class="btn" style="width:100%;margin-top:6px" onclick="saveId()">Save Names</button>
    </div>

    <div class="card">
      <h2><span>Cloud MQTT (TLS)</span><span id="cldState" class="acc">--</span></h2>
      <div style="display:flex;flex-direction:column;gap:6px">
        <label class="tr" style="padding:0"><span>Enable Cloud</span><input type="checkbox" id="cldEn"></label>
        <input type="text" id="cldHost" placeholder="Broker Host (e.g. host.duckdns.org)">
        <div class="row">
          <input type="number" id="cldPort" value="8883" style="width:92px;flex-shrink:0">
          <input type="text" id="cldId" placeholder="Device ID">
        </div>
        <div class="g2">
          <input type="text" id="cldUser" placeholder="Username">
          <input type="password" id="cldPass" placeholder="Password (leave blank to keep)">
        </div>
        <button class="btn primary" onclick="saveCloud()">Save &amp; Apply Cloud</button>
      </div>
    </div>

    <div class="card">
      <h2><span>Saved Wi-Fi</span><span id="wifiCount" class="acc">0/5</span></h2>
      <div id="wifiList" style="display:flex;flex-direction:column;gap:5px;margin-bottom:8px"></div>
      <div style="display:flex;flex-direction:column;gap:6px">
        <input type="text" id="wSsid" placeholder="SSID">
        <input type="password" id="wPass" placeholder="Password">
        <div class="g3">
          <button class="btn" onclick="addWifi(0)">Add</button>
          <button class="btn primary" onclick="addWifi(1)">Add &amp; Reboot</button>
          <button class="btn danger" onclick="resetWifi()">Reset AP</button>
        </div>
      </div>
    </div>

    <div class="card">
      <h2>Wireless Web OTA (.bin)</h2>
      <input type="file" id="otaFile" accept=".bin" style="font-size:12px;margin-bottom:8px;width:100%">
      <button class="btn primary" style="width:100%" onclick="uploadOta()">Flash Firmware</button>
      <div class="prog"><div id="otaBar"></div></div>
      <div style="font-size:11px;color:var(--muted);margin-top:5px" id="otaSt">Idle</div>
    </div>
  </div>
</div>
<div class="toast" id="toast"></div>

<script>
const EMO=['Idle','Happy','Angry','Sus','Love','Wow','Dizzy','Sleepy','Cry','Wink','Shy','Hungry','Eating'];
const g=id=>document.getElementById(id);
let toastT=null,clockOn=false;
function toast(m){
  const el=g('toast');el.textContent=m;el.classList.add('show');
  clearTimeout(toastT);toastT=setTimeout(()=>el.classList.remove('show'),1800);
}
function openTab(id,btn){
  document.querySelectorAll('.panel').forEach(p=>p.classList.remove('active'));
  document.querySelectorAll('.tab').forEach(t=>t.classList.remove('active'));
  g('tab-'+id).classList.add('active');btn.classList.add('active');
  if(id==='cfg'){loadCloud();loadWifi();}
}
async function post(url,params){
  try{
    const r=await fetch(url,{method:'POST',body:new URLSearchParams(params)});
    return r.ok;
  }catch(e){return false;}
}
function setEmo(id){post('/api/emotion',{id}).then(()=>refreshStatus());}
function act(type){post('/api/action',{type}).then(()=>refreshStatus());}
function pomo(min){post('/api/pomodoro',{min}).then(()=>refreshStatus());}
function toggleClock(){
  post('/api/clock',{open:clockOn?0:1}).then(ok=>{
    toast(ok?(clockOn?'Face view':'Clock view'):'Connect Wi-Fi first');
    refreshStatus();
  });
}
function sendBanner(){
  const msg=g('bannerMsg').value.trim();if(!msg)return;
  post('/api/banner',{msg,ms:4000}).then(ok=>toast(ok?'Sent':'Failed'));
}
function saveSettings(){
  post('/api/settings',{
    contrast:g('cRange').value,
    hungryMin:g('hungrySel').value,
    waterMin:g('waterSel').value,
    touchMode:g('touchSel').value,
    imuMode:g('imuSel').value,
    flip:g('flipChk').checked?1:0,
    wifiLowPwr:g('lowPwrChk').checked?1:0
  }).then(ok=>toast(ok?'Saved':'Failed'));
}
function calImu(){post('/api/calibrate',{}).then(ok=>toast(ok?'IMU calibrated':'No IMU'));}
function saveId(){
  post('/api/identity',{botName:g('botInp').value.trim(),userName:g('usrInp').value.trim()})
    .then(ok=>{if(ok){toast('Names saved');refreshStatus();}});
}
async function loadCloud(){
  try{
    const r=await fetch('/api/cloud');if(!r.ok)return;
    const c=await r.json();
    g('cldEn').checked=!!c.enabled;
    g('cldHost').value=c.host||'';
    g('cldPort').value=c.port||8883;
    g('cldId').value=c.deviceId||'';
    g('cldUser').value=c.user||'';
    g('cldState').textContent=c.connected?'CONNECTED':(c.enabled?'OFFLINE':'OFF');
    g('cldState').className=c.connected?'ok':'acc';
  }catch(e){}
}
function saveCloud(){
  const p={
    enabled:g('cldEn').checked?1:0,
    host:g('cldHost').value.trim(),
    port:g('cldPort').value||8883,
    deviceId:g('cldId').value.trim(),
    user:g('cldUser').value.trim()
  };
  const pw=g('cldPass').value;if(pw)p.pass=pw;
  post('/api/cloud',p).then(ok=>{
    toast(ok?'Cloud updated':'Save failed');
    if(ok){g('cldPass').value='';setTimeout(loadCloud,600);setTimeout(refreshStatus,800);}
  });
}
async function loadWifi(){
  try{
    const r=await fetch('/api/wifi/list');if(!r.ok)return;
    const d=await r.json();const ssids=d.ssids||[];
    g('wifiCount').textContent=ssids.length+'/5';
    const box=g('wifiList');box.textContent='';
    ssids.forEach((s,i)=>{
      const row=document.createElement('div');row.className='wifi-item';
      const lbl=document.createElement('span');
      lbl.textContent=(s===d.active)?(s+' (Active)'):s;
      if(s===d.active)lbl.className='ok';
      const btn=document.createElement('button');btn.className='btn danger';
      btn.style.padding='4px 8px';btn.textContent='Remove';
      btn.onclick=()=>post('/api/wifi/delete',{index:i}).then(()=>loadWifi());
      row.appendChild(lbl);row.appendChild(btn);box.appendChild(row);
    });
  }catch(e){}
}
function addWifi(reboot){
  const ssid=g('wSsid').value.trim();if(!ssid){toast('Enter SSID');return;}
  post('/api/wifi/add',{ssid,pass:g('wPass').value,reboot}).then(ok=>{
    toast(ok?(reboot?'Saved, rebooting...':'Added'):'Failed');
    if(ok&&!reboot){g('wSsid').value='';g('wPass').value='';loadWifi();}
  });
}
function resetWifi(){
  post('/api/wifi/reset',{}).then(()=>toast('Resetting to AP...'));
}
function uploadOta(){
  const inp=g('otaFile');if(!inp.files.length){toast('Pick a .bin file');return;}
  const fd=new FormData();fd.append('update',inp.files[0]);
  const xhr=new XMLHttpRequest();
  xhr.upload.onprogress=e=>{
    if(e.lengthComputable){
      const p=Math.round(e.loaded*100/e.total);
      g('otaBar').style.width=p+'%';g('otaSt').textContent='Uploading '+p+'%';
    }
  };
  xhr.onload=()=>{
    if(xhr.status===200){
      g('otaBar').style.width='100%';g('otaSt').textContent='Done! Rebooting...';
      setTimeout(()=>location.reload(),6000);
    }else{g('otaSt').textContent='Error: '+xhr.responseText;}
  };
  xhr.onerror=()=>{g('otaSt').textContent='Upload error';};
  xhr.open('POST','/api/ota',true);xhr.send(fd);
}
async function refreshStatus(){
  const t0=performance.now();
  try{
    const r=await fetch('/api/status');if(!r.ok)return;
    const d=await r.json();
    const rtt=Math.max(1,Math.round(performance.now()-t0));
    clockOn=!!d.clockActive;
    document.querySelectorAll('#emoGrid button').forEach(b=>b.classList.toggle('active',Number(b.dataset.emo)===d.emotion));
    g('livingBtn').textContent='Living: '+(d.living?'ON':'OFF');
    g('livingBtn').classList.toggle('active',!!d.living);
    g('autoBtn').textContent='Demo: '+(d.autoDemo?'ON':'OFF');
    g('autoBtn').classList.toggle('active',!!d.autoDemo);
    g('clockBtn').classList.toggle('active',clockOn);
    g('karaokeBtn').classList.toggle('active',!!d.karaoke);
    if(d.botName){g('brandTitle').textContent=d.botName+' Console';document.title=d.botName+' Console';}
    g('modePill').textContent=d.mode+' \u2022 '+rtt+'ms';
    g('subStatus').textContent=(EMO[d.emotion]||'Idle')+' \u2022 '+d.ip;
    if(d.pomodoroActive){
      const m=String(Math.floor(d.pomodoroSec/60)).padStart(2,'0');
      const s=String(d.pomodoroSec%60).padStart(2,'0');
      g('pomoDisplay').textContent=(d.pomodoroBreak?'BREAK ':'FOCUS ')+m+':'+s;
      g('pomoDisplay').style.color=d.pomodoroBreak?'var(--good)':'var(--accent)';
    }else{
      g('pomoDisplay').textContent='READY';g('pomoDisplay').style.color='var(--accent)';
    }
    g('tFw').textContent='v'+d.fw;
    g('tRtt').textContent=rtt+' ms';
    g('tWifi').textContent=d.mode==='AP'?'SoftAP':(d.mode+' '+d.rssi+' dBm');
    g('tIp').textContent=d.ip;
    const cld=g('tCloud');
    if(d.cloudOk){cld.textContent='Connected';cld.className='v ok';}
    else if(d.cloudEn){cld.textContent='Enabled (Off)';cld.className='v bad';}
    else{cld.textContent='Off';cld.className='v';}
    g('tBatt').textContent=d.battPresent?(d.battPct+'% '+(d.battMv/1000).toFixed(2)+'V '+d.battState):'Not wired';
    g('tImu').textContent=d.imu?(d.deskActive?'Desk':'Travel'):'None';
    g('tHeap').textContent=d.cpuMhz+'MHz / '+Math.round(d.heap/1024)+'KB';
    const tot=(d.udpRx||0)+(d.udpLost||0);
    const loss=tot>0?((d.udpLost*100/tot).toFixed(1)+'%'):'0%';
    g('tUdp').textContent=loss+' ('+(d.udpBuf||0)+'/'+(d.udpBufCap||24)+')';
    g('tUp').textContent=d.uptime+'s';
    g('tDev').textContent=d.deviceId||'--';
    const tag=document.activeElement?document.activeElement.tagName:'';
    if(tag!=='INPUT'&&tag!=='SELECT'){
      g('cRange').value=d.contrast;g('cVal').textContent=d.contrast;
      if(d.hungryMin!==undefined)g('hungrySel').value=String(d.hungryMin);
      if(d.waterMin!==undefined)g('waterSel').value=String(d.waterMin);
      g('touchSel').value=String(d.touchMode);
      g('imuSel').value=String(d.imuMode);
      g('flipChk').checked=!!d.flip;
      g('lowPwrChk').checked=!!d.wifiLowPwr;
      if(d.botName!==undefined)g('botInp').value=d.botName;
      if(d.userName!==undefined)g('usrInp').value=d.userName;
    }
  }catch(e){}
}
refreshStatus();
setInterval(refreshStatus,2500);
if('serviceWorker' in navigator){navigator.serviceWorker.register('/sw.js').catch(()=>{});}
</script>
</body>
</html>)rawliteral";
