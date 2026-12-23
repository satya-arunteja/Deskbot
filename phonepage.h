// phonepage.h - the phone page, served by the bot itself (phone.cpp).
// Plain HTML/CSS/JS, no internet needed. Edit freely: it is just a web page in a string.
#pragma once
const char PHONE_PAGE[] PROGMEM = R"HTML(<!doctype html>
<html lang="en"><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#0c0d11">
<meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-capable" content="yes">
<title>deskbot</title>
<style>
:root{--bg:#0c0d11;--card:#17191f;--card2:#1f222a;--line:#2a2e38;--text:#eef1f7;--dim:#8d93a3;--acc:#8fd3ff;--acc2:#c3a6ff;--ok:#7be0a6;--bad:#ff8a8a;--r:22px}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{margin:0;background:var(--bg);color:var(--text);font:15px/1.35 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}
body{padding:calc(14px + env(safe-area-inset-top)) 14px calc(28px + env(safe-area-inset-bottom))}
h1{font-size:22px;margin:0;letter-spacing:.2px}
h2{font-size:13px;font-weight:600;color:var(--dim);margin:0 0 10px;text-transform:uppercase;letter-spacing:.8px}
.top{display:flex;align-items:center;justify-content:space-between;margin:2px 2px 14px}
.dot{width:9px;height:9px;border-radius:50%;background:var(--dim);display:inline-block;margin-right:6px}
.dot.on{background:var(--ok);box-shadow:0 0 10px var(--ok)}.dot.off{background:var(--bad)}
.sub{color:var(--dim);font-size:13px}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:12px}
.card{background:var(--card);border:1px solid var(--line);border-radius:var(--r);padding:14px}
.wide{grid-column:1/-1}
.row{display:flex;gap:8px;flex-wrap:wrap;align-items:center}
button,.chip{font:inherit;color:var(--text);background:var(--card2);border:1px solid var(--line);border-radius:14px;padding:10px 12px;cursor:pointer;transition:transform .08s,background .15s}
button:active,.chip:active{transform:scale(.95)}
button.acc{background:var(--acc);color:#06121b;border-color:transparent;font-weight:600}
button.big{flex:1;min-width:0;padding:14px 8px;border-radius:16px}
.chips{display:flex;flex-wrap:wrap;gap:7px}
.chip{padding:8px 11px;border-radius:999px;font-size:14px}
.chip.sel{background:var(--acc2);color:#160c2b;border-color:transparent;font-weight:600}
.scroll{max-height:230px;overflow:auto;padding-right:2px}
.face{display:flex;gap:16px;justify-content:center;align-items:center;height:64px;background:#000;border-radius:16px;margin-bottom:12px}
.eye{width:34px;height:40px;background:#e9f2ff;border-radius:12px;transition:all .35s cubic-bezier(.3,1.4,.5,1)}
.happy .eye{height:16px;border-radius:20px 20px 6px 6px}
.sad .eye{height:28px;border-radius:6px 6px 14px 14px}.sad .eye:first-child{transform:rotate(-8deg)}.sad .eye:last-child{transform:rotate(8deg)}
.sleepy .eye{height:6px;border-radius:4px}
.angry .eye{height:24px;border-radius:4px 4px 12px 12px}.angry .eye:first-child{transform:rotate(12deg)}.angry .eye:last-child{transform:rotate(-12deg)}
.bored .eye{height:18px;border-radius:5px}
.asleep .eye{height:3px}
.stat{display:flex;justify-content:space-between;font-size:13px;color:var(--dim);margin:6px 0 3px}
.bar{height:7px;background:var(--card2);border-radius:9px;overflow:hidden}
.bar i{display:block;height:100%;background:linear-gradient(90deg,var(--acc),var(--acc2));border-radius:9px;transition:width .6s}
.big-num{font-size:28px;font-weight:700}
textarea{width:100%;font:inherit;color:var(--text);background:var(--card2);border:1px solid var(--line);border-radius:16px;padding:12px;resize:none;height:84px;outline:none}
textarea:focus{border-color:var(--acc)}
.count{font-size:12px;color:var(--dim)}.count.full{color:var(--bad)}
.note{font-size:12px;color:var(--dim);min-height:16px}
.pad{display:grid;grid-template-columns:repeat(3,64px);grid-template-rows:repeat(3,56px);gap:8px;justify-content:center;margin-top:10px;touch-action:none}
.pad button{padding:0;font-size:22px;border-radius:16px}
input[type=range]{width:100%;accent-color:var(--acc)}
.sw{position:relative;width:52px;height:30px;flex:none}
.sw input{display:none}.sw span{position:absolute;inset:0;background:var(--card2);border:1px solid var(--line);border-radius:30px;transition:.2s}
.sw span:after{content:"";position:absolute;width:22px;height:22px;left:3px;top:3px;background:var(--dim);border-radius:50%;transition:.2s}
.sw input:checked+span{background:var(--acc)}.sw input:checked+span:after{left:25px;background:#06121b}
.set{padding:10px 0;border-top:1px solid var(--line)}.set:first-child{border-top:0}
.k{font-weight:600;font-size:14px}.set .h{font-size:12px;color:var(--dim);margin:2px 0 6px}
details summary{list-style:none;cursor:pointer}details summary::-webkit-details-marker{display:none}
.shead{display:flex;align-items:center;justify-content:space-between;gap:8px}
.sbtn{display:flex;gap:6px;transition:opacity .2s}.sbtn.off{opacity:0;pointer-events:none}
.sbtn button{padding:7px 12px;border-radius:12px;font-size:13px}
.set{position:relative;transition:background .3s}
.set.chg{background:linear-gradient(90deg,rgba(143,211,255,.13),transparent 70%);border-radius:12px;padding-left:12px;margin:0 -4px;animation:pop .45s ease}
.set.chg:before{content:"";position:absolute;left:0;top:10px;bottom:10px;width:3px;border-radius:3px;background:var(--acc);box-shadow:0 0 8px var(--acc)}
.was{font-size:11px;color:var(--dim);text-decoration:line-through;margin-right:6px}
.newv{color:var(--acc);font-weight:700}
@keyframes pop{0%{transform:scale(.98)}60%{transform:scale(1.01)}100%{transform:scale(1)}}
input[type=time]{font:inherit;color:var(--text);background:var(--card2);border:1px solid var(--line);border-radius:12px;padding:6px 10px;color-scheme:dark}
#modal{position:fixed;inset:0;background:rgba(5,6,9,.8);display:flex;align-items:center;justify-content:center;z-index:11;backdrop-filter:blur(4px)}
#modal .card{width:min(320px,88vw);text-align:center;animation:pop .25s ease}
#modal p,#rename p{color:var(--dim);margin:6px 0 16px}
#rename{position:fixed;inset:0;background:rgba(5,6,9,.8);display:flex;align-items:center;justify-content:center;z-index:11;backdrop-filter:blur(4px)}
#rename .card{width:min(320px,88vw);text-align:center;animation:pop .25s ease}
#rename input{font:600 20px system-ui;text-align:center;width:100%;padding:12px;margin:0 0 6px;color:var(--text);background:var(--card2);border:1px solid var(--line);border-radius:14px;outline:none}
#rename input:focus{border-color:var(--acc)}
.hide{display:none!important}
#toast{position:fixed;left:50%;bottom:calc(20px + env(safe-area-inset-bottom));transform:translateX(-50%) translateY(80px);background:#262a33;border:1px solid var(--line);padding:10px 16px;border-radius:14px;transition:transform .25s,opacity .25s;opacity:0;font-size:14px;z-index:9}
#toast.show{transform:translateX(-50%) translateY(0);opacity:1}
#pin{position:fixed;inset:0;background:rgba(5,6,9,.92);display:flex;align-items:center;justify-content:center;z-index:10}
#pin .card{width:min(330px,90vw);text-align:center}
#pin input{font:600 28px system-ui;letter-spacing:10px;text-align:center;width:100%;padding:12px;margin:12px 0;color:var(--text);background:var(--card2);border:1px solid var(--line);border-radius:16px}
</style></head><body>

<div class="top">
  <div><h1><span id="name">deskbot</span> <button id="ren" aria-label="Rename" style="padding:2px 8px;font-size:14px;border-radius:10px;vertical-align:middle">&#9998;</button></h1><div class="sub"><span id="dot" class="dot"></span><span id="conn">connecting...</span></div></div>
  <div class="sub" id="clock">--:--</div>
</div>

<div class="grid">
  <div class="card wide">
    <div class="face" id="face"><div class="eye"></div><div class="eye"></div></div>
    <div class="row" style="justify-content:space-between">
      <div><div class="big-num" id="mood">-</div><div class="sub" id="expr">-</div><div class="sub hide" id="song" style="color:var(--acc)"></div></div>
      <div style="text-align:right"><div class="big-num" id="temp">-</div><div class="sub" id="wx">weather</div></div>
    </div>
    <div class="stat"><span>Energy</span><span id="ve"></span></div><div class="bar"><i id="be"></i></div>
    <div class="stat"><span>Social</span><span id="vs"></span></div><div class="bar"><i id="bs"></i></div>
    <div class="stat"><span>Fun</span><span id="vf"></span></div><div class="bar"><i id="bf"></i></div>
  </div>

  <div class="card wide">
    <h2>Quick</h2>
    <div class="row">
      <button class="big acc" data-c="act music">Music</button>
      <button class="big" data-c="act sky">Sky</button>
      <button class="big" data-c="tap">Pet</button>
      <button class="big" data-c="hi">Hi</button>
    </div>
    <div class="row" style="margin-top:8px">
      <button class="big" data-c="act nap">Nap</button>
      <button class="big" data-c="act bed">Bedtime</button>
      <button class="big" data-c="sleep">Sleep</button>
      <button class="big" data-c="wake">Wake</button>
    </div>
    <div class="row" style="margin-top:8px">
      <button class="big" data-c="clock">Clock</button>
      <button class="big" data-c="act stop">Stop act</button>
      <button class="big" data-c="face">Face</button>
    </div>
  </div>

  <div class="card wide">
    <h2>Message</h2>
    <textarea id="msg" maxlength="80" placeholder="Shows on the bot's screen"></textarea>
    <div class="row" style="justify-content:space-between;margin:6px 2px">
      <span class="note" id="mnote"></span><span class="count" id="mcount">0/80</span>
    </div>
    <div class="row">
      <div class="chips" id="mdur">
        <span class="chip" data-s="10">10 s</span><span class="chip sel" data-s="30">30 s</span><span class="chip" data-s="0">Until tap</span>
      </div>
      <button class="acc" id="msend" style="margin-left:auto">Send</button>
    </div>
  </div>

  <div class="card wide">
    <h2>Mood</h2>
    <div class="chips" id="moods"></div>
  </div>

  <div class="card wide">
    <h2>Expressions</h2>
    <div class="chips scroll" id="exprs"></div>
  </div>

  <div class="card wide">
    <h2>Games</h2>
    <div class="row">
      <button class="big" data-c="snake">Snake</button>
      <button class="big" data-c="bricks">Bricks</button>
      <button class="big" data-c="face">End</button>
    </div>
    <div class="row" style="justify-content:space-between;margin-top:12px">
      <div><div class="k">Take control</div><div class="sub" id="gscore">No game running</div></div>
      <label class="sw"><input type="checkbox" id="gctl"><span></span></label>
    </div>
    <div id="spad" class="pad hide">
      <span></span><button data-d="3">&#9650;</button><span></span>
      <button data-d="2">&#9664;</button><span></span><button data-d="0">&#9654;</button>
      <span></span><button data-d="1">&#9660;</button><span></span>
    </div>
    <div id="bpad" class="hide" style="margin-top:14px"><input type="range" id="paddle" min="10" max="118" value="64"></div>
    <div class="sub" id="gbest" style="margin-top:10px"></div>
  </div>

  <div class="card">
    <h2>Focus</h2>
    <div class="big-num" id="fleft">--</div>
    <div class="sub" id="fsub">today: -</div>
    <div class="row" style="margin-top:10px"><button class="big" data-c="focus">Start</button></div>
  </div>
  <div class="card">
    <h2>Timer</h2>
    <div class="chips">
      <span class="chip" data-c="timer 1">1</span><span class="chip" data-c="timer 5">5</span>
      <span class="chip" data-c="timer 10">10</span><span class="chip" data-c="timer 25">25</span>
    </div>
    <div class="sub" style="margin-top:8px">minutes</div>
    <div class="row" style="margin-top:8px"><button class="big" data-c="face">Stop</button></div>
  </div>

  <div class="card wide">
    <div class="shead">
      <h2 style="margin:0;cursor:pointer" id="stog">Settings &#9662;</h2>
      <div class="sbtn off" id="sbtn"><button id="scancel">Cancel</button><button class="acc" id="ssave">Save</button></div>
    </div>
    <div id="sbody" class="hide">
      <div id="sets" style="margin-top:10px"></div>
      <button id="sreset" style="width:100%;margin-top:12px;color:var(--bad)">Reset to defaults</button>
    </div>
  </div>

  <div class="card wide sub" id="about">-</div>
</div>

<div id="pin" class="hide"><div class="card">
  <h2>Enter PIN</h2><div class="sub">Open Menu &rsaquo; Phone on the bot to see it</div>
  <input id="pinv" inputmode="numeric" maxlength="4" autocomplete="off">
  <button class="acc" id="pingo" style="width:100%">Connect</button>
</div></div>
<div id="modal" class="hide"><div class="card">
  <h2 id="mtitle">Reset settings?</h2>
  <p id="mtext">Every setting goes back to its original value.</p>
  <div class="row"><button class="big" id="mno">Cancel</button><button class="big acc" id="myes" style="background:var(--bad)">Reset</button></div>
</div></div>
<div id="rename" class="hide"><div class="card">
  <h2>Rename your bot</h2>
  <p>Shown on this page. Kept on the bot even after updates.</p>
  <input id="rnv" maxlength="24" autocomplete="off">
  <div class="count" id="rnc" style="text-align:right;margin-bottom:12px">0/24</div>
  <div class="row"><button class="big" id="rnno">Cancel</button><button class="big acc" id="rnyes">Save</button></div>
</div></div>
<div id="toast"></div>

<script>
const $=s=>document.querySelector(s),$$=s=>document.querySelectorAll(s);
const q=new URLSearchParams(location.search);
let K=q.get('k')||localStorage.getItem('k')||'';
if(q.get('k')){localStorage.setItem('k',K);history.replaceState(null,'','/');}
let info=null,st=null,dur=30,busy=false;
const buzz=()=>navigator.vibrate&&navigator.vibrate(8);
function toast(t){const e=$('#toast');e.textContent=t;e.classList.add('show');clearTimeout(e._t);e._t=setTimeout(()=>e.classList.remove('show'),1400);}
async function api(path,params){
  const opt=params?{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams(params)}:{};
  const r=await fetch(path+'?k='+encodeURIComponent(K),opt);
  if(r.status===401){$('#pin').classList.remove('hide');throw new Error('pin');}
  if(!r.ok)throw new Error(r.status);
  return r.json();
}
async function cmd(c){buzz();try{await api('/api/cmd',{c});toast(c);setTimeout(poll,300);}catch(e){if(e.message!=='pin')toast('Not sent');}}
document.addEventListener('click',e=>{const b=e.target.closest('[data-c]');if(b)cmd(b.dataset.c);});

$('#pingo').onclick=()=>{K=$('#pinv').value.trim();localStorage.setItem('k',K);$('#pin').classList.add('hide');start();};

// ---- message ----
const MAP={'\u2018':"'",'\u2019':"'",'\u201c':'"','\u201d':'"','\u2013':'-','\u2014':'-','\u2026':'...'};
$('#msg').addEventListener('input',e=>{
  let v=e.target.value,c=v.replace(/[\u2018\u2019\u201c\u201d\u2013\u2014\u2026]/g,m=>MAP[m]),clean=c.replace(/[^\x20-\x7e\n]/g,'');
  $('#mnote').textContent=clean!==c?'Emoji and special letters can\'t show on the bot':'';
  if(clean!==v)e.target.value=clean;
  const n=e.target.value.length,m=info?info.max:80;$('#mcount').textContent=n+'/'+m;$('#mcount').classList.toggle('full',n>=m);
});
$('#mdur').onclick=e=>{const c=e.target.closest('.chip');if(!c)return;$$('#mdur .chip').forEach(x=>x.classList.remove('sel'));c.classList.add('sel');dur=+c.dataset.s;};
$('#msend').onclick=async()=>{const t=$('#msg').value.replace(/\s+/g,' ').trim();if(!t)return;buzz();
  try{await api('/api/msg',{t,s:dur});toast('Sent to the bot');$('#msg').value='';$('#mcount').textContent='0/'+(info?info.max:80);}catch(e){if(e.message!=='pin')toast('Not sent');}};

// ---- games ----
$('#gctl').onchange=async e=>{buzz();try{await api('/api/game',{c:e.target.checked?1:0});poll();}catch(_){e.target.checked=!e.target.checked;}};
$$('#spad button').forEach(b=>b.addEventListener('pointerdown',ev=>{ev.preventDefault();buzz();api('/api/game',{d:b.dataset.d}).catch(()=>{});}));
let sx=0,sy=0;const sp=$('#spad');
sp.addEventListener('touchstart',e=>{sx=e.touches[0].clientX;sy=e.touches[0].clientY;},{passive:true});
sp.addEventListener('touchend',e=>{const dx=e.changedTouches[0].clientX-sx,dy=e.changedTouches[0].clientY-sy;
  if(Math.max(Math.abs(dx),Math.abs(dy))<30)return;const d=Math.abs(dx)>Math.abs(dy)?(dx>0?0:2):(dy>0?1:3);api('/api/game',{d}).catch(()=>{});});
let lastP=0,pT=null;
$('#paddle').addEventListener('input',e=>{const v=e.target.value,now=Date.now();clearTimeout(pT);
  const send=()=>{lastP=Date.now();api('/api/game',{p:v}).catch(()=>{});};
  if(now-lastP>60)send();else pT=setTimeout(send,60);});

// ---- build from /api/info ----
function buildInfo(){
  $('#name').textContent=info.name;document.title=info.name;
  $('#moods').innerHTML=info.moods.map(m=>`<span class="chip" data-m="${m}" data-c="mood ${m}">${m}</span>`).join('');
  $('#exprs').innerHTML=info.exprs.map(x=>`<span class="chip" data-c="expr ${x} 4">${x}</span>`).join('');
  buildSettings();
}

// ---- settings: changes wait for Save; changed rows are marked ----
let pend={};
const hm2t=v=>String(v/100|0).padStart(2,'0')+':'+String(v%100).padStart(2,'0');
const t2hm=t=>{const[h,m]=t.split(':');return(+h)*100+(+m);};
function buildSettings(){
  $('#sets').innerHTML=info.settings.map(s=>{
    const tog=s.hi-s.lo===1,tim=s.k.endsWith('_time');
    let ctl=tog?`<label class="sw"><input type="checkbox" data-k="${s.k}" ${s.v?'checked':''}><span></span></label>`
      :tim?`<input type="time" data-k="${s.k}" value="${hm2t(s.v)}">`:`<span class="sub" id="v_${s.k}">${s.v}</span>`;
    return `<div class="set" id="r_${s.k}"><div class="row" style="justify-content:space-between"><span class="k">${s.k}</span>${ctl}</div>`+
      `<div class="h">${s.h}</div>`+(tog||tim?'':`<input type="range" data-k="${s.k}" min="${s.lo}" max="${s.hi}" value="${s.v}">`)+`</div>`;}).join('');
  $$('#sets input').forEach(i=>{
    const k=i.dataset.k,orig=info.settings.find(x=>x.k===k).v;
    const val=()=>i.type==='checkbox'?(i.checked?1:0):i.type==='time'?t2hm(i.value):+i.value;
    i.oninput=i.onchange=()=>{const v=val();
      if(v===orig)delete pend[k];else pend[k]=v;
      const r=$('#r_'+k),was=r.classList.contains('chg');r.classList.toggle('chg',k in pend);
      if(!was&&k in pend){r.style.animation='none';r.offsetHeight;r.style.animation='';buzz();}
      const lab=$('#v_'+k);if(lab)lab.innerHTML=k in pend?`<span class="was">${orig}</span><span class="newv">${v}</span>`:orig;
      markPend();};
  });
  pend={};markPend();
}
function markPend(){const n=Object.keys(pend).length;$('#sbtn').classList.toggle('off',!n);$('#ssave').textContent=n?`Save (${n})`:'Save';}
$('#stog').onclick=()=>$('#sbody').classList.toggle('hide');
$('#scancel').onclick=()=>{buildSettings();toast('Changes cancelled');};
$('#ssave').onclick=async()=>{const ks=Object.keys(pend);if(!ks.length)return;
  try{for(const k of ks)await api('/api/cmd',{c:`set ${k} ${pend[k]}`});
    toast(`Saved ${ks.length} change${ks.length>1?'s':''}`);info=await api('/api/info');buildSettings();}
  catch(e){toast('Not saved');}};
$('#sreset').onclick=()=>$('#modal').classList.remove('hide');
// ---- rename ----
$('#ren').onclick=()=>{$('#rnv').value=info?info.name:'';$('#rnc').textContent=$('#rnv').value.length+'/24';$('#rename').classList.remove('hide');$('#rnv').focus();};
$('#rnv').oninput=e=>{e.target.value=e.target.value.replace(/[^\x20-\x7e]/g,'');$('#rnc').textContent=e.target.value.length+'/24';};
$('#rnno').onclick=()=>$('#rename').classList.add('hide');
$('#rnyes').onclick=async()=>{const n=$('#rnv').value.trim();if(!n)return;
  try{await api('/api/cmd',{c:'name '+n});$('#rename').classList.add('hide');info=await api('/api/info');buildInfo();toast('Renamed');}
  catch(e){toast('Not saved');}};
$('#mno').onclick=()=>$('#modal').classList.add('hide');
$('#myes').onclick=async()=>{$('#modal').classList.add('hide');
  try{await api('/api/cmd',{c:'config reset'});info=await api('/api/info');buildSettings();toast('Settings back to defaults');}
  catch(e){toast('Not reset');}};

// ---- live state ----
function fmt(s){s=Math.max(0,s|0);return String(s/60|0).padStart(2,'0')+':'+String(s%60).padStart(2,'0');}
function show(){
  const s=st;
  $('#dot').className='dot on';$('#conn').textContent='connected';
  $('#clock').textContent=s.time;
  $('#mood').textContent=s.asleep?'asleep':s.mood;
  $('#expr').textContent=s.act!=='none'?'playing: '+s.act:(s.mode!=='face'?s.mode:s.expr);
  $('#face').className='face '+(s.asleep?'asleep':s.mood);
  const m=s.music||{};$('#song').classList.toggle('hide',!(m.on||m.err));$('#song').textContent=m.err?'Spotify: '+m.err:(m.on?'\u266a '+(m.t||'')+(m.a?' \u2014 '+m.a:'')+' \u00b7 on Spotify':'');
  $('#temp').textContent=s.weather.ok?s.weather.t+'\u00b0':'-';$('#wx').textContent=s.weather.ok?s.weather.k:'no weather';
  for(const[k,id]of[['energy','e'],['social','s'],['fun','f']]){$('#b'+id).style.width=s[k]+'%';$('#v'+id).textContent=s[k];}
  $$('#moods .chip').forEach(c=>c.classList.toggle('sel',c.dataset.m===s.mood));
  const g=s.game;$('#gctl').checked=g.manual;$('#gctl').disabled=!g.on;
  $('#gscore').textContent=g.on?`${g.type} \u00b7 score ${g.score}${g.manual?' \u00b7 you':' \u00b7 bot playing'}`:'No game running';
  $('#spad').classList.toggle('hide',!(g.on&&g.manual&&g.type==='snake'));
  $('#bpad').classList.toggle('hide',!(g.on&&g.manual&&g.type==='bricks'));
  $('#gbest').textContent=`Best \u2014 Snake: bot ${g.botSnake}, you ${g.youSnake} \u00b7 Bricks: bot ${g.botBricks}, you ${g.youBricks}`;
  const f=s.focus;$('#fleft').textContent=f.running?fmt(f.left):'--';
  $('#fsub').textContent=(f.running?(s.mode==='focus'?(f.brk?'break':'focus'):'timer')+' \u00b7 ':'')+'today: '+f.today;
  $('#about').textContent=`${s.name} \u00b7 v${s.ver} \u00b7 ${location.host} \u00b7 Wi-Fi ${s.rssi} dBm \u00b7 up ${Math.round(s.up/60)} min \u00b7 ${s.days} days together`;
}
async function poll(){if(busy||document.hidden)return;busy=true;
  try{st=await api('/api/state');show();}
  catch(e){if(e.message!=='pin'){$('#dot').className='dot off';$('#conn').textContent='not reachable \u2014 same Wi-Fi?';}}
  busy=false;}
async function start(){try{info=await api('/api/info');buildInfo();}catch(e){return;}poll();}
setInterval(poll,1500);document.addEventListener('visibilitychange',poll);
start();
</script>
</body></html>)HTML";
