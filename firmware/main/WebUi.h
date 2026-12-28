#pragma once
#include <Arduino.h>
static const char WEB_UI[] PROGMEM=R"RC20(
<!doctype html><html lang="pl"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>TerraCore RX20 | Konfigurator</title><style>
:root{color-scheme:dark;--bg:#101820;--panel:#1b2935;--border:#344757;--accent:#50c4ac;--txt:#e8eef3;--muted:#a0b0bd}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--txt);font:15px system-ui,Arial,sans-serif}
main{max-width:1180px;margin:auto;padding:20px}header{display:flex;justify-content:space-between;align-items:center;gap:12px;flex-wrap:wrap}
h1{font-size:26px;margin:0}h2{font-size:19px;margin:18px 0 10px}p{line-height:1.55}.muted{color:var(--muted)}
.status,.panel,details{background:var(--panel);border:1px solid var(--border);border-radius:12px;padding:14px}
.status{display:flex;gap:10px;flex-wrap:wrap;margin:16px 0}.pill{padding:5px 9px;border-radius:6px;background:#344757;font-weight:650;font-size:13px}
.green{background:#154c40;color:#8ef0d2}.red{background:#612d32;color:#ffc1be}.amber{background:#554019;color:#ffdc91}
.toolbar{display:flex;align-items:flex-end;gap:8px;flex-wrap:wrap;margin:12px 0}button,input,select{font:inherit;border:1px solid var(--border);border-radius:7px;background:#111b25;color:var(--txt);padding:9px}
button{cursor:pointer;font-weight:600}button.primary{background:var(--accent);color:#08231d;border-color:var(--accent)}button:disabled{opacity:.45;cursor:not-allowed}
label{display:flex;flex-direction:column;gap:4px;color:var(--muted);font-size:12px;min-width:0}label input,label select{width:100%;color:var(--txt)}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(125px,1fr));gap:10px;margin-top:12px}
.channels{display:grid;grid-template-columns:repeat(auto-fit,minmax(310px,1fr));gap:10px}
details{padding:12px}summary{cursor:pointer;font-weight:650;display:flex;align-items:center;gap:8px;list-style:none}summary::before{content:'+';color:var(--accent);font-size:20px}details[open] summary::before{content:'−'}
.pulse{margin-left:auto;font-variant-numeric:tabular-nums;color:var(--accent);font-size:13px}
.warning{border-left:3px solid #e8b65b;padding:9px 13px;background:#322b1e;border-radius:5px;font-size:13px}#msg{min-height:24px;color:var(--accent);font-size:14px;white-space:pre-wrap}
small{font-size:12px;line-height:1.4}.mix{margin-bottom:8px}.meter{height:5px;background:#101820;border-radius:6px;overflow:hidden;margin-top:9px}.meter i{height:100%;background:var(--accent);display:block;width:0%}
@media(max-width:450px){main{padding:12px}.channels{grid-template-columns:1fr}.grid{grid-template-columns:1fr 1fr}.toolbar button{flex-grow:1}}
</style></head><body><main>
<header><h1>TerraCore RX20 <span class="muted" style="font-size:13px">v0.2</span></h1><span class="muted">20 PWM · 4 profile</span></header>
<div id="status" class="status"><span class="pill">Łączenie…</span></div>
<div class="warning">Konfiguruj z odłączonym zasilaniem napędu. Uzbrojenie: neutralne drążki, przytrzymaj LB+RB+Y przez 1 s i zwolnij. Rozbrojenie: LB+RB+B. Po utracie pakietów wymagane ponowne uzbrojenie. Telefon nie może uzbroić odbiornika.</div>
<div class="toolbar">
<label>Aktywny profil<select id="profile"></select></label>
<label>Nazwa profilu<input maxlength="24" id="profileName"></label>
<button id="apply" class="primary">Zastosuj</button><button id="save">Zapisz w pamięci</button><button id="reload">Odczytaj</button>
<button id="export">Eksport JSON</button><button id="import">Import JSON</button><input id="file" type="file" accept=".json,application/json" hidden>
</div><div id="msg" role="status"></div>
<h2>Kanały PWM</h2><p class="muted">900–2100 µs · safe = 0 oznacza brak impulsu. OFF zawsze wyłącza wyjście. Dostosuj neutralne i skrajne impulsy do konkretnego ESC lub serwa.</p>
<div id="channels" class="channels"></div>
<h2>Miksery</h2><p class="muted">Dodają ważony sygnał źródłowy do sygnału docelowego, przed ograniczeniem zakresu. Numeracja CH1–CH20. Nie ma rekurencyjnego mieszania.</p><div id="mixes"></div>
<h2>Wejścia kontrolera</h2><div class="panel muted" id="inputs">Brak danych</div>
</main><script>
const $=id=>document.getElementById(id);
const INPUT=['Brak','LX','LY','RX','RY','LT','RT','A / ×','B / ○','X / □','Y / △','LB / L1','RB / R1','D-pad ↑','D-pad ↓','D-pad ←','D-pad →','L3','R3'];
const MODES=['OFF','Proporcjonalny','Dwa wejścia (+/−)','Chwilowy ON','Przełącznik ON/OFF','Przełącznik F/R','Przyrostowy','Pilot (CH10–20, safe/max)'];
let cfg=null,live=null,changed=false;
function msg(t){$('msg').textContent=t}
async function request(path,method='GET',body){let r=await fetch(path,{method,headers:body?{'Content-Type':'application/json'}:{},body});let j=await r.json();if(!r.ok)throw Error(j.error||r.status);return j}
function selectField(label,obj,key,choices,offset=0){let l=document.createElement('label'),s=document.createElement('select');l.textContent=label;choices.forEach((v,i)=>{let o=document.createElement('option');o.textContent=v;o.value=i+offset;s.append(o)});s.value=obj[key];s.onchange=()=>{obj[key]=Number(s.value);changed=true};l.append(s);return l}
function field(label,obj,key,opts={}){let l=document.createElement('label'),a=document.createElement('input');l.textContent=label;a.type=opts.type||'number';
if(a.type==='checkbox'){a.checked=obj[key];a.onchange=()=>{obj[key]=a.checked;changed=true}}
else{a.value=obj[key];if(opts.min!==undefined)a.min=opts.min;if(opts.max!==undefined)a.max=opts.max;if(opts.type==='text')a.maxLength=24;a.onchange=()=>{obj[key]=a.type==='number'?Number(a.value):a.value;changed=true}}
l.append(a);return l}
function render(){
 let p=cfg.profiles[cfg.active];$('profile').replaceChildren();cfg.profiles.forEach((q,i)=>{let o=document.createElement('option');o.value=i;o.textContent=(i+1)+' · '+q.name;$('profile').append(o)});$('profile').value=cfg.active;
 $('profileName').value=p.name;$('profileName').onchange=()=>{p.name=$('profileName').value;changed=true;$('profile').selectedOptions[0].textContent=(cfg.active+1)+' · '+p.name};
 $('channels').replaceChildren();p.channels.forEach((c,i)=>{
 let d=document.createElement('details'),s=document.createElement('summary');let title=document.createElement('span');title.textContent='CH'+(i+1)+' · '+(c.name||'Wolny');let pulse=document.createElement('span');pulse.className='pulse';pulse.id='pulse'+i;pulse.textContent='—';s.append(title,pulse);d.append(s);
 let m=document.createElement('div');m.className='meter';let bar=document.createElement('i');bar.id='bar'+i;m.append(bar);d.append(m);
 let g=document.createElement('div');g.className='grid';const n=(label,key,min,max)=>field(label,c,key,{min,max});
 let name=field('Nazwa',c,'name',{type:'text'});name.querySelector('input').addEventListener('change',()=>{title.textContent='CH'+(i+1)+' · '+(c.name||'Wolny')});
 g.append(name,selectField('Tryb',c,'mode',MODES),selectField('Wejście A',c,'a',INPUT),selectField('Wejście B (minus)',c,'b',INPUT),selectField('Shift',c,'shift',INPUT),
 n('Min µs','min',900,2100),n('Neutral µs','center',900,2100),n('Max µs','max',900,2100),n('Failsafe µs','safe',0,2100),
 n('Skala %','scale',0,100),n('Martwa strefa %','dead',0,50),n('Expo %','expo',0,100),n('Rampa ms','rampMs',0,10000),
 n('Timer ms','timerMs',0,60000),n('Miganie ms','blinkMs',0,10000),n('Przyrost — pełny zakres ms','incrementMs',100,10000),
 field('Odwróć kierunek',c,'reverse',{type:'checkbox'}));d.append(g);$('channels').append(d)
 });
 $('mixes').replaceChildren();p.mixes.forEach((m,i)=>{let d=document.createElement('details');d.className='mix';let s=document.createElement('summary');s.textContent='Mikser '+(i+1);d.append(s);let g=document.createElement('div');g.className='grid';let ns=Array.from({length:20},(_,i)=>'CH'+(i+1));g.append(field('Włączony',m,'enabled',{type:'checkbox'}),selectField('Źródło',m,'source',ns),selectField('Cel',m,'dest',ns),field('Waga %',m,'weight',{min:-100,max:100}),selectField('Shift',m,'shift',INPUT));d.append(g);$('mixes').append(d)});
}
async function load(){cfg=await request('/api/config');changed=false;render();msg('Odczytano konfigurację z RAM.')}
$('profile').onchange=()=>{cfg.active=Number($('profile').value);changed=true;render()};
$('reload').onclick=async()=>{if(changed&&!confirm('Odrzucić lokalne zmiany?'))return;try{await load()}catch(e){msg(e.message)}};
$('apply').onclick=async()=>{try{if(!cfg)return;await request('/api/config','POST',JSON.stringify(cfg));changed=false;msg('Zmiany wysłane. Poczekaj na zastosowanie; następnie zapisz w pamięci.')}catch(e){msg(e.message)}};
$('save').onclick=async()=>{try{if(changed)throw Error('Najpierw zastosuj lokalne zmiany.');if(!confirm('Zapisać ustawienia i włączyć bezpieczne impulsy PWM? Zasilanie napędu musi być odłączone.'))return;await request('/api/save','POST');msg('Zapisano do pamięci NVS.')}catch(e){msg(e.message)}};
$('export').onclick=()=>{if(!cfg)return;let url=URL.createObjectURL(new Blob([JSON.stringify(cfg,null,2)],{type:'application/json'})),a=document.createElement('a');a.href=url;a.download='rx20-profiles.json';a.click();URL.revokeObjectURL(url)};
$('import').onclick=()=>$('file').click();$('file').onchange=async()=>{try{let f=$('file').files[0];if(!f)return;if(f.size>48000)throw Error('Za duży plik');let next=JSON.parse(await f.text());if(next.schema!==1||!Number.isInteger(next.active)||next.active<0||next.active>3||!Array.isArray(next.profiles)||next.profiles.length!==4||next.profiles.some(p=>!Array.isArray(p.channels)||p.channels.length!==20||!Array.isArray(p.mixes)||p.mixes.length!==8))throw Error('Niezgodny schemat RC20');cfg=next;changed=true;render();msg('Wczytano lokalnie. Zastosuj, aby odbiornik zweryfikował wszystkie parametry.')}catch(e){msg(e.message)}finally{$('file').value=''}};
function pill(t,cls){let a=document.createElement('span');a.className='pill '+(cls||'');a.textContent=t;return a}
async function poll(){try{live=await request('/api/state');let s=live;$('status').replaceChildren(pill(s.connected?'Pad połączony':'Brak pada',s.fresh?'green':'red'),pill(s.armed?'UZBROJONY':'ROZBROJONY',s.armed?'red':'green'),pill(s.fault?'BŁĄD I²C':'I²C OK',s.fault?'red':'green'),pill(s.dirty?'Niezapisane / OE HIGH':'Zapisane',s.dirty?'amber':'green'),pill('Profil '+(s.active+1)),pill('Raport: '+(s.fresh?s.age+' ms':'brak')));
 $('apply').disabled=s.armed||s.pending||s.saving;$('save').disabled=s.armed||!s.dirty||s.pending||s.saving;
 for(let i=0;i<20;i++){let p=$('pulse'+i),b=$('bar'+i);if(!p)continue;let v=s.pulses[i];p.textContent=v?v+' µs':'OFF';b.style.width=v?Math.max(0,Math.min(100,(v-900)/12))+'%':'0%'}
 $('inputs').textContent=s.inputs.map((v,i)=>i===0?'':INPUT[i]+': '+Number(v).toFixed(2)).filter(Boolean).join('  ·  ');
 }catch(e){$('status').replaceChildren(pill('Brak połączenia z odbiornikiem','red'));$('apply').disabled=true;$('save').disabled=true}finally{setTimeout(poll,500)}}
load().catch(e=>msg(e.message));poll();
</script></body></html>
)RC20";
