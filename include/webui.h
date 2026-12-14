#pragma once
#include <Arduino.h>

// Single-page web UI served by the ESP32 at "/". Talks to /ws (telemetry) and /control/* (REST).
static const char WEBUI_HTML[] PROGMEM = R"HTML(<!doctype html>
<html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Ball Mill</title>
<style>
:root{--bg:#10141a;--card:#1a2029;--fg:#e8edf3;--mut:#8b97a6;--ok:#3ecf6e;--warn:#f5a524;--err:#ff5d5d;--acc:#4da3ff;--line:#2a3340}
@media(prefers-color-scheme:light){:root{--bg:#f2f4f7;--card:#fff;--fg:#17202b;--mut:#5b6877;--line:#dde3ea}}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--fg);font:16px system-ui,sans-serif}
main{max-width:760px;margin:0 auto;padding:12px 16px 40px;display:grid;gap:12px}
h1{font-size:20px;margin:8px 0 0;display:flex;gap:10px;align-items:center;justify-content:space-between}
.card{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:14px}
.card h2{font-size:13px;letter-spacing:.06em;text-transform:uppercase;color:var(--mut);margin:0 0 10px}
.pill{font-size:13px;padding:3px 10px;border-radius:99px;background:var(--line);color:var(--mut)}
.pill.running{background:var(--ok);color:#06210f}.pill.paused{background:var(--warn);color:#2b1c00}
.pill.aligning{background:var(--acc);color:#001a33}.pill.err{background:var(--err);color:#fff}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(120px,1fr));gap:10px}
.big{font-size:26px;font-weight:600;font-variant-numeric:tabular-nums}.lbl{font-size:12px;color:var(--mut)}
.bar{height:10px;background:var(--line);border-radius:6px;overflow:hidden;margin-top:12px}
.bar>i{display:block;height:100%;width:0;background:var(--ok);transition:width .3s}
.tabs{display:flex;gap:6px;margin-bottom:12px}.tabs button{flex:1}
button,input,select{font:inherit;color:var(--fg);background:var(--bg);border:1px solid var(--line);border-radius:8px;padding:9px 12px}
button{cursor:pointer}button.on{background:var(--acc);color:#001a33;border-color:var(--acc)}
button.go{background:var(--ok);color:#06210f;border-color:var(--ok)}button.stop{background:var(--err);color:#fff;border-color:var(--err)}
button:disabled{opacity:.4;cursor:default}
.row{display:flex;gap:10px;align-items:center;flex-wrap:wrap;margin:8px 0}.row>label{min-width:110px;color:var(--mut);font-size:14px}
input[type=number],input[type=text],input[type=password]{width:110px}input[type=text],input[type=password]{width:170px}
input[type=range]{flex:1;min-width:140px;padding:0}
.note{color:var(--mut);font-size:14px}.hl{color:var(--acc);font-weight:600}
#fault{display:none;background:var(--err);color:#fff;border-radius:10px;padding:10px 14px}
canvas{width:100%;height:150px;display:block}
.btns{display:flex;gap:8px}.btns button{flex:1;padding:14px}
details summary{cursor:pointer;color:var(--mut);font-size:13px;text-transform:uppercase;letter-spacing:.06em}
</style></head><body><main>
<h1><span>Ball Mill</span><span><span class="pill" id="conn">offline</span> <span class="pill" id="state">–</span></span></h1>
<div id="fault"></div>

<section class="card"><h2>Status</h2>
 <div class="grid">
  <div><div class="big" id="elapsed">00:00:00</div><div class="lbl">Laufzeit</div></div>
  <div><div class="big" id="revs">0</div><div class="lbl">Umdrehungen</div></div>
  <div><div class="big"><span id="rpm">0.0</span> <small id="rpmT" class="lbl"></small></div><div class="lbl">Drehzahl ist / soll [U/min]</div></div>
  <div><div class="big" id="eta">–</div><div class="lbl" id="etaL">Restzeit</div></div>
 </div>
 <div class="note" style="margin-top:10px" id="finish"></div>
 <div class="bar"><i id="prog"></i></div>
</section>

<section class="card"><h2>Auftrag</h2>
 <div class="tabs"><button data-m="rotations">Umdrehungen</button><button data-m="time">Zeit</button><button data-m="manual">Manuell</button></div>
 <div class="row"><label>Drehzahl</label><input type="range" id="rpmS" min="10" max="160" value="60"><input type="number" id="rpmN" min="10" max="160" value="60"> <span class="note">U/min</span></div>
 <div class="row" id="rowRev"><label>Umdrehungen</label><input type="number" id="revIn" min="1" value="3600"></div>
 <div class="row" id="rowTime"><label>Zeit</label><input type="number" id="hIn" min="0" value="1" style="width:80px"> h <input type="number" id="mIn" min="0" max="59" value="0" style="width:80px"> min</div>
 <div class="note" id="calc"></div>
 <div class="row btns" style="margin-top:14px"><button class="go" id="bStart">Start</button><button id="bPause">Pause</button><button class="stop" id="bStop">Stop</button></div>
 <div class="note" style="margin-top:8px">Stop richtet die Trommel am Magneten aus (Ausrichtung). Drehzahl lässt sich auch während des Laufs ändern.</div>
</section>

<section class="card"><h2>Drehzahlregelung</h2>
 <canvas id="chart" width="720" height="300"></canvas>
 <div class="note" id="pidInfo"></div>
</section>

<section class="card"><h2>LED-Streifen</h2>
 <div class="row"><div class="tabs" style="margin:0"><button data-l="auto">Status</button><button data-l="on">Weiß</button><button data-l="off">Aus</button></div></div>
 <div class="row"><label>Helligkeit</label><input type="range" id="ledB" min="1" max="255" value="60"></div>
 <div class="note">Status: Blau = bereit, Grün-Balken = Fortschritt, Orange = Pause, Cyan = Ausrichten, Rot = Fehler.</div>
</section>

<section class="card"><details><summary>Regler &amp; Verbindung</summary>
 <div class="row"><label>Max. Drehzahl</label><input type="number" id="sMax" min="20" max="400"></div>
 <div class="row"><label>PID Kp / Ki / Kd</label><input type="number" id="sKp" step="0.05"><input type="number" id="sKi" step="0.05"><input type="number" id="sKd" step="0.01"></div>
 <div class="row"><button id="bSet">Reglerwerte speichern</button> <span class="note" id="ppr"></span></div>
 <hr style="border:0;border-top:1px solid var(--line);margin:14px 0">
 <div class="row"><label>MQTT Broker</label><input type="text" id="qHost" placeholder="192.168.74.90"><input type="number" id="qPort" value="1883" style="width:80px"></div>
 <div class="row"><label>Benutzer / Passwort</label><input type="text" id="qUser"><input type="password" id="qPass" placeholder="(unverändert)"></div>
 <div class="row"><label>Topic-Basis</label><input type="text" id="qBase" value="ballmill"></div>
 <div class="row"><button id="bMq">MQTT speichern</button> <span class="note" id="mqS"></span></div>
 <div class="note">Topics: <code>&lt;basis&gt;/telemetry</code>, <code>&lt;basis&gt;/status</code>; Befehle <code>&lt;basis&gt;/cmd/start|pause|stop|rpm|config|led|brightness</code>.</div>
</details></section>
</main>
<script>
const $=id=>document.getElementById(id);
let mode='rotations',T={status:'stopped'},ws,hist=[],lastH=0,cfgLoaded=false,ledSet=0;
const pad=n=>String(n).padStart(2,'0');
const hms=s=>pad(Math.floor(s/3600))+':'+pad(Math.floor(s%3600/60))+':'+pad(Math.floor(s%60));
const dur=s=>s>=3600?Math.floor(s/3600)+' h '+pad(Math.round(s%3600/60))+' min':s>=60?Math.floor(s/60)+' min '+pad(Math.round(s%60))+' s':Math.round(s)+' s';
const post=(u,b)=>fetch(u,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(b||{})}).then(r=>r.json()).catch(()=>({}));
const rpmVal=()=>Math.max(1,+$('rpmN').value||60);
function plan(){ // linked conversion: revolutions <-> time at the chosen speed
  const r=rpmVal();
  if(mode==='rotations'){const rev=+$('revIn').value||0;$('calc').innerHTML='= <span class="hl">'+dur(rev/r*60)+'</span> bei '+r+' U/min';}
  else if(mode==='time'){const s=(+$('hIn').value||0)*3600+(+$('mIn').value||0)*60;$('calc').innerHTML='= <span class="hl">'+Math.round(s/60*r)+' Umdrehungen</span> bei '+r+' U/min';}
  else $('calc').textContent='Läuft bis Stop.';
}
function setMode(m){mode=m;document.querySelectorAll('[data-m]').forEach(b=>b.classList.toggle('on',b.dataset.m===m));
  $('rowRev').style.display=m==='rotations'?'':'none';$('rowTime').style.display=m==='time'?'':'none';plan();}
document.querySelectorAll('[data-m]').forEach(b=>b.onclick=()=>setMode(b.dataset.m));
function syncRpm(v){v=Math.max(10,Math.min(+$('rpmS').max,+v||10));$('rpmS').value=v;$('rpmN').value=v;plan();
  if(T.status==='running'||T.status==='paused')post('/control/runtime_update',{rpm:v});}
$('rpmS').oninput=e=>syncRpm(e.target.value);$('rpmN').onchange=e=>syncRpm(e.target.value);
['revIn','hIn','mIn'].forEach(i=>$(i).oninput=plan);
$('bStart').onclick=async()=>{
  if(T.status==='stopped'){
    let value=0;if(mode==='rotations')value=+$('revIn').value||0;if(mode==='time')value=(+$('hIn').value||0)*3600+(+$('mIn').value||0)*60;
    if(mode!=='manual'&&value<=0){alert('Bitte einen Zielwert angeben.');return;}
    await post('/control/config',{mode,value,rpm:rpmVal()});
  }
  post('/control/start');};
$('bPause').onclick=()=>post('/control/pause');$('bStop').onclick=()=>post('/control/stop');
document.querySelectorAll('[data-l]').forEach(b=>b.onclick=()=>{post('/control/led',{state:b.dataset.l});ledSet=Date.now();T.led_mode=b.dataset.l;ledUi();});
$('ledB').onchange=e=>post('/control/led',{state:T.led_mode||'auto',brightness:+e.target.value});
function ledUi(){document.querySelectorAll('[data-l]').forEach(b=>b.classList.toggle('on',b.dataset.l===T.led_mode));}
function render(){
  const st=T.status,busy=st==='running'||st==='paused'||st==='aligning';
  const p=$('state');p.textContent=T.fault?'Fehler':({running:'Läuft',paused:'Pause',stopped:'Bereit',aligning:'Ausrichten'}[st]||st);
  p.className='pill '+(T.fault?'err':st);
  $('fault').style.display=T.fault?'block':'none';
  $('fault').textContent=T.fault==='hall_timeout'?'Kein Hall-Signal – Motor wurde gestoppt. Magnet/Sensor und Verdrahtung prüfen.':T.fault||'';
  $('elapsed').textContent=hms(T.time||0);$('revs').textContent=T.revolutions||0;
  $('rpm').textContent=(T.hall_rpm||0).toFixed(1);$('rpmT').textContent='/ '+(T.rpm||0);
  const eta=T.eta_s;
  if(eta==null||eta<0){$('eta').textContent='–';$('finish').textContent='';}
  else{$('eta').textContent=hms(eta);$('etaL').textContent=st==='running'||st==='paused'?'Restzeit':'Geplante Dauer';
    const f=new Date(Date.now()+eta*1000);
    $('finish').textContent=(st==='running'?'Fertig um ':'Bei Start fertig um ')+f.toLocaleTimeString('de-DE',{hour:'2-digit',minute:'2-digit'})+(f.toDateString()!==new Date().toDateString()?' ('+f.toLocaleDateString('de-DE')+')':'')+' Uhr';}
  $('prog').style.width=(T.progress>=0?T.progress*100:(st==='running'?100:0))+'%';
  $('bStart').disabled=st==='running'||st==='aligning';$('bPause').disabled=st!=='running';$('bStop').disabled=!(st==='running'||st==='paused');
  document.querySelectorAll('[data-m]').forEach(b=>b.disabled=busy);['revIn','hIn','mIn'].forEach(i=>$(i).disabled=busy);
  if(busy&&document.activeElement!==$('rpmN')){$('rpmS').value=T.rpm;$('rpmN').value=T.rpm;}
  if(!busy)$('rpmN').disabled=false;
  if(Date.now()-ledSet>1500){ledUi();if(document.activeElement!==$('ledB'))$('ledB').value=T.led_bright||60;}
  $('pidInfo').textContent=(T.pid_active?'Regelung aktiv':'Regelung aus')+' · PWM '+Math.round((T.duty||0)/255*100)+' % · Leistung '+(T.power_w||0).toFixed(1)+' W';
  $('mqS').textContent=T.mqtt?'verbunden':'nicht verbunden';
}
function chart(){
  const c=$('chart'),x=c.getContext('2d'),W=c.width,H=c.height;x.clearRect(0,0,W,H);
  if(hist.length<2)return;
  const max=Math.max(20,...hist.map(h=>Math.max(h.a,h.s)))*1.15;
  const css=getComputedStyle(document.body);
  x.strokeStyle=css.getPropertyValue('--line');x.fillStyle=css.getPropertyValue('--mut');x.font='20px system-ui';
  for(let i=0;i<=4;i++){const y=H-i/4*H;x.beginPath();x.moveTo(0,y);x.lineTo(W,y);x.stroke();x.fillText(Math.round(max*i/4),4,y-4);}
  const line=(k,col)=>{x.beginPath();hist.forEach((h,i)=>{const px=i/(hist.length-1)*W,py=H-h[k]/max*H;i?x.lineTo(px,py):x.moveTo(px,py);});x.strokeStyle=col;x.lineWidth=3;x.stroke();};
  line('s',css.getPropertyValue('--mut'));line('a',css.getPropertyValue('--acc'));
}
function connect(){
  ws=new WebSocket('ws://'+location.host+'/ws');
  ws.onopen=()=>{$('conn').textContent='verbunden';$('conn').className='pill running';};
  ws.onclose=()=>{$('conn').textContent='offline';$('conn').className='pill err';setTimeout(connect,2000);};
  ws.onmessage=e=>{try{T=JSON.parse(e.data);}catch(_){return;}
    const n=Date.now();if(n-lastH>500){lastH=n;hist.push({a:T.hall_rpm||0,s:T.status==='running'?T.rpm:0});if(hist.length>240)hist.shift();chart();}
    render();};
}
async function loadCfg(){
  try{const c=await (await fetch('/control/settings')).json();
   $('sMax').value=c.max_rpm;$('sKp').value=c.pid_kp;$('sKi').value=c.pid_ki;$('sKd').value=c.pid_kd;
   $('rpmS').max=c.max_rpm;$('rpmN').max=c.max_rpm;
   $('ppr').textContent='Magnete pro Umdrehung (Firmware): '+c.pulses_per_rev;
   $('qHost').value=c.mqtt_host||'';$('qPort').value=c.mqtt_port||1883;$('qUser').value=c.mqtt_user||'';$('qBase').value=c.mqtt_base||'ballmill';}catch(_){}
}
$('bSet').onclick=async()=>{await post('/control/settings',{max_rpm:+$('sMax').value,pid_kp:+$('sKp').value,pid_ki:+$('sKi').value,pid_kd:+$('sKd').value});loadCfg();};
$('bMq').onclick=async()=>{await post('/control/mqtt',{host:$('qHost').value.trim(),port:+$('qPort').value,user:$('qUser').value,pass:$('qPass').value,base:$('qBase').value.trim()||'ballmill'});$('qPass').value='';$('mqS').textContent='gespeichert …';};
setMode('rotations');loadCfg();connect();
</script></body></html>)HTML";
