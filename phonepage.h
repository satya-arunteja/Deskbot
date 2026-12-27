// phonepage.h - the phone page, served by the bot itself (phone.cpp).
// Plain HTML/CSS/JS, no internet needed. Edit freely: it is just a web page in a string.
// Kept only on the phone (localStorage): PIN, notes, quick/recent messages, look, live on/off.
#pragma once
const char PHONE_PAGE[] PROGMEM = R"HTML(<!doctype html>
<html lang="en"><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#0c0d11">
<meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-capable" content="yes">
<title>deskbot</title>
<link rel="manifest" href="/manifest.json"><link rel="apple-touch-icon" href="/icon.png"><link rel="icon" href="/icon.png">
<script>try{document.documentElement.dataset.look=localStorage.getItem('look')||'cards'}catch(e){}</script>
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

/* live screen */
.scrw{position:relative;margin-bottom:12px}
#scr{display:block;width:100%;aspect-ratio:2/1;image-rendering:pixelated;image-rendering:crisp-edges;background:#000;border-radius:14px;border:1px solid var(--line)}
#scr.dark{opacity:.25}#scr.dark+.scrtag{display:block}
.scrtag{display:none;position:absolute;left:50%;top:50%;transform:translate(-50%,-50%);font-size:11px;color:var(--dim);background:rgba(0,0,0,.55);padding:2px 7px;border-radius:8px}
.tools{display:flex;gap:8px;margin:-2px 0 12px}
.tools button{flex:1;padding:8px;font-size:14px;border-radius:12px}
.chip.on{border-color:var(--ok);color:var(--ok)}
/* now doing */
#now{margin:0 0 12px;padding:10px 12px;background:var(--card2);border:1px solid var(--line);border-radius:14px}
#now .bar{margin-top:7px}#now .bar i{transition:width 1.5s linear}
#now.endless .bar i{width:35%!important;animation:slide 1.6s ease-in-out infinite alternate}
@keyframes slide{from{margin-left:0}to{margin-left:65%}}
.hold{position:relative}.hold small{position:absolute;left:0;right:0;bottom:3px;font-size:9px;line-height:1;color:var(--dim);white-space:nowrap}
.acc .hold small,.acc small{color:#06121b}
/* sheets */
.sheet{position:fixed;inset:0;background:rgba(5,6,9,.75);display:flex;align-items:flex-end;justify-content:center;z-index:12;backdrop-filter:blur(3px)}
.sheet .card{width:min(520px,100vw);border-radius:22px 22px 0 0;padding:16px 16px calc(18px + env(safe-area-inset-bottom));animation:up .22s ease}
@keyframes up{from{transform:translateY(40px);opacity:.4}to{transform:none;opacity:1}}
.sheet textarea{height:70px}
.meta{font-size:12px;color:var(--dim);margin:4px 0 10px}
/* notes */
.nt{display:flex;gap:10px;padding:10px 0;border-top:1px solid var(--line);align-items:flex-start}.nt:first-child{border-top:0}
.nt canvas{width:96px;height:48px;image-rendering:pixelated;background:#000;border-radius:8px;flex:none}
.nt .x{margin-left:auto;padding:4px 9px;font-size:13px;border-radius:10px}
.nt .tx{font-size:14px}.nt .mt{font-size:11px;color:var(--dim)}
/* messages */
.mchips{display:flex;flex-wrap:wrap;gap:6px;margin-top:8px}
.mchips .chip{font-size:13px;padding:6px 10px;max-width:100%;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.mchips .chip b{margin-left:6px;color:var(--dim);font-weight:400}
.lbl{font-size:11px;color:var(--dim);margin-top:10px;text-transform:uppercase;letter-spacing:.6px}
/* day timeline */
.tl{position:relative;height:66px;margin:10px 4px 4px;touch-action:none;user-select:none}
.lane{position:absolute;left:0;right:0;height:9px;border-radius:5px;background:var(--card2)}
.seg{position:absolute;top:0;bottom:0;border-radius:5px;opacity:.55}
.lane.sel .seg{opacity:1}
.hd{position:absolute;width:22px;height:22px;margin:-7px 0 0 -11px;border-radius:50%;background:var(--text);border:3px solid var(--bg);box-shadow:0 0 0 2px var(--acc)}
.mark{position:absolute;top:-4px;bottom:10px;width:2px;margin-left:-1px;border-radius:2px}
.ticks{position:absolute;left:0;right:0;bottom:-4px;height:12px;font-size:10px;color:var(--dim)}
.ticks span{position:absolute;transform:translateX(-50%)}
.rd{font-size:14px;margin-top:10px;min-height:20px}.rd b{color:var(--acc)}
/* weather */
.wxnow{display:flex;align-items:center;gap:12px;margin-top:8px}
.wxnow .ic{font-size:40px;line-height:1}
.wxnow .tp{font-size:34px;font-weight:700;line-height:1}
.wxgrid{display:grid;grid-template-columns:1fr 1fr 1fr;gap:6px;margin-top:12px}
.wxgrid div{background:var(--card2);border:1px solid var(--line);border-radius:12px;padding:8px;text-align:center;font-size:13px}
.wxgrid b{display:block;font-size:16px;margin-top:2px}
.wxsoon{margin-top:10px;padding:9px 12px;border-radius:12px;background:rgba(122,170,255,.15);border:1px solid rgba(122,170,255,.4);font-size:14px}
.wxh{display:flex;gap:6px;overflow-x:auto;margin-top:12px;padding-bottom:4px;scrollbar-width:none}
.wxh div{flex:none;width:52px;text-align:center;background:var(--card2);border:1px solid var(--line);border-radius:12px;padding:7px 0;font-size:12px;color:var(--dim)}
.wxh div span{display:block;font-size:20px;margin:3px 0}.wxh div b{display:block;color:var(--text);font-size:14px}
.wxh div i{display:block;font-style:normal;color:#7aaaff;font-size:11px;min-height:13px}
/* your day */
.rbars{display:flex;align-items:flex-end;gap:2px;height:64px;margin:12px 0 2px;position:relative}
.rbars i{flex:1;background:var(--acc);border-radius:3px 3px 0 0;min-height:2px;opacity:.85}
.rbars i.now{background:var(--acc2);opacity:1}
.rmk{position:absolute;top:-6px;bottom:0;width:2px;margin-left:-1px;border-radius:2px}
.rmk b{position:absolute;top:-12px;left:4px;font-size:10px;font-weight:600;white-space:nowrap}
.rlines div{margin-top:6px;font-size:14px}.rlines b{color:var(--acc)}
/* looks */
html[data-look=pill]{--r:28px;--acc:#ffd37a;--acc2:#9fe6c5;--card:#16181d;--card2:#22252d}
html[data-look=pill] .card{border:0}
html[data-look=pill] button,html[data-look=pill] .chip{border-radius:999px}
html[data-look=pill] button.big{border-radius:999px;padding:15px 8px}
html[data-look=pill] #scr{border-radius:24px}
html[data-look=calm]{--bg:#111316;--card:#111316;--card2:#191c21;--line:#24282f;--acc:#b8c8d8;--acc2:#d6c9b4;--dim:#7c828d}
html[data-look=calm] .grid{gap:0}
html[data-look=calm] .card{border:0;border-bottom:1px solid var(--line);border-radius:0;padding:18px 4px}
html[data-look=calm] h2{text-transform:none;letter-spacing:0;font-size:16px;color:var(--text);font-weight:600}
html[data-look=calm] button,html[data-look=calm] .chip{background:transparent}
html[data-look=calm] button.acc{background:var(--acc)}
html[data-look=calm] .chip.sel{background:var(--acc2)}
html[data-look=glass]{--card:rgba(255,255,255,.07);--card2:rgba(255,255,255,.08);--line:rgba(255,255,255,.13);--acc:#9be4ff;--acc2:#d0b3ff}
html[data-look=glass] body{background:radial-gradient(120% 60% at 0% 0%,#2a1d55 0%,transparent 60%),radial-gradient(120% 70% at 100% 40%,#0f3a52 0%,transparent 60%),radial-gradient(100% 60% at 30% 100%,#3a1838 0%,transparent 60%),#0a0b10;background-attachment:fixed}
html[data-look=glass] .card{-webkit-backdrop-filter:blur(18px) saturate(140%);backdrop-filter:blur(18px) saturate(140%)}
html[data-look=glass] .sheet .card,html[data-look=glass] #modal .card,html[data-look=glass] #rename .card{background:#1a1c26}
</style></head><body>

<div class="top">
  <div><h1><span id="name">deskbot</span> <button id="ren" aria-label="Rename" style="padding:2px 8px;font-size:14px;border-radius:10px;vertical-align:middle">&#9998;</button></h1><div class="sub"><span id="dot" class="dot"></span><span id="conn">connecting...</span></div></div>
  <div class="sub" id="clock">--:--</div>
</div>

<div class="grid">
  <div class="card wide">
    <div class="scrw" id="scrw"><canvas id="scr" width="128" height="64"></canvas><span class="scrtag" id="scrtag">live</span></div>
    <div class="face hide" id="face"><div class="eye"></div><div class="eye"></div></div>
    <div class="tools"><button id="livebtn" class="chip on">&#9679; Live screen</button><button id="notebtn">&#9998; Note this</button></div>
    <div class="row" style="justify-content:space-between">
      <div><div class="big-num" id="mood">-</div><div class="sub" id="expr">-</div><div class="sub hide" id="song" style="color:var(--acc)"></div></div>
      <div style="text-align:right"><div class="big-num" id="temp">-</div><div class="sub" id="wx">weather</div></div>
    </div>
    <div class="stat"><span>Energy</span><span id="ve"></span></div><div class="bar"><i id="be"></i></div>
    <div class="stat"><span>Social</span><span id="vs"></span></div><div class="bar"><i id="bs"></i></div>
    <div class="stat"><span>Fun</span><span id="vf"></span></div><div class="bar"><i id="bf"></i></div>
  </div>

  <div class="card wide hide" id="wxcard">
    <div class="shead"><h2 style="margin:0">Weather</h2><button id="wxshow" style="padding:6px 12px;font-size:13px;border-radius:10px">Show on the bot</button></div>
    <div class="wxnow"><span class="ic" id="wxic">-</span><div><div class="tp" id="wxt">-</div><div class="sub" id="wxd">-</div></div></div>
    <div class="wxsoon hide" id="wxsoon"></div>
    <div class="wxgrid" id="wxg"></div>
    <div class="wxh" id="wxh"></div>
  </div>

  <div class="card wide">
    <h2>Quick</h2>
    <div id="now" class="hide"><div class="row" style="justify-content:space-between"><span><span class="sub">Now:</span> <b id="nowt">-</b></span><button data-c="act stop" style="padding:5px 11px;font-size:13px;border-radius:10px">Stop</button></div><div class="bar"><i id="nowb"></i></div></div>
    <div class="row">
      <button class="big acc" data-c="act music">Music</button>
      <button class="big hold" id="skybtn">Sky<small>hold for more</small></button>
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
      <button class="big" data-c="cat" id="catbtn">Cat</button>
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
      <button id="mstar" style="margin-left:auto;padding:10px 13px" title="Keep as a quick message" aria-label="Keep as a quick message">&#9734;</button>
      <button class="acc" id="msend">Send</button>
    </div>
    <div class="lbl hide" id="plbl">Quick messages</div><div class="mchips" id="presets"></div>
    <div class="lbl hide" id="rlbl">Recent</div><div class="mchips" id="recent"></div>
  </div>

  <div class="card wide">
    <h2>You</h2>
    <div class="chips" id="you">
      <span class="chip" data-u="none">normal</span><span class="chip" data-u="busy">busy</span><span class="chip" data-u="tired">tired</span><span class="chip" data-u="happy">happy</span><span class="chip" data-u="low">low</span>
    </div>
    <div class="sub" id="youh" style="margin-top:8px">How you feel changes how the bot behaves. Lasts 4 h.</div>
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
      <h2 style="margin:0">Day</h2>
      <div class="sbtn off" id="dbtn"><button id="dcancel">Cancel</button><button class="acc" id="dsave">Save</button></div>
    </div>
    <div class="chips" id="dwin" style="margin-top:10px"></div>
    <div class="tl" id="tl"></div>
    <div class="rd" id="drd">Pick one above, then drag its dots.</div>
  </div>

  <div class="card wide" id="rcard">
    <div class="shead">
      <h2 style="margin:0">Your day</h2>
      <div class="chips" id="rkind"><span class="chip" data-k="0">weekdays</span><span class="chip" data-k="1">weekends</span></div>
    </div>
    <div class="rbars" id="rbars"></div>
    <div class="ticks" style="position:relative;height:14px;bottom:0"><span style="left:0%">0</span><span style="left:25%">6</span><span style="left:50%">12</span><span style="left:75%">18</span><span style="left:100%">24</span></div>
    <div class="rlines" id="rlines"></div>
    <div class="sub" style="margin-top:10px">Learned from when you touch the bot or use this page. Stays on the bot. Switches: Settings &rsaquo; learn, bed_auto, learn_doze, wk_sat.</div>
    <div class="row" style="margin-top:10px"><button class="big" id="rforget" style="color:var(--bad)">Forget what it learned</button></div>
  </div>

  <div class="card wide">
    <div class="shead">
      <h2 style="margin:0;cursor:pointer" id="ntog">Notes &#9662;</h2>
      <span class="sub" id="ncount">0</span>
    </div>
    <div id="nbody" class="hide">
      <div class="sub" style="margin:8px 0">Kept only on this phone. Copy or download them to share.</div>
      <div id="nlist"></div>
      <div class="row" style="margin-top:10px"><button class="big" id="ncopy">Copy text</button><button class="big" id="ndl">Download</button><button class="big" id="nclr" style="color:var(--bad)">Clear</button></div>
    </div>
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

  <div class="card wide">
    <h2>Look</h2>
    <div class="chips" id="looks"><span class="chip" data-l="cards">Cards</span><span class="chip" data-l="pill">Pills</span><span class="chip" data-l="calm">Calm</span><span class="chip" data-l="glass">Glass</span></div>
    <div class="sub" style="margin-top:8px">Only changes this phone's page.</div>
  </div>

  <div class="card wide sub"><div id="about">-</div>
    <div style="margin-top:6px">Also at <b id="mdns">deskbot.local</b>. To keep it like an app: browser menu &rsaquo; <i>Add to Home screen</i>.</div></div>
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
<div id="skysheet" class="sheet hide"><div class="card">
  <h2>Sky</h2>
  <div class="chips" id="skyk"><span class="chip sel" data-k="">from the weather</span><span class="chip" data-k="clear">clear</span><span class="chip" data-k="cloudy">cloudy</span><span class="chip" data-k="rain">rain</span><span class="chip" data-k="storm">storm</span><span class="chip" data-k="fog">fog</span><span class="chip" data-k="hot">hot</span><span class="chip" data-k="night">night</span></div>
  <div class="row" style="margin-top:14px"><button class="big" id="skyno">Close</button></div>
</div></div>
<div id="notesheet" class="sheet hide"><div class="card">
  <h2>Note this</h2>
  <canvas id="nshot" width="128" height="64" style="width:100%;aspect-ratio:2/1;image-rendering:pixelated;background:#000;border-radius:12px"></canvas>
  <div class="meta" id="nmeta">-</div>
  <textarea id="ntext" maxlength="200" placeholder="What looks off? (optional)"></textarea>
  <div class="row" style="margin-top:10px"><button class="big" id="nno">Cancel</button><button class="big acc" id="nyes">Save note</button></div>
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
  try{await api('/api/msg',{t,s:dur});toast('Sent to the bot');rememberSent(t);$('#msg').value='';$('#mcount').textContent='0/'+(info?info.max:80);}catch(e){if(e.message!=='pin')toast('Not sent');}};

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
  if(info.cat)$('#catbtn').textContent=info.cat[0].toUpperCase()+info.cat.slice(1);
  $('#moods').innerHTML=info.moods.map(m=>`<span class="chip" data-m="${m}" data-c="mood ${m}">${m}</span>`).join('');
  $('#exprs').innerHTML=info.exprs.map(x=>`<span class="chip" data-c="expr ${x} 4">${x}</span>`).join('');
  buildSettings();
  drawDay();
  drawRoutine();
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
function markPend(){if(typeof drawDay==='function')setTimeout(drawDay);const n=Object.keys(pend).length;$('#sbtn').classList.toggle('off',!n);$('#ssave').textContent=n?`Save (${n})`:'Save';}
$('#stog').onclick=()=>$('#sbody').classList.toggle('hide');
$('#scancel').onclick=()=>{buildSettings();toast('Changes cancelled');};
$('#ssave').onclick=async()=>{const ks=Object.keys(pend);if(!ks.length)return;
  try{for(const k of ks)await api('/api/cmd',{c:`set ${k} ${pend[k]}`});
    toast(`Saved ${ks.length} change${ks.length>1?'s':''}`);info=await api('/api/info');buildSettings();}
  catch(e){toast('Not saved');}};
let modalYes=null;
$('#sreset').onclick=()=>{$('#mtitle').textContent='Reset settings?';$('#mtext').textContent='Every setting goes back to its original value.';$('#myes').textContent='Reset';modalYes=null;$('#modal').classList.remove('hide');};
// ---- rename ----
$('#ren').onclick=()=>{$('#rnv').value=info?info.name:'';$('#rnc').textContent=$('#rnv').value.length+'/24';$('#rename').classList.remove('hide');$('#rnv').focus();};
$('#rnv').oninput=e=>{e.target.value=e.target.value.replace(/[^\x20-\x7e]/g,'');$('#rnc').textContent=e.target.value.length+'/24';};
$('#rnno').onclick=()=>$('#rename').classList.add('hide');
$('#rnyes').onclick=async()=>{const n=$('#rnv').value.trim();if(!n)return;
  try{await api('/api/cmd',{c:'name '+n});$('#rename').classList.add('hide');info=await api('/api/info');buildInfo();toast('Renamed');}
  catch(e){toast('Not saved');}};
$('#mno').onclick=()=>$('#modal').classList.add('hide');
$('#myes').onclick=async()=>{$('#modal').classList.add('hide');
  if(modalYes){const f=modalYes;modalYes=null;f();return;}
  try{await api('/api/cmd',{c:'config reset'});info=await api('/api/info');buildSettings();toast('Settings back to defaults');}
  catch(e){toast('Not reset');}};


// ---- small storage helpers (this phone only) ----
const LS={get(k,d){try{const v=localStorage.getItem(k);return v===null?d:JSON.parse(v);}catch(e){return d;}},set(k,v){try{localStorage.setItem(k,JSON.stringify(v));}catch(e){toast('Phone storage is full');}}};
function copyText(t){
  if(navigator.clipboard&&window.isSecureContext)return navigator.clipboard.writeText(t).then(()=>toast('Copied'));
  const a=document.createElement('textarea');a.value=t;document.body.appendChild(a);a.select();
  let ok=false;try{ok=document.execCommand('copy');}catch(e){}a.remove();toast(ok?'Copied':'Copy did not work: use Download');}

// ---- live screen: the bot's real screen, 5 times a second ----
const scr=$('#scr');let live=LS.get('live',true),lastBuf=null,scrBusy=false,scrOk=true;
function drawBuf(cv,b){const c=cv.getContext('2d'),im=c.createImageData(128,64),d=im.data;
  for(let p=0;p<8;p++)for(let x=0;x<128;x++){const v=b[p*128+x];
    for(let bit=0;bit<8;bit++){const i=((p*8+bit)*128+x)*4,on=(v>>bit)&1;d[i]=on?233:0;d[i+1]=on?242:0;d[i+2]=on?255:0;d[i+3]=255;}}
  c.putImageData(im,0,0);}
function liveUi(){$('#livebtn').classList.toggle('on',live&&scrOk);$('#scrw').classList.toggle('hide',!(live&&scrOk));$('#face').classList.toggle('hide',live&&scrOk);}
async function pullScreen(){
  if(!live||!scrOk||scrBusy||document.hidden||!info)return;scrBusy=true;
  try{const r=await fetch('/api/screen?k='+encodeURIComponent(K),{cache:'no-store'});
    if(r.status===404){scrOk=false;liveUi();}
    else if(r.ok){const b=new Uint8Array(await r.arrayBuffer());
      if(b.length===1024){lastBuf=b;drawBuf(scr,b);const dark=r.headers.get('X-Dark')==='1';scr.classList.toggle('dark',dark);$('#scrtag').textContent=dark?'screen off':'live';}}
  }catch(e){}
  scrBusy=false;}
setInterval(pullScreen,200);
$('#livebtn').onclick=()=>{live=!live;LS.set('live',live);liveUi();buzz();};
liveUi();

// ---- note this: what's on the bot right now + your words, kept on this phone ----
const b64=b=>btoa(String.fromCharCode.apply(null,b)),unb64=t=>Uint8Array.from(atob(t),c=>c.charCodeAt(0));
let draft=null;
function nowMeta(){const s=st||{};return{expr:s.expr||'',act:s.act||'none',kind:s.actk||'',mood:s.mood||'',mode:s.mode||'',ver:s.ver||''};}
function metaText(n){return [n.mode!=='face'?n.mode:n.expr,n.act!=='none'?'act '+n.act+(n.kind?' ('+n.kind+')':''):'','mood '+n.mood,'v'+n.ver].filter(Boolean).join(' \u00b7 ');}
$('#notebtn').onclick=()=>{buzz();draft={t:Date.now(),...nowMeta(),img:lastBuf?b64(lastBuf):'',text:''};
  const c=$('#nshot');if(lastBuf)drawBuf(c,lastBuf);else c.getContext('2d').clearRect(0,0,128,64);
  $('#nmeta').textContent=new Date(draft.t).toLocaleTimeString()+' \u00b7 '+metaText(draft);
  $('#ntext').value='';$('#notesheet').classList.remove('hide');};
$('#nno').onclick=()=>$('#notesheet').classList.add('hide');
$('#nyes').onclick=()=>{draft.text=$('#ntext').value.trim();const n=LS.get('notes',[]);n.unshift(draft);LS.set('notes',n.slice(0,150));
  $('#notesheet').classList.add('hide');showNotes();toast('Note saved on this phone');};
function noteLine(n){const d=new Date(n.t);return d.toLocaleDateString()+' '+d.toLocaleTimeString()+' | '+metaText(n)+(n.text?' | '+n.text:'');}
function showNotes(){const n=LS.get('notes',[]);$('#ncount').textContent=n.length;
  $('#nlist').innerHTML=n.length?n.map((x,i)=>`<div class="nt"><canvas width="128" height="64" data-i="${i}"></canvas><div><div class="tx"></div><div class="mt"></div></div><button class="x" data-del="${i}">&#10005;</button></div>`).join(''):'<div class="sub">No notes yet. Tap "Note this" when something on the bot looks off.</div>';
  $$('#nlist .nt').forEach((el,i)=>{const x=n[i];el.querySelector('.tx').textContent=x.text||'(no words)';
    el.querySelector('.mt').textContent=new Date(x.t).toLocaleString()+' \u00b7 '+metaText(x);if(x.img)drawBuf(el.querySelector('canvas'),unb64(x.img));});}
$('#ntog').onclick=()=>$('#nbody').classList.toggle('hide');
$('#nlist').onclick=e=>{const b=e.target.closest('[data-del]');if(!b)return;const n=LS.get('notes',[]);n.splice(+b.dataset.del,1);LS.set('notes',n);showNotes();};
$('#ncopy').onclick=()=>{const n=LS.get('notes',[]);if(!n.length)return toast('No notes');copyText(n.slice().reverse().map(noteLine).join('\n'));};
$('#ndl').onclick=()=>{const n=LS.get('notes',[]);if(!n.length)return toast('No notes');
  const c=document.createElement('canvas');c.width=128;c.height=64;
  const esc=t=>t.replace(/[&<>]/g,m=>({'&':'&amp;','<':'&lt;','>':'&gt;'}[m]));
  const rows=n.slice().reverse().map(x=>{let img='';if(x.img){drawBuf(c,unb64(x.img));img=`<img src="${c.toDataURL()}">`;}
    return `<tr><td>${img}</td><td><b>${esc(x.text||'(no words)')}</b><br><small>${esc(new Date(x.t).toLocaleString()+' \u00b7 '+metaText(x))}</small></td></tr>`;}).join('');
  const html=`<!doctype html><meta charset="utf-8"><title>${esc(info?info.name:'deskbot')} notes</title><style>body{font:14px system-ui;background:#111;color:#eee;padding:16px}td{padding:8px;vertical-align:top;border-bottom:1px solid #333}img{width:256px;height:128px;image-rendering:pixelated;border-radius:6px}</style><h2>${esc(info?info.name:'deskbot')} notes (${n.length})</h2><table>${rows}</table>`;
  const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([html],{type:'text/html'}));a.download='deskbot-notes.html';document.body.appendChild(a);a.click();a.remove();};
$('#nclr').onclick=()=>{$('#mtitle').textContent='Clear all notes?';$('#mtext').textContent='They are only on this phone, so they are gone for good.';$('#myes').textContent='Clear';
  $('#modal').classList.remove('hide');modalYes=()=>{LS.set('notes',[]);showNotes();toast('Notes cleared');};};
showNotes();

// ---- sky: tap = from the weather, hold = choose ----
let skyT=null,skyHeld=false;const sb=$('#skybtn');
sb.addEventListener('pointerdown',()=>{skyHeld=false;skyT=setTimeout(()=>{skyHeld=true;buzz();$('#skysheet').classList.remove('hide');},500);});
sb.addEventListener('pointerup',()=>{clearTimeout(skyT);if(!skyHeld)cmd('act sky');});
sb.addEventListener('pointerleave',()=>clearTimeout(skyT));
sb.addEventListener('contextmenu',e=>e.preventDefault());
$('#skyk').onclick=e=>{const c=e.target.closest('.chip');if(!c)return;$('#skysheet').classList.add('hide');cmd(c.dataset.k?'act sky '+c.dataset.k:'act sky');};
$('#skyno').onclick=()=>$('#skysheet').classList.add('hide');
$$('.sheet').forEach(x=>x.addEventListener('click',e=>{if(e.target===x)x.classList.add('hide');}));

// ---- you ----
const YOUH={none:'Normal behaviour.',busy:'Fewer acts and idle moments; it won\'t look for you.',tired:'Calmer and fewer acts; it won\'t look for you.',happy:'More acts and more joyful moments.',low:'Gentler moments, no giggles or mischief; it won\'t look for you.'};
$('#you').onclick=e=>{const c=e.target.closest('.chip');if(c)cmd('you '+c.dataset.u);};

// ---- quick and recent messages (this phone only) ----
function showMsgs(){const p=LS.get('presets',[]),r=LS.get('recent',[]);
  const chip=(t,del)=>`<span class="chip" data-fill="${encodeURIComponent(t)}">${t.replace(/[&<]/g,m=>m==='&'?'&amp;':'&lt;')}${del?`<b data-pdel="${encodeURIComponent(t)}">&#10005;</b>`:''}</span>`;
  $('#presets').innerHTML=p.map(t=>chip(t,true)).join('');$('#plbl').classList.toggle('hide',!p.length);
  $('#recent').innerHTML=r.map(t=>chip(t,false)).join('');$('#rlbl').classList.toggle('hide',!r.length);}
function fill(t){const m=$('#msg');m.value=t;m.dispatchEvent(new Event('input'));m.focus();}
document.addEventListener('click',e=>{const d=e.target.closest('[data-pdel]');
  if(d){e.stopPropagation();LS.set('presets',LS.get('presets',[]).filter(x=>x!==decodeURIComponent(d.dataset.pdel)));showMsgs();return;}
  const f=e.target.closest('[data-fill]');if(f)fill(decodeURIComponent(f.dataset.fill));},true);
$('#mstar').onclick=()=>{const t=$('#msg').value.replace(/\s+/g,' ').trim();if(!t)return toast('Type a message first');
  const p=LS.get('presets',[]).filter(x=>x!==t);p.unshift(t);LS.set('presets',p.slice(0,8));showMsgs();toast('Kept as a quick message');};
function rememberSent(t){const r=LS.get('recent',[]).filter(x=>x!==t);r.unshift(t);LS.set('recent',r.slice(0,5));showMsgs();}
showMsgs();

// ---- day timeline: drag the dots; changes wait for Save like Settings ----
const WIN=[{id:'night',n:'Night',a:'night_on',b:'night_off',c:'#7d8cff'},{id:'quiet',n:'Quiet',a:'quiet_on',b:'quiet_off',c:'#9aa3b5'},
  {id:'nap',n:'Nap',a:'nap_on',b:'nap_off',c:'#7be0a6'},{id:'busy',n:'Busy',a:'busy_on',b:'busy_off',c:'#ffb27a'},{id:'bed',n:'Bedtime',a:'bed_time',c:'#c3a6ff'}];
let dsel=null,drag=null;
const sv=k=>{if(k in pend)return pend[k];const x=info&&info.settings.find(s=>s.k===k);return x?x.v:null;};
const hours=(w,k)=>k==='bed_time'?(sv(k)/100|0)+(sv(k)%100)/60:sv(k);
const hh=h=>String(Math.floor(h)%24).padStart(2,'0')+':'+String(Math.round((h%1)*60)).padStart(2,'0');
function setSet(k,v){const i=$(`#sets input[data-k="${k}"]`);if(!i)return;
  if(i.type==='time')i.value=hm2t(v);else if(i.type==='checkbox')i.checked=!!v;else i.value=v;i.dispatchEvent(new Event('input'));}
function drawDay(){
  if(!info)return;const have=WIN.filter(w=>sv(w.a)!==null);
  $('#dwin').innerHTML=have.map(w=>`<span class="chip${dsel===w.id?' sel':''}" data-w="${w.id}"><i style="display:inline-block;width:8px;height:8px;border-radius:50%;margin-right:6px;background:${w.c}"></i>${w.n}</span>`).join('');
  const lanes=have.filter(w=>w.b);let h='';
  lanes.forEach((w,i)=>{const a=hours(w,w.a),b=hours(w,w.b),top=i*12;
    const segs=a===b?[]:a<b?[[a,b]]:[[a,24],[0,b]];
    h+=`<div class="lane${dsel===w.id?' sel':''}" style="top:${top}px">`+segs.map(([x,y])=>`<div class="seg" style="left:${x/24*100}%;width:${(y-x)/24*100}%;background:${w.c}"></div>`).join('')+'</div>';
    if(dsel===w.id)h+=`<div class="hd" data-h="${w.a}" style="left:${a/24*100}%;top:${top+4}px"></div><div class="hd" data-h="${w.b}" style="left:${b/24*100}%;top:${top+4}px"></div>`;});
  const bw=WIN.find(w=>w.id==='bed');
  if(sv('bed_time')!==null){const x=hours(bw,'bed_time')/24*100;h+=`<div class="mark" style="left:${x}%;background:${bw.c}"></div>`;
    if(dsel==='bed')h+=`<div class="hd" data-h="bed_time" style="left:${x}%;top:${lanes.length*6}px"></div>`;}
  const d=new Date(),nx=(d.getHours()+d.getMinutes()/60)/24*100;h+=`<div class="mark" style="left:${nx}%;background:var(--bad);opacity:.8"></div>`;
  h+='<div class="ticks">'+[0,6,12,18,24].map(t=>`<span style="left:${t/24*100}%">${t}</span>`).join('')+'</div>';
  $('#tl').innerHTML=h;
  const w=WIN.find(x=>x.id===dsel);
  $('#drd').innerHTML=!w?'Pick one above, then drag its dots. <span style="color:var(--bad)">|</span> = now':
    w.b?`${w.n}: <b>${hh(hours(w,w.a))}</b> to <b>${hh(hours(w,w.b))}</b>`:`${w.n}: <b>${hh(hours(w,w.a))}</b> (in bed until night ends)`;
  const n=Object.keys(pend).length;$('#dbtn').classList.toggle('off',!n);$('#dsave').textContent=n?`Save (${n})`:'Save';}
$('#dwin').onclick=e=>{const c=e.target.closest('.chip');if(!c)return;dsel=dsel===c.dataset.w?null:c.dataset.w;buzz();drawDay();};
const tl=$('#tl');
tl.addEventListener('pointerdown',e=>{const hd=e.target.closest('.hd');if(!hd)return;drag=hd.dataset.h;tl.setPointerCapture(e.pointerId);e.preventDefault();});
tl.addEventListener('pointermove',e=>{if(!drag)return;const r=tl.getBoundingClientRect();let h=Math.min(24,Math.max(0,(e.clientX-r.left)/r.width*24));
  let v;if(drag==='bed_time'){const q=Math.round(h*4)/4%24;v=Math.floor(q)*100+Math.round((q%1)*60);}else v=Math.round(h)%24;
  if(v!==sv(drag)){setSet(drag,v);buzz();drawDay();}});
tl.addEventListener('pointerup',()=>{drag=null;});
$('#dsave').onclick=()=>$('#ssave').click();$('#dcancel').onclick=()=>$('#scancel').click();


// ---- your day: what the bot learned (from /api/info) ----
let rk=null;
const hhm=m=>m<0?'-':String(Math.floor(m/60)%24).padStart(2,'0')+':'+String(m%60).padStart(2,'0');
const hm4=v=>v<0?'-':String(Math.floor(v/100)).padStart(2,'0')+':'+String(v%100).padStart(2,'0');
function drawRoutine(){
  const r=info&&info.routine;if(!r){$('#rcard').classList.add('hide');return;}
  if(rk===null)rk=r.today;
  $$('#rkind .chip').forEach(c=>c.classList.toggle('sel',+c.dataset.k===rk));
  const h=r['h'+rk],hr=new Date().getHours();
  let b=h.map((v,i)=>`<i class="${i===hr&&rk===r.today?'now':''}" style="height:${Math.max(3,v)}%" title="${i}:00 ${v}%"></i>`).join('');
  const arr=r['arrive'+rk],bed=r['bed'+rk],used=rk===r.today?r.bedUsed:(bed>=0&&sv('bed_auto')?bed:r.bedSet);
  if(arr>=0)b+=`<div class="rmk" style="left:${arr/1440*100}%;background:var(--ok)"><b style="color:var(--ok)">in</b></div>`;
  const bm=Math.floor(used/100)*60+used%100;b+=`<div class="rmk" style="left:${bm/1440*100}%;background:#c3a6ff"><b style="color:#c3a6ff">bed</b></div>`;
  $('#rbars').innerHTML=b;
  const nA=r['arriveN'+rk],nL=r['lastN'+rk],needL=rk?3:5;
  const L=[];
  if(!r.days)L.push('Just started: nothing learned yet. Give it a few days.');
  else L.push(`Learning for <b>${r.days}</b> day${r.days>1?'s':''}. The bars show how often you're around each hour.`);
  L.push(arr>=0?`Usually here from <b>${hhm(arr)}</b> <span class="sub">(${nA} days)</span>`:`Arrival: needs 4 days <span class="sub">(has ${nA})</span>`);
  L.push(r['last'+rk]>=0&&nL>=needL?`Usually last around <b>${hhm(r['last'+rk])}</b> &rarr; bedtime <b>${hm4(bed)}</b> <span class="sub">(your setting ${hm4(r.bedSet)}, max &plusmn;90 min)</span>`
        :`Bedtime: needs ${needL} nights <span class="sub">(has ${nL})</span>, until then ${hm4(r.bedSet)}`);
  if(rk===r.today)L.push(`Tonight it goes to bed at <b>${hm4(r.bedUsed)}</b>${r.bedUsed!==r.bedSet?' (learned)':' (your setting)'}${r.doze?' &middot; dozing now (you\'re usually away)':''}`);
  $('#rlines').innerHTML=L.map(x=>`<div>${x}</div>`).join('');}
$('#rkind').onclick=e=>{const c=e.target.closest('.chip');if(!c)return;rk=+c.dataset.k;buzz();drawRoutine();};
$('#rforget').onclick=()=>{$('#mtitle').textContent='Forget your day?';$('#mtext').textContent='The bot starts learning your routine again from zero. Bedtime goes back to your setting.';$('#myes').textContent='Forget';
  $('#modal').classList.remove('hide');modalYes=async()=>{try{await api('/api/cmd',{c:'routine reset'});info=await api('/api/info');rk=null;drawRoutine();toast('Forgotten');}catch(e){}};};
setInterval(async()=>{if(document.hidden||!info||Object.keys(pend).length)return;try{const i=await api('/api/info');info.routine=i.routine;drawRoutine();}catch(e){}},120000);


// ---- weather card (from /api/state) ----
const WXE=['\u2600\ufe0f','\u2601\ufe0f','\ud83c\udf2b\ufe0f','\ud83c\udf27\ufe0f','\u26c8\ufe0f','\ud83c\udf28\ufe0f','\ud83d\udd25'],WXN='\ud83c\udf19',WXP='\u26c5';
let wxSig='';
function wxIcon(k,day){return k===0&&!day?WXN:(k===1&&day?WXP:WXE[k]||'');}
function showWeather(w){
  const c=$('#wxcard');if(!w||!w.ok||w.hi===undefined){c.classList.add('hide');return;}
  c.classList.remove('hide');
  const sig=JSON.stringify(w);if(sig===wxSig)return;wxSig=sig;
  const ks=['clear','cloudy','fog','rain','storm','snow','hot'],k=Math.max(0,ks.indexOf(w.k));
  $('#wxic').textContent=wxIcon(w.t>=35?6:k,w.day);$('#wxt').textContent=w.t+'\u00b0';
  $('#wxd').textContent=`${w.k} \u00b7 feels ${w.feels}\u00b0 \u00b7 humidity ${w.hum}%`;
  const sn=$('#wxsoon');
  if(w.soon>=0&&k!==3&&k!==4){sn.classList.remove('hide');sn.textContent=`\u2614 Rain likely ${w.soon===0?'within the hour':'around '+String((w.fh+w.soon)%24).padStart(2,'0')+':00'} (${w.h[w.soon][1]}%)`;}
  else sn.classList.add('hide');
  $('#wxg').innerHTML=`<div>High / low<b>${w.hi}\u00b0 / ${w.lo}\u00b0</b></div><div>Rain today<b>${w.rmax}%</b></div><div>Sun<b style="font-size:14px">\u2191 ${hhm(w.sr)}<br>\u2193 ${hhm(w.ss)}</b></div>`;
  $('#wxh').innerHTML=w.h.map((x,i)=>{const hr=(w.fh+i)%24,day=w.sr<0||(hr*60>=w.sr&&hr*60<w.ss);
    return `<div>${i?String(hr).padStart(2,'0')+':00':'now'}<span>${wxIcon(x[2],day)}</span><b>${x[0]}\u00b0</b><i>${x[1]>=20?x[1]+'%':''}</i></div>`;}).join('');}
$('#wxshow').onclick=()=>cmd('weather show');

// ---- look (this phone only) ----
function lookUi(){const l=document.documentElement.dataset.look||'cards';$$('#looks .chip').forEach(c=>c.classList.toggle('sel',c.dataset.l===l));
  const m=document.querySelector('meta[name=theme-color]');if(m)m.content=getComputedStyle(document.documentElement).getPropertyValue('--bg').trim()||'#0c0d11';}
$('#looks').onclick=e=>{const c=e.target.closest('.chip');if(!c)return;document.documentElement.dataset.look=c.dataset.l;try{localStorage.setItem('look',c.dataset.l);}catch(_){}lookUi();buzz();};
lookUi();
$('#mdns').textContent=location.hostname.endsWith('.local')?location.host:'deskbot.local';

// ---- live state ----
function fmt(s){s=Math.max(0,s|0);return String(s/60|0).padStart(2,'0')+':'+String(s%60).padStart(2,'0');}
function show(){
  const s=st;
  $('#dot').className='dot on';$('#conn').textContent='connected';
  $('#clock').textContent=s.time;
  $('#mood').textContent=s.asleep?'asleep':s.mood;
  $('#expr').textContent=s.act!=='none'?'playing: '+s.act:(s.mode!=='face'?s.mode:s.expr);
  const on=s.act&&s.act!=='none';$('#now').classList.toggle('hide',!on);
  if(on){const W={music:'Music',sky:'Sky',nap:'Nap',bed:'Bedtime',work:'Working',coffee:'Coffee',cat:(info&&info.cat?info.cat[0].toUpperCase()+info.cat.slice(1):'Cat')+' visiting'};$('#nowt').textContent=(W[s.act]||s.act)+(s.actk?' · '+s.actk:'');
    const p=s.actp===undefined?-1:s.actp;$('#now').classList.toggle('endless',p<0);if(p>=0)$('#nowb').style.width=p+'%';}
  if(s.you!==undefined){$$('#you .chip').forEach(c=>c.classList.toggle('sel',c.dataset.u===s.you));
    $('#youh').textContent=(YOUH[s.you]||'')+(s.you!=='none'?` · ${s.youm} min left`:' Pick one: it lasts 4 h.');}
  $('#face').className='face '+(s.asleep?'asleep':s.mood)+(live&&scrOk?' hide':'');
  const m=s.music||{};$('#song').classList.toggle('hide',!(m.on||m.err));$('#song').textContent=m.err?'Spotify: '+m.err:(m.on?'\u266a '+(m.t||'')+(m.a?' \u2014 '+m.a:'')+' \u00b7 on Spotify':'');
  showWeather(s.weather);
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
