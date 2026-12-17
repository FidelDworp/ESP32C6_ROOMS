// ============================================================================
// landing.h — landingspagina "/" van de ROOM-sketch (hoort bij v3.2; v3.2: versie onderaan; v3.5.2: Generic ADC; v3.6.2: kamernaam als titel; v3.7.1: SCD41-terugval; v3.8: echt doel (ak) en minimum setpoint; v3.8a: pixelmodi en eigen kleur; v3.8b: effectstrook als één tegel)
// Eenvoudige pagina voor huisgenoten en gasten: temperatuur + setpoint, lampen,
// kleur, bed-modus, thuis/weg. Technische pagina: /advanced (⚙ onderaan).
//
// Apart .h-bestand: de Arduino IDE zet anders soms C++-vooraankondigingen midden
// in JavaScript dat in een .ino staat. .h-bestanden laat de IDE ongemoeid.
//
// Opbouw (zie de "/"-handler in ESP32_C6_ROOM.ino):
//   LANDING_TITEL + kamernaam + LANDING_KOP + kamernaam + LANDING_MIDDEN + <script>var CFG={...}</script> + LANDING_SCRIPT
//   CFG wordt door de ESP32 ingevuld: pixelnamen en of MOV2 actief is.
// Gebruikt enkel bestaande adressen: /json, /set_setpoint, /toggle_pixel,
// /toggle_pixel_mode, /setcolor, /toggle_bed, /toggle_home.
// ============================================================================
#pragma once
#include <Arduino.h>

const char LANDING_TITEL[] PROGMEM = R"HTML(<!DOCTYPE html><html><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>)HTML";

const char LANDING_KOP[] PROGMEM = R"HTML(</title><style>
body{font-family:Arial,sans-serif;margin:0;background:#fff;color:#222}
.hdr{background:#ffcc00;padding:12px 16px;font-weight:bold;font-size:20px}
.box{padding:14px;max-width:520px;margin:auto}
.kaart{background:#e6f0ff;border-radius:12px;padding:14px;margin:12px 0}
.rij{display:flex;align-items:center;gap:14px}
.groot{font-size:46px;font-weight:bold;color:#336699;line-height:1}
.sp{font-size:20px;color:#336699;margin-left:6px}
.sub{color:#666;font-size:14px;margin-top:4px}
input[type=range]{width:100%;height:34px;margin-top:10px}
.icring{width:52px;height:52px;border-radius:50%;border:3px solid #ccc;background:#fff;display:flex;align-items:center;justify-content:center;font-size:26px;flex-shrink:0}
.icring.actief{background:#ffd6d6;border-color:#c00}
h3{color:#336699;margin:18px 0 8px;font-size:17px}
.tegels{display:grid;grid-template-columns:repeat(auto-fill,minmax(100px,1fr));gap:10px}
.tegel{aspect-ratio:1;border:2px solid #ccc;border-radius:12px;display:flex;flex-direction:column;align-items:center;justify-content:center;cursor:pointer;background:#fff;font-size:14px;text-align:center;padding:6px;user-select:none;-webkit-user-select:none}
.tegel .ic{font-size:28px}
.tegel .bd{font-size:11px;margin-top:4px;opacity:.8}
.knoppen{display:flex;gap:18px;justify-content:center;align-items:center;margin:16px 0}
.rond{width:64px;height:64px;border-radius:50%;border:3px solid #ccc;background:#fff;font-size:28px;cursor:pointer;padding:0}
.rond.bed{background:#1d2b6b;border-color:#1d2b6b}
.rond.thuis{background:#d8f5d8;border-color:#2a9d2a}
.kleur{display:flex;flex-direction:column;align-items:center;font-size:12px;color:#666}
input[type=color]{width:64px;height:64px;border:0;padding:0;background:none;cursor:pointer}
.uitleg{font-size:12px;color:#666;text-align:center}
.voet{text-align:center;margin:20px 0 10px}
.voet a{font-size:28px;text-decoration:none}
</style></head><body>
<div class="hdr">)HTML";

const char LANDING_MIDDEN[] PROGMEM = R"HTML(</div><div class="box">
<div class="kaart">
 <div class="rij"><div class="icring" id="heat">🔥</div>
  <div><div><span class="groot" id="temp">…</span><span class="sp" id="sp"></span></div>
  <div class="sub" id="vocht"></div><div class="sub" id="adc"></div></div></div>
 <input type="range" id="sl" min="10" max="30" step="1">
 <div class="uitleg">Gewenste temperatuur: <b id="slv">…</b></div>
</div>
<h3>Verlichting</h3>
<div class="tegels" id="tegels"></div>
<div class="knoppen">
 <button class="rond" id="bed" onclick="knop('/toggle_bed')" title="Bed-modus">🛏️</button>
 <button class="rond" id="thuis" onclick="knop('/toggle_home')" title="Thuis / weg">🏠</button>
 <label class="kleur"><input type="color" id="kl">kleur</label>
</div>
<div class="uitleg">🛏️ bed-modus: de bewegingslampen blijven uit · 🏠 groen = thuis</div>
<div class="voet"><span id="ver" style="font-size:11px;color:#999;margin-right:8px"></span><a href="/advanced" title="Technische pagina">⚙️</a></div>
</div>
)HTML";

const char LANDING_SCRIPT[] PROGMEM = R"HTML(<script>
var $=function(i){return document.getElementById(i);},laatst=null,bezig=0;
function hex(v){return ('0'+Math.round(v).toString(16)).slice(-2);}
function md(i){return CFG.md?+CFG.md.charAt(i):(i==0||(i==1&&CFG.mov2)?1:0);}  /* v3.8a: 0 manueel, 1 MOV1, 2 MOV2, 3 nachtlampje */
function isMov(i){var m=md(i);return m==1||m==2;}
function tegels(){var h='';for(var i=0;i<CFG.px.length;i++){if(CFG.px[i]===null)continue;  /* v3.8b: strook = één tegel */
 h+='<div class="tegel" id="t'+i+'" onclick="tik('+i+')"><div class="ic">💡</div><div>'+CFG.px[i]+'</div><div class="bd" id="b'+i+'"></div></div>';}
 $('tegels').innerHTML=h;}
function aan(d,i){var s=(d.t||'').replace('P=','');return s.charAt(i)=='1';}  /* v3.8a: t = echte stand van elke pixel */
function toon(d){laatst=d;
 var ok=function(v){return v!==null&&v!==undefined&&v>=-10&&v<=40;};var t=ok(d.f)?d.f:ok(d.e)?d.e:(ok(d.al)&&d.al!=0)?d.al:null;  /* v3.7.1: SCD41 als derde bron */$('temp').textContent=(t!==null?t.toFixed(1):'–')+'°';  /* v3.5: e/f kunnen null zijn */
 var doel=(d.ak!==undefined&&d.ak!==null)?d.ak:d.c;  /* v3.8: echt doel */
 $('sp').textContent='(→ '+(Math.round(doel*10)/10)+'°'+(doel>d.c+0.05?' · tegen condensatie':'')+')';$('vocht').textContent=d.h>0?'Vocht '+Math.round(d.h)+' %':'';
 $('heat').classList.toggle('actief',d.b==1);
 if(CFG.adc)$('adc').textContent=CFG.adc+': '+(d.ar===null||d.ar===undefined?'–':d.ar.toFixed(2)+' V');  /* v3.5.2 */
 if(document.activeElement!==$('sl')){$('sl').value=d.c;$('slv').textContent=d.c+' °C';}
 var k='#'+hex(d.q)+hex(d.r)+hex(d.s),licht=(0.3*d.q+0.59*d.r+0.11*d.s)>140;
 if(document.activeElement!==$('kl'))$('kl').value=k;
 for(var i=0;i<CFG.px.length;i++){var e=$('t'+i);if(!e)continue;var on=aan(d,i);
  var kk=(CFG.cl&&CFG.cl[i])?CFG.cl[i]:k,rr=parseInt(kk.substr(1,2),16),gg=parseInt(kk.substr(3,2),16),bb=parseInt(kk.substr(5,2),16),li=(0.3*rr+0.59*gg+0.11*bb)>140;  /* v3.8a: eigen kleur */
  e.style.background=on?kk:'#fff';e.style.color=on&&!li?'#fff':'#222';e.style.borderColor=on?kk:'#ccc';
  var b='',o=(d.u||'').charAt(i)=='1';if(isMov(i))b=o?'altijd aan':(d.p==1?'bed-modus':'automatisch');
  else if(md(i)==3)b=o?'handmatig':(d.p==1?'bed-modus':'nachtlampje');
  $('b'+i).textContent=b;}
 $('bed').classList.toggle('bed',d.p==1);$('thuis').classList.toggle('thuis',d.v==1);}
function ververs(){if(bezig)return;fetch('/json?'+Date.now(),{cache:'no-store'}).then(function(r){return r.json();}).then(toon).catch(function(){});}
function knop(u){bezig=1;fetch(u).then(function(){bezig=0;ververs();}).catch(function(){bezig=0;});}
function tik(i){knop((isMov(i)?'/toggle_pixel_mode?idx=':'/toggle_pixel?idx=')+i);}
$('sl').addEventListener('input',function(){$('slv').textContent=this.value+' °C';});
$('sl').addEventListener('change',function(){knop('/set_setpoint?setpoint='+this.value);});
$('kl').addEventListener('change',function(){var v=this.value;
 knop('/setcolor?r='+parseInt(v.substr(1,2),16)+'&g='+parseInt(v.substr(3,2),16)+'&b='+parseInt(v.substr(5,2),16));});
if(CFG.spmin)$('sl').min=CFG.spmin;  /* v3.8 */
$('ver').textContent=(CFG.dn?'nachtlampje: '+CFG.dn+'  ·  ':'')+(CFG.ver||'');tegels();ververs();setInterval(ververs,3000);
</script></body></html>)HTML";
