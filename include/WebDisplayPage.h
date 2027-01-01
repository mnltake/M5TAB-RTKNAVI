#pragma once
namespace webdisplay {
static const char page[]=R"RTKNAVI(<!doctype html>
<html lang="ja" data-theme="day"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><title>RTK NAVI</title>
<style>
:root{color-scheme:light;--bg:#e6edf1;--panel:#fff;--line:#b9c9d4;--fg:#142c3c;--muted:#4b6273;--cyan:#006c91;--green:#08753a;--red:#c3242a;--active:#d4ebfb;--dial:#f5f8fa;--rim:#b9c9d4;--left:#075eaa;--right:#b92830;--float:#925400}
:root[data-theme="night"]{color-scheme:dark;--bg:#0c1117;--panel:#131c24;--line:#2b3c47;--fg:#c9d8de;--muted:#91a5b2;--cyan:#62bdd2;--green:#79bd87;--red:#f08b80;--active:#234453;--dial:#0a1118;--rim:#334855;--left:#78b2ed;--right:#ed8b81;--float:#e0b26c}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--fg);font-family:system-ui,sans-serif;font-variant-numeric:tabular-nums}
header{display:flex;align-items:center;gap:10px;flex-wrap:wrap;padding:8px 16px;border-bottom:1px solid var(--line);background:var(--panel)}
header strong{font-size:20px;letter-spacing:.025em}#fix{font-size:17px;font-weight:800;color:var(--green)}#fix[data-fix="FLOAT"]{color:var(--float)}#fix[data-fix="STALE"],#fix[data-fix="NO FIX"],#fix[data-fix="WAIT"]{color:var(--muted)}#link{margin-left:auto;font-size:13px;color:var(--green)}#link[data-offline="true"]{color:var(--red)}#clock{font-size:24px;font-weight:700}
nav{display:flex;gap:8px;padding:8px 14px}button{font:700 clamp(13px,1.8vw,19px) system-ui;color:var(--fg);border:1px solid var(--line);background:var(--panel);padding:9px 5px;border-radius:8px;cursor:pointer}nav button{flex:1}button.active{background:var(--active);border-color:var(--cyan);color:var(--cyan)}header button{font-size:13px;padding:8px 10px;white-space:nowrap}
main{padding:0 14px 12px;display:grid;grid-template-columns:minmax(0,2.6fr) minmax(230px,1fr);gap:10px}
.panel{background:var(--panel);border:1px solid var(--line);border-radius:10px;padding:12px;min-width:0}.gaugePanel{display:flex;flex-direction:column;min-height:0;padding:5px}.visual{display:flex;justify-content:center;align-items:center;min-height:0;min-width:0;flex:1}
#dial{display:block;width:100%;height:auto;max-height:68vh;object-fit:contain}#raster{image-rendering:pixelated;max-width:100%;max-height:68vh;width:100%;height:auto;object-fit:contain}
#mapEmpty{color:var(--muted);font-size:22px;text-align:center}aside{display:flex;flex-direction:column;gap:10px;min-width:0}.label{font-size:14px;color:var(--muted);font-weight:500}.big{font-size:clamp(26px,4.3vw,48px);font-weight:750;line-height:1.1}.value{font-size:clamp(17px,2.6vw,32px);font-weight:750}.cyan{color:var(--cyan)}.green{color:var(--green)}
#field{overflow-wrap:anywhere;color:var(--fg);font-size:18px;font-weight:650}.row{display:flex;justify-content:space-between;align-items:center;gap:8px;margin-top:6px}progress{width:100%;height:12px;accent-color:var(--green)}[hidden]{display:none!important}.legend{display:flex;gap:12px;flex-wrap:wrap;color:var(--muted);font-size:13px;margin:6px 10px}.dot{display:inline-block;width:10px;height:10px;border-radius:2px;margin-right:4px}
@media(orientation:landscape) and (min-width:640px){
 body{display:flex;flex-direction:column;height:100vh;height:100dvh;overflow:hidden}header,nav{flex:none}main{flex:1;min-height:0;grid-template-columns:minmax(0,2.6fr) minmax(220px,1fr)}
 .visual{overflow:hidden}#dial,#raster{width:100%;height:100%;max-height:none;max-width:100%;object-fit:contain}aside{min-height:0;overflow-y:auto;overscroll-behavior:contain}.panel{flex-shrink:0}.gaugePanel{min-height:0}
 .big{font-size:clamp(25px,5.2vh,42px)}.value{font-size:clamp(19px,4.3vh,32px)}.row{margin-top:4px}
 /* Guidance alone uses the entire viewport height, including the rows
    normally occupied by header/navigation. Keep every control on the right. */
 body[data-view="0"]{display:grid;grid-template-columns:minmax(0,1fr) clamp(220px,calc(100vw - 100vh - 10px),38vw);grid-template-columns:minmax(0,1fr) clamp(220px,calc(100vw - 100dvh - 10px),38vw);grid-template-rows:auto auto minmax(0,1fr);column-gap:6px;padding:2px 4px 2px 0}
 body[data-view="0"] main{display:contents}
 body[data-view="0"] header{grid-column:2;grid-row:1;padding:6px;border:1px solid var(--line);border-radius:8px;gap:6px;min-width:0}
 body[data-view="0"] nav{grid-column:2;grid-row:2;padding:5px 0;gap:4px;min-width:0}
 body[data-view="0"] nav button{font-size:clamp(11px,1.1vw,16px);min-width:0;padding:8px 2px;overflow-wrap:anywhere}
 body[data-view="0"] .gaugePanel{grid-column:1;grid-row:1/4;align-self:stretch;min-height:0;min-width:0;padding:0;border:0;background:transparent}
 body[data-view="0"] .visual{position:relative;min-width:0;min-height:0}
 body[data-view="0"] #dial{position:absolute;inset:0;width:100%;height:100%;max-height:none;object-fit:contain}
 body[data-view="0"] aside{grid-column:2;grid-row:3;min-height:0}
}
@media(orientation:portrait),(max-width:639px){main{grid-template-columns:1fr;padding:0 10px 10px}header,nav{padding:8px 10px}aside{display:grid;grid-template-columns:repeat(auto-fit,minmax(180px,1fr))}#dial,#raster{max-height:62vh}.panel{padding:10px}}
@media(orientation:landscape) and (max-height:550px){header{padding:5px 10px;gap:7px}header strong{font-size:16px}#clock{font-size:20px}header button{padding:5px 8px}nav{padding:5px 10px}nav button{padding:6px 4px}main{padding:0 10px 7px;gap:7px}.panel{padding:8px}.gaugePanel{padding:2px}.label{font-size:12px}.row{margin-top:3px}aside{gap:7px}}
</style></head><body data-view="0">
<header><strong>RTK NAVI</strong><span id="fix" data-fix="WAIT">WAIT</span><span id="link">接続中</span><span id="clock">--:--</span><button id="theme" aria-label="デイ・ナイト切替" aria-pressed="false">DAY</button><button id="fullscreen" aria-label="全画面切替" hidden>全画面</button></header>
<nav><button id="b0" class="active">ガイダンス</button><button id="b1">WORK MAP</button><button id="b2">HEIGHT MAP</button></nav>
<main><section class="panel gaugePanel"><div class="visual"><canvas id="dial" width="720" height="720" aria-label="横偏差メーター"></canvas><canvas id="raster" width="1" height="1" hidden></canvas><div id="mapEmpty" hidden>圃場未選択</div></div><div id="legend" class="legend" hidden></div></section>
<aside><section class="panel"><div class="label">圃場</div><div id="field">--</div><div class="row"><span class="label">速度</span><span class="value" id="speed">--</span></div><div class="row"><span class="label">PASS</span><span class="value" id="pass">--</span></div><div class="row"><span class="label">作業幅</span><span class="value" id="width">--</span></div><div class="row"><span class="label">水平精度</span><span id="acc">--</span></div></section>
<section class="panel" id="work"><div class="label">作業進捗 <span id="wstatus"></span></div><div class="big green" id="pct">--</div><progress id="progress" max="100" value="0"></progress><div class="row"><span class="label">済 / 圃場</span><span id="area">--</span></div><div class="row"><span class="label">重複</span><span id="overlap">--</span></div><div class="row"><span class="label">残り</span><span id="left">--</span></div><div class="label" style="margin-top:12px">終了予想</div><div class="big cyan" id="eta">--:--</div><div class="row"><span id="remaining">--</span><span id="rate">--</span></div></section>
<section class="panel" id="height" hidden><div class="label">高低差 <span id="hstatus"></span></div><div class="big cyan" id="diff">--</div><div class="row"><span class="label">最高 / 最低</span><span id="highlow">--</span></div><div class="row"><span class="label">計測セル</span><span id="cells">--</span></div><div class="row"><span class="label">垂直精度</span><span id="vacc">--</span></div><div class="row"><span class="label">色範囲</span><span id="range">--</span></div></section>
</aside></main>
<script>
const $=id=>document.getElementById(id), set=(id,v)=>$(id).textContent=v;
let view=0,state=null,online=false,mapRequest=0;
const palW=['#1c2933','#929ba2','#48a561','#ef4944'];
const palH=['#1c2933','#848484','#1d4dd6','#387cd2','#4fa9ce','#72b7ad','#55a454','#accf67','#ffe04c','#f68b35','#e83d32'];
const fmt=(v,n=1)=>Number.isFinite(v)?v.toFixed(n):'--';
const status=(v,u)=>Number.isFinite(v)?fmt(v)+u:'--';
let themeMode='day';try{if(localStorage.getItem('rtknaviTheme')==='night')themeMode='night'}catch(e){}
function colors(){const st=getComputedStyle(document.documentElement),v=k=>st.getPropertyValue('--'+k).trim();return {dial:v('dial'),rim:v('rim'),fg:v('fg'),muted:v('muted'),green:v('green'),left:v('left'),right:v('right'),float:v('float')}}
function applyTheme(){document.documentElement.dataset.theme=themeMode;$('theme').textContent=themeMode==='night'?'NIGHT':'DAY';$('theme').setAttribute('aria-pressed',String(themeMode==='night'));drawDial(state);if(view)loadMap();}
$('theme').onclick=()=>{themeMode=themeMode==='day'?'night':'day';try{localStorage.setItem('rtknaviTheme',themeMode)}catch(e){}applyTheme()};
const full=$('fullscreen');if(document.fullscreenEnabled&&document.documentElement.requestFullscreen){full.hidden=false;full.onclick=async()=>{try{if(document.fullscreenElement)await document.exitFullscreen();else await document.documentElement.requestFullscreen()}catch(e){}};document.addEventListener('fullscreenchange',()=>{full.textContent=document.fullscreenElement?'全画面解除':'全画面'});}
function drawDial(s){
 const c=$('dial'),g=c.getContext('2d'),cx=c.width/2,cy=c.height/2,r=332,cl=colors();
 g.clearRect(0,0,c.width,c.height);
 g.fillStyle=cl.dial;g.beginPath();g.arc(cx,cy,354,0,Math.PI*2);g.fill();g.strokeStyle=cl.rim;g.lineWidth=3;g.stroke();
 function p(a,rad){return [cx+Math.sin(a)*rad,cy-Math.cos(a)*rad]}
 function line(a,r1,r2,color,w){let u=p(a,r1),v=p(a,r2);g.strokeStyle=color;g.lineWidth=w;g.lineCap='round';g.beginPath();g.moveTo(...u);g.lineTo(...v);g.stroke()}
 for(let cm=-50;cm<=50;cm+=2){const a=cm/50*Math.PI*.75,major=cm%10===0;line(a,r,major?r-30:r-13,cm<0?cl.left:cm>0?cl.right:cl.green,major?4:2);if(major){let q=p(a,r-58);g.fillStyle=cl.fg;g.font='700 30px system-ui';g.textAlign='center';g.textBaseline='middle';g.fillText(cm>0?'+'+cm:cm,q[0],q[1]);}}
 const v=s&&online?s.error:null,valid=Number.isFinite(v);
 if(valid){let a=Math.max(-50,Math.min(50,v))/50*Math.PI*.75;line(a,-13,r-76,s.fix==='FIX'?cl.green:cl.float,15);g.fillStyle=s.fix==='FIX'?cl.green:cl.float;g.beginPath();g.arc(cx,cy,15,0,2*Math.PI);g.fill()}
 g.fillStyle=valid?Math.abs(v)<=2?cl.green:v<0?cl.left:cl.right:cl.muted;g.font='800 96px system-ui';g.textAlign='center';g.textBaseline='middle';const rounded=valid?Math.round(Math.abs(v))*Math.sign(v):0;g.fillText(valid?(rounded>0?'+':'')+rounded+' cm':'-- cm',cx,580,360);
 g.font='700 29px system-ui';g.fillText(!online?'通信待ち':!valid?'AB / GNSS 待ち':Math.abs(v)<=2?'ON LINE':v<0?'LEFT OF LINE':'RIGHT OF LINE',cx,640,330);
}
function render(){const s=state;if(!s)return;set('fix',online?s.fix:'STALE');$('fix').dataset.fix=online?s.fix:'STALE';set('clock',online?s.clock:'--:--');set('field',(view===2?s.heightField:s.field)||'--');set('speed',status(online?s.speed:null,' km/h'));set('width',fmt(s.width,2)+' m');set('acc',status(online?s.hacc:null,' cm'));set('pass',online&&s.lane!==null?(s.pass?s.pass+'/'+s.passes:'AB '+s.lane):'--');set('wstatus',s.workState);set('pct',fmt(s.percent,1)+'%');$('progress').value=s.percent||0;set('area',fmt(s.done,2)+' / '+fmt(s.total,2)+' a');set('overlap',fmt(s.overlap,2)+' a');set('left',fmt(s.left,2)+' a');set('eta',online?s.eta:'--:--');set('remaining',online?s.remaining:'--');set('rate',status(online?s.rate:null,' a/h'));set('hstatus',s.heightState);set('diff',status(s.diff,' cm'));set('highlow',fmt(s.high)+' / '+fmt(s.low)+' cm');set('cells',s.measured+' / '+s.cells);set('vacc',status(online?s.vacc:null,' cm'));set('range','±'+s.range+' cm');if(view===0)drawDial(s);}
function choose(n){view=n;document.body.dataset.view=String(n);mapRequest++;for(let i=0;i<3;i++)$('b'+i).classList.toggle('active',i===n);$('dial').hidden=n!==0;$('raster').hidden=true;$('mapEmpty').hidden=n===0;$('mapEmpty').textContent='読み込み中';$('work').hidden=n===2;$('height').hidden=n!==2;$('legend').hidden=n===0;$('legend').replaceChildren();let names=n===1?[['#929ba2','未作業'],['#48a561','作業済'],['#ef4944','重複']]:[['#848484','未測量'],['#1d4dd6','低い'],['#55a454','基準'],['#e83d32','高い']];if(n)for(let [color,name] of names){let t=document.createElement('span'),d=document.createElement('i');d.className='dot';d.style.background=color;t.append(d,document.createTextNode(name));$('legend').append(t)}render();if(n)loadMap();}
for(let i=0;i<3;i++)$('b'+i).onclick=()=>choose(i);
async function get(path){let ctrl=new AbortController(),timer=setTimeout(()=>ctrl.abort(),1500);try{let r=await fetch(path,{cache:'no-store',signal:ctrl.signal});if(!r.ok)throw Error(r.status);return path==='/api/state'?await r.json():await r.arrayBuffer()}finally{clearTimeout(timer)}}
async function poll(){try{state=await get('/api/state');online=true;set('link','接続済み');$('link').dataset.offline='false';render()}catch(e){online=false;set('link','通信切断');$('link').dataset.offline='true';set('fix','STALE');$('fix').dataset.fix='STALE';set('clock','--:--');if(view===0)drawDial(null);else{$('raster').hidden=true;$('mapEmpty').hidden=false;$('mapEmpty').textContent='通信切断'}render()}finally{setTimeout(poll,200)}}
let busy=false;async function loadMap(){if(!view||busy||!online)return;busy=true;const v=view,id=mapRequest;try{let b=new Uint8Array(await get(v===1?'/api/work':'/api/height'));if(id!==mapRequest||view!==v||!online)return;let w=b[0],h=b[1];if(!w||!h||b.length!==4+w*h){$('raster').hidden=true;$('mapEmpty').hidden=false;$('mapEmpty').textContent='圃場未選択';return}let c=$('raster');c.width=w*4;c.height=h*4;let g=c.getContext('2d'),pal=v===1?palW:palH,getMapBackground=getComputedStyle(document.documentElement).getPropertyValue('--panel').trim();for(let y=0;y<h;y++)for(let x=0;x<w;x++){const code=b[4+y*w+x];g.fillStyle=code?(pal[code]||pal[0]):getMapBackground;g.fillRect(x*4,y*4,4,4)}if(b[2]<w&&b[3]<h){g.fillStyle='#00efff';g.strokeStyle='#fff';g.lineWidth=1.5;g.beginPath();g.arc(b[2]*4+2,b[3]*4+2,Math.max(3,w/35),0,2*Math.PI);g.fill();g.stroke()}c.hidden=false;$('mapEmpty').hidden=true;}catch(e){if(id===mapRequest){$('raster').hidden=true;$('mapEmpty').hidden=false;$('mapEmpty').textContent='MAP更新待ち'}}finally{busy=false}}
setInterval(loadMap,1000);applyTheme();poll();
</script></body></html>)RTKNAVI";
}
