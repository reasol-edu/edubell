#pragma once
// Interfaz web de EduBell (una sola página). Se sirve desde "/" y usa la API de webapi.cpp.
static const char PAGE[] PROGMEM = R"HTML(<!doctype html><html lang="es"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>EduBell</title>
<style>
:root{--bg:#0e1621;--card:#182433;--card2:#223348;--tx:#e8eef5;--mu:#8fa3b8;--ac:#3b82f6;--ok:#2e9e6b;--wa:#f59e0b;--da:#d64545}
*{box-sizing:border-box}body{font-family:system-ui,sans-serif;margin:0;background:var(--bg);color:var(--tx)}
header{display:flex;justify-content:space-between;align-items:center;padding:14px 20px;background:var(--card);font-weight:600;font-size:18px;gap:12px}
#clk{color:var(--mu);font-weight:400;font-size:15px}
nav{display:flex;gap:6px;overflow-x:auto;padding:10px 12px;background:var(--card)}
nav button{flex:none;background:var(--card2);color:var(--tx);border:0;border-radius:10px;padding:10px 14px;font-size:15px;cursor:pointer}
nav button.on{background:var(--ac)}
main{padding:16px;max-width:760px;margin:auto}
.card{background:var(--card);border-radius:14px;padding:14px;margin:0 0 12px}
.card.act{outline:2px solid var(--ok)}
h2{font-size:18px;margin:6px 0 12px}h3{font-size:15px;color:var(--mu);margin:14px 0 6px;font-weight:600}
label{display:block;font-size:13px;color:var(--mu);margin:8px 0 4px}
input,select{width:100%;padding:10px;border-radius:8px;border:1px solid #33475d;background:var(--bg);color:var(--tx);font-size:16px}
input[type=checkbox]{width:auto}
.row{display:flex;gap:8px;align-items:center;flex-wrap:wrap}.row>*{flex:1}.row>.fix{flex:none}
button.b{border:0;border-radius:10px;padding:11px 16px;font-size:15px;font-weight:600;color:#fff;background:var(--ac);cursor:pointer}
button.b.g{background:var(--card2)}button.b.ok{background:var(--ok)}button.b.da{background:var(--da)}button.b.big{width:100%;padding:16px;font-size:18px;margin:8px 0}
.mu{color:var(--mu);font-size:13px}.tabs{display:flex;gap:4px;margin:8px 0}.tabs button{flex:1;padding:8px 2px;border:0;border-radius:8px;background:var(--card2);color:var(--tx);cursor:pointer;font-size:14px}
.tabs button.on{background:var(--ac)}.ring{display:flex;gap:8px;margin:6px 0}.ring input{width:120px;flex:none}.ring select{flex:1}
.chip{display:inline-block;background:var(--card2);border-radius:16px;padding:6px 12px;margin:3px;cursor:pointer}
#alarm{display:none;padding:14px;border-radius:12px;background:#7a1c14;margin-bottom:14px;font-weight:600}
#toast{position:fixed;left:50%;bottom:20px;transform:translateX(-50%);background:#000c;border:1px solid var(--mu);border-radius:20px;padding:10px 20px;display:none;max-width:90%}
.bar{display:flex;height:22px;border-radius:6px;overflow:hidden;margin:6px 0}.bar i{display:block;border-right:1px solid var(--bg)}
</style></head><body>
<header><span id="c">EduBell</span><span id="clk"></span></header>
<nav id="nav"></nav><main id="v"></main><div id="toast"></div><footer id="ver" class="mu" style="text-align:center;padding:16px"></footer>
<script>
const EN={'Inicio':'Home','Programas':'Programs','Timbres':'Bells','Alarmas':'Alarms','Fecha y hora':'Date & time','Centro':'School',
'Hora no configurada':'Time not set','ALARMA ACTIVA: ':'ALARM ACTIVE: ','Detener alarma':'Stop alarm','Activar: ':'Start: ','¿Activar la alarma "':'Start alarm "',
'Ninguno (sin timbres programados)':'None (no scheduled bells)','En vigor':'In effect','Activar':'Activate','Editar':'Edit','Eliminar':'Delete','Nuevo programa':'New program',
'Nombre':'Name','Guardar':'Save','Cancelar':'Cancel','Añadir timbre':'Add bell','Copiar a…':'Copy to…','Copiar':'Copy','Vaciar día':'Clear day','timbres':'bells',
'Lun':'Mon','Mar':'Tue','Mié':'Wed','Jue':'Thu','Vie':'Fri','Sáb':'Sat','Dom':'Sun','Guardado':'Saved','Eliminado':'Deleted','¿Eliminar?':'Delete?',
'Duración (s)':'Duration (s)','Nuevo tipo de timbre':'New bell type','En uso':'In use','Nueva alarma':'New alarm','Probar':'Test','Probar un ciclo':'Test one cycle','Detener prueba':'Stop test','Timbre':'Ring','Pausa':'Pause','+ par':'+ pair','− último par':'− last pair',
'El patrón se repite indefinidamente':'The pattern repeats indefinitely','Sincronización automática (NTP)':'Automatic sync (NTP)','Zona horaria':'Time zone',
'Fijar fecha y hora manualmente':'Set date and time manually','Aplicar':'Apply','Desactiva la sincronización para fijar la hora a mano':'Disable sync to set the time manually',
'Horario de verano activo':'Daylight saving time active','Horario estándar':'Standard time','Nombre del centro':'School name','Inicio del período lectivo':'Start of school term',
'Fin del período lectivo':'End of school term','Idioma':'Language','Días no lectivos':'Non-school days','Añadir':'Add','Toca un día para quitarlo':'Tap a day to remove it',
'Día':'Day','Mes':'Month','Se repiten cada año':'Repeated every year',
'Importar CSV…':'Import CSV…','Vaciar lista':'Clear list','¿Quitar todos los días no lectivos de la lista?':'Remove all non-school days from the list?','Lista vaciada':'List cleared','Añade las fechas (DD/MM/AAAA) de la columna «Fecha»':'Adds the dates (DD/MM/YYYY) in the “Fecha” column','El fichero no tiene una columna «Fecha»':'The file has no “Fecha” column',
'El fichero no contiene ninguna fecha válida':'The file contains no valid dates','Días añadidos: ':'Days added: ','ya estaban: ':'already listed: ','fechas no válidas: ':'invalid dates: ','Pulsa Guardar para aplicar':'Press Save to apply','Error':'Error',
'Actualizaciones':'Updates','Versión instalada':'Installed version','Placa':'Board','Modelo de datos':'Data model','Buscar actualizaciones':'Check for updates',
'Consultando GitHub…':'Checking GitHub…','Hay una versión nueva: ':'A new version is available: ','Ya tienes la última versión. Puedes elegir otra abajo.':'You have the latest version. You can pick another below.',
'Descargando e instalando… no apagues el aparato.':'Downloading and installing… do not power off the device.','Instalado. El aparato se está reiniciando…':'Installed. The device is restarting…',
'Pulsa «Buscar actualizaciones» para consultar las últimas versiones publicadas.':'Press “Check for updates” to look for the latest published versions.',
'Reinstalar ':'Reinstall ','Volver a ':'Go back to ','Instalar ':'Install ','Confirmar: ':'Confirm: ',' y reiniciar':' and restart','instalada':'installed','anterior':'older','nueva':'new','preliminar':'pre-release',
'Notas de la versión':'Release notes','Versión anterior: solo se instala si su modelo de datos no es inferior al de este aparato.':'Older version: only installed if its data model is not lower than this device\'s.'};
let L='es';const t=s=>(L==='en'&&EN[s])||s;
const MES={es:['enero','febrero','marzo','abril','mayo','junio','julio','agosto','septiembre','octubre','noviembre','diciembre'],
en:['January','February','March','April','May','June','July','August','September','October','November','December']};
const DIAS=['Lun','Mar','Mié','Jue','Vie','Sáb','Dom'];
const $=id=>document.getElementById(id);
const esc=s=>String(s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
let tt;function toast(m){const e=$('toast');e.textContent=m;e.style.display='block';clearTimeout(tt);tt=setTimeout(()=>e.style.display='none',2800)}
async function api(p,body){const o=body===undefined?{}:{method:'POST',headers:{'X-EduBell':'1','Content-Type':'application/json'},body:JSON.stringify(body)};
 const r=await fetch(p,o);let j={};try{j=await r.json()}catch(e){}if(!r.ok)throw new Error(j.error||r.status);return j}
async function run(f){try{await f()}catch(e){toast(t('Error')+': '+e.message)}}
const hm=m=>String(Math.floor(m/60)).padStart(2,'0')+':'+String(m%60).padStart(2,'0');
const toMin=s=>{const [h,m]=s.split(':').map(Number);return h*60+m};
const sec=ms=>(ms/1000).toString(); const toMs=v=>Math.round(parseFloat(String(v).replace(',','.'))*1000);
let view='home';
const TABS=[['home','Inicio'],['programs','Programas'],['bells','Timbres'],['alarms','Alarmas'],['datetime','Fecha y hora'],['center','Centro'],['updates','Actualizaciones']];
function nav(){$('nav').innerHTML=TABS.map(([k,n])=>`<button class="${k===view?'on':''}" onclick="go('${k}')">${t(n)}</button>`).join('')}
function go(k){view=k;nav();VIEWS[k]()}
// ---------- Inicio
async function home(){await run(async()=>{const s=await api('/api/state');HA=s.alarms;L=s.lang||L;$('ver').textContent='EduBell v'+(s.version||'');$('c').textContent=s.center;$('clk').textContent=s.time||t('Hora no configurada');nav();
 $('v').innerHTML=(s.active?`<div id="alarm" style="display:block">${t('ALARMA ACTIVA: ')}${esc(s.active)}</div><button class="b ok big" onclick="stopA()">${t('Detener alarma')}</button>`:'')+
 s.alarms.map(a=>`<button class="b da big" onclick="startA(${a.id})">${t('Activar: ')}${esc(a.name)}</button>`).join('')})}
let HA=[];
async function startA(id){const a=HA.find(x=>x.id===id);if(!a||!confirm(t('¿Activar la alarma "')+a.name+'"?'))return;await run(async()=>{await api('/api/alarm?id='+id,{});home()})}
async function stopA(){await run(async()=>{await api('/api/alarm/stop',{});home()})}
// ---------- Programas
let PR=null,EP=null,ED=0;
async function programs(){await run(async()=>{PR=await api('/api/programs');EP=null;renderPrograms()})}
function renderPrograms(){const none=!PR.programs.some(p=>p.id===PR.active);
 $('v').innerHTML=`<div class="card ${none?'act':''}"><div class="row"><div><b>${t('Ninguno (sin timbres programados)')}</b></div>
 <div class="fix">${none?'<span class="mu">✓ '+t('En vigor')+'</span>':`<button class="b ok" onclick="activate(0)">${t('Activar')}</button>`}</div></div></div>`+
 PR.programs.map(p=>{const n=p.days.reduce((a,d)=>a+d.length/2,0);const a=p.id===PR.active;
 return `<div class="card ${a?'act':''}"><div class="row"><div><b>${esc(p.name)}</b><div class="mu">${n} ${t('timbres')}</div></div>
 <div class="fix row">${a?'<span class="mu">✓ '+t('En vigor')+'</span>':`<button class="b ok" onclick="activate(${p.id})">${t('Activar')}</button>`}
 <button class="b g" onclick="editP(${p.id})">${t('Editar')}</button><button class="b da" onclick="delP(${p.id})">✕</button></div></div></div>`}).join('')+
 `<button class="b big" onclick="editP(0)">+ ${t('Nuevo programa')}</button>`}
async function activate(id){await run(async()=>{PR=await api('/api/program/activate',{id});renderPrograms()})}
async function delP(id){if(!confirm(t('¿Eliminar?')))return;await run(async()=>{PR=await api('/api/program/delete',{id});renderPrograms();toast(t('Eliminado'))})}
function editP(id){EP=id?JSON.parse(JSON.stringify(PR.programs.find(p=>p.id===id))):{id:0,name:'',days:[[],[],[],[],[],[],[]]};ED=0;renderEdit()}
function renderEdit(){const d=EP.days[ED];const bo=sel=>PR.bells.map(b=>`<option value="${b.id}" ${b.id===sel?'selected':''}>${esc(b.name)}</option>`).join('');
 let rows='';for(let i=0;i<d.length;i+=2)rows+=`<div class="ring"><input type="time" value="${hm(d[i])}" onchange="setT(${i},this.value)"><select onchange="setB(${i},this.value)">${bo(d[i+1])}</select><button class="b da fix" onclick="rmR(${i})">✕</button></div>`;
 $('v').innerHTML=`<div class="card"><label>${t('Nombre')}</label><input id="pn" value="${esc(EP.name)}" oninput="EP.name=this.value">
 <div class="tabs">${DIAS.map((n,i)=>`<button class="${i===ED?'on':''}" onclick="ED=${i};renderEdit()">${t(n)}<br>${EP.days[i].length/2}</button>`).join('')}</div>${rows}
 <button class="b g" onclick="addR()">+ ${t('Añadir timbre')}</button> <button class="b g" onclick="clrD()">${t('Vaciar día')}</button>
 <h3>${t('Copiar a…')}</h3><div class="row" style="gap:12px">${DIAS.map((n,i)=>i===ED?'':`<label style="display:inline;margin:0"><input type="checkbox" class="cp" value="${i}"> ${t(n)}</label>`).join('')}
 <button class="b g fix" onclick="cpD()">${t('Copiar')}</button></div></div>
 <div class="row"><button class="b g" onclick="programs()">${t('Cancelar')}</button><button class="b ok" onclick="saveP()">${t('Guardar')}</button></div>`}
function sortD(){const d=EP.days[ED],p=[];for(let i=0;i<d.length;i+=2)p.push([d[i],d[i+1]]);p.sort((a,b)=>a[0]-b[0]);EP.days[ED]=p.flat()}
function setT(i,v){EP.days[ED][i]=toMin(v);sortD();renderEdit()}
function setB(i,v){EP.days[ED][i+1]=+v}
function rmR(i){EP.days[ED].splice(i,2);renderEdit()}
function clrD(){EP.days[ED]=[];renderEdit()}
function addR(){if(!PR.bells.length){toast('—');return}const d=EP.days[ED];let m=480,b=PR.bells[0].id;
 if(d.length){const l=d[d.length-2];const iv=d.length>=4?l-d[d.length-4]:60;m=Math.min(l+(iv>0?iv:60),1439);b=d[d.length-1]}
 while(d.some((x,i)=>i%2===0&&x===m)&&m<1439)m++;d.push(m,b);sortD();renderEdit()}
function cpD(){const src=EP.days[ED];document.querySelectorAll('.cp:checked').forEach(c=>{EP.days[+c.value]=src.slice()});renderEdit();toast(t('Copiar'))}
async function saveP(){await run(async()=>{PR=await api('/api/program/save',EP);toast(t('Guardado'));EP=null;renderPrograms()})}
// ---------- Timbres
let BL=[];
async function bells(){await run(async()=>{BL=(await api('/api/bells')).bells;renderBells()})}
function renderBells(){$('v').innerHTML=BL.map((b,i)=>bellRow(b,i)).join('')+`<button class="b big" onclick="BL.push({id:0,name:'',ms:1500});renderBells()">+ ${t('Nuevo tipo de timbre')}</button>`}
function bellRow(b,i){return `<div class="card"><div class="row"><div><label>${t('Nombre')}</label><input value="${esc(b.name)}" oninput="BL[${i}].name=this.value"></div>
 <div class="fix"><label>${t('Duración (s)')}</label><input type="number" min="0.1" max="60" step="0.1" style="width:110px" value="${sec(b.ms)}" oninput="BL[${i}].ms=toMs(this.value)"></div></div>
 <div class="row" style="margin-top:10px"><button class="b ok" onclick="saveB(${i})">${t('Guardar')}</button>
 <button class="b g" onclick="testB(${i})">${t('Probar')}</button>
 ${b.used?`<span class="mu fix">${t('En uso')}</span>`:`<button class="b da fix" onclick="delB(${i})">${t('Eliminar')}</button>`}</div></div>`}
async function saveB(i){await run(async()=>{const b=BL[i];BL=(await api('/api/bell/save',{id:b.id,name:b.name,ms:b.ms})).bells;renderBells();toast(t('Guardado'))})}
async function testB(i){await run(()=>api('/api/bell/test',{ms:BL[i].ms}))}
async function delB(i){const b=BL[i];if(!b.id){BL.splice(i,1);renderBells();return}if(!confirm(t('¿Eliminar?')))return;
 await run(async()=>{BL=(await api('/api/bell/delete?id='+b.id,{})).bells;renderBells();toast(t('Eliminado'))})}
// ---------- Alarmas
let AL=[];
async function alarms(){await run(async()=>{AL=(await api('/api/alarms')).alarms;renderAlarms()})}
function renderAlarms(){$('v').innerHTML=AL.map((a,i)=>alarmCard(a,i)).join('')+`<button class="b big" onclick="AL.push({id:0,name:'',steps:[2000,2000]});renderAlarms()">+ ${t('Nueva alarma')}</button>`}
function alarmCard(a,i){const tot=a.steps.reduce((x,y)=>x+y,0)||1;
 const bar=a.steps.map((s,k)=>`<i style="width:${s/tot*100}%;background:${k%2?'#223348':'#d64545'}"></i>`).join('');
 const st=a.steps.map((s,k)=>`<div class="row"><span class="mu fix" style="width:90px">${t(k%2?'Pausa':'Timbre')} ${Math.floor(k/2)+1}</span>
 <input type="number" min="0.1" max="60" step="0.1" value="${sec(s)}" oninput="AL[${i}].steps[${k}]=toMs(this.value)"></div>`).join('');
 return `<div class="card"><label>${t('Nombre')}</label><input value="${esc(a.name)}" oninput="AL[${i}].name=this.value"><div class="bar">${bar}</div>${st}
 <div class="mu">${t('El patrón se repite indefinidamente')}</div><div class="row" style="margin-top:10px">
 <button class="b g" onclick="AL[${i}].steps.push(2000,2000);renderAlarms()">${t('+ par')}</button>
 ${a.steps.length>2?`<button class="b g" onclick="AL[${i}].steps.splice(-2);renderAlarms()">${t('− último par')}</button>`:''}
 <button class="b g tst" onclick="testA(${i})">${testL()}</button>
 <button class="b ok" onclick="saveA(${i})">${t('Guardar')}</button><button class="b da fix" onclick="delA(${i})">${t('Eliminar')}</button></div></div>`}
async function saveA(i){await run(async()=>{const a=AL[i];AL=(await api('/api/alarm/save',{id:a.id,name:a.name,steps:a.steps})).alarms;renderAlarms();toast(t('Guardado'))})}
// Prueba de un ciclo: mientras suena, el botón de cualquier alarma la detiene
let TT=0;const testL=()=>t(TT?'Detener prueba':'Probar un ciclo');
function setT1(ms){clearTimeout(TT);TT=ms?setTimeout(()=>setT1(0),ms):0;document.querySelectorAll('.tst').forEach(b=>b.textContent=testL())}
async function testA(i){await run(async()=>setT1((await (TT?api('/api/alarm/test/stop',{}):api('/api/alarm/test',{steps:AL[i].steps}))).ms))}
async function delA(i){const a=AL[i];if(!a.id){AL.splice(i,1);renderAlarms();return}if(!confirm(t('¿Eliminar?')))return;
 await run(async()=>{AL=(await api('/api/alarm/delete?id='+a.id,{})).alarms;renderAlarms();toast(t('Eliminado'))})}
// ---------- Fecha y hora
async function datetime(){await run(async()=>{const d=await api('/api/datetime');const n=d.now;
 const loc=n?`${n.y}-${String(n.mo).padStart(2,'0')}-${String(n.d).padStart(2,'0')}T${String(n.h).padStart(2,'0')}:${String(n.mi).padStart(2,'0')}`:'';
 $('v').innerHTML=`<div class="card"><div class="row"><label style="display:inline;margin:0"><input type="checkbox" id="ntp" ${d.ntp?'checked':''} onchange="dtSave({ntp:this.checked})"> ${t('Sincronización automática (NTP)')}</label></div>
 <label>${t('Zona horaria')}</label><select onchange="dtSave({tz:+this.value})">${d.tzs.map((z,i)=>`<option value="${i}" ${i===d.tz?'selected':''}>${esc(z)}</option>`).join('')}</select>
 <div class="mu" style="margin-top:8px">${n?`UTC${d.offset?d.offset.slice(0,3)+':'+d.offset.slice(3):''} · ${t(d.dst?'Horario de verano activo':'Horario estándar')}`:t('Hora no configurada')}</div></div>
 <div class="card"><h2>${t('Fijar fecha y hora manualmente')}</h2><input type="datetime-local" id="dt" value="${loc}" ${d.ntp?'disabled':''}>
 ${d.ntp?`<div class="mu">${t('Desactiva la sincronización para fijar la hora a mano')}</div>`:''}
 <button class="b ok big" ${d.ntp?'disabled':''} onclick="dtSet()">${t('Aplicar')}</button></div>`})}
async function dtSave(o){await run(async()=>{await api('/api/datetime',o);toast(t('Guardado'));datetime()})}
async function dtSet(){const v=$('dt').value;if(!v)return;const [dd,tm]=v.split('T'),[y,mo,d]=dd.split('-').map(Number),[h,mi]=tm.split(':').map(Number);
 await run(async()=>{await api('/api/datetime',{set:{y,mo,d,h,mi}});toast(t('Guardado'));datetime()})}
// ---------- Centro
let CE=null;
async function center(){await run(async()=>{CE=await api('/api/center');renderCenter()})}
function dmSel(id,d,m){return `<div class="row"><select id="${id}d">${Array.from({length:31},(_,i)=>`<option ${i+1===d?'selected':''}>${i+1}</option>`).join('')}</select>
 <select id="${id}m">${MES[L].map((n,i)=>`<option value="${i+1}" ${i+1===m?'selected':''}>${n}</option>`).join('')}</select></div>`}
function renderCenter(){$('v').innerHTML=`<div class="card"><label>${t('Nombre del centro')}</label><input id="cn" value="${esc(CE.name)}">
 <label>${t('Inicio del período lectivo')}</label>${dmSel('s',CE.ts[0],CE.ts[1])}<label>${t('Fin del período lectivo')}</label>${dmSel('e',CE.te[0],CE.te[1])}
 <label>${t('Idioma')}</label><select id="cl">${CE.langs.map((n,i)=>`<option value="${i}" ${i===CE.lang?'selected':''}>${n}</option>`).join('')}</select></div>
 <div class="card"><h2>${t('Días no lectivos')}</h2><div class="mu">${t('Toca un día para quitarlo')} · ${t('Se repiten cada año')}</div><div id="ns">${nsChips()}</div>
 <h3>${t('Añadir')}</h3>${dmSel('n',1,1)}<button class="b g" style="margin-top:8px" onclick="addNs()">${t('Añadir')}</button>
 <button class="b g" onclick="$('csv').click()">${t('Importar CSV…')}</button>
 <button class="b da" onclick="clrNs()">${t('Vaciar lista')}</button><input type="file" id="csv" accept=".csv,text/csv" style="display:none" onchange="impNs(this)">
 <div class="mu" style="margin-top:8px">${t('Añade las fechas (DD/MM/AAAA) de la columna «Fecha»')}</div></div>
 <button class="b ok big" onclick="saveC()">${t('Guardar')}</button>`}
function nsChips(){return CE.nonSchool.map(v=>`<span class="chip" onclick="rmNs(${v})">${v%100} ${MES[L][Math.floor(v/100)-1]} ✕</span>`).join('')||'—'}
function addNs(){const v=+$('nm').value*100+ +$('nd').value;if(!CE.nonSchool.includes(v)){CE.nonSchool.push(v);CE.nonSchool.sort((a,b)=>a-b)}$('ns').innerHTML=nsChips()}
// Importación de CSV: solo se usa la columna «Fecha» (DD/MM/AAAA). Admite comillas y separador , ; o tabulador
function csvRows(s){const nl=s.search(/[\r\n]/),h=nl<0?s:s.slice(0,nl),sep=[',',';','\t'].sort((a,b)=>h.split(b).length-h.split(a).length)[0];
 const rows=[];let r=[],f='',q=false;
 for(let i=0;i<s.length;i++){const c=s[i];
  if(q){if(c!=='"')f+=c;else if(s[i+1]==='"'){f+=c;i++}else q=false}
  else if(c==='"')q=true;else if(c===sep){r.push(f);f=''}
  else if(c==='\n'||c==='\r'){r.push(f);rows.push(r);r=[];f=''}else f+=c}
 r.push(f);rows.push(r);return rows.filter(x=>x.some(y=>y.trim()))}
function csvDays(s){const rows=csvRows(s),k=rows.length?rows[0].findIndex(x=>x.trim().toLowerCase()==='fecha'):-1;
 if(k<0)throw new Error(t('El fichero no tiene una columna «Fecha»'));
 const days=new Set();let bad=0;
 for(const r of rows.slice(1)){const m=/^(\d{1,2})\/(\d{1,2})\/(\d{4})$/.exec((r[k]||'').trim());
  const [d,mo,y]=m?m.slice(1).map(Number):[0,0,0],x=new Date(Date.UTC(y,mo-1,d));
  if(m&&x.getUTCMonth()===mo-1&&x.getUTCDate()===d)days.add(mo*100+d);else bad++}
 if(!days.size)throw new Error(t('El fichero no contiene ninguna fecha válida'));
 return {days:[...days],bad}}
async function impNs(el){const f=el.files[0];if(!f)return;await run(async()=>{const s=await f.text();el.value='';const {days,bad}=csvDays(s);
 const add=days.filter(v=>!CE.nonSchool.includes(v)),dup=days.length-add.length;CE.nonSchool=CE.nonSchool.concat(add).sort((a,b)=>a-b);$('ns').innerHTML=nsChips();
 toast(t('Días añadidos: ')+add.length+(dup?' · '+t('ya estaban: ')+dup:'')+(bad?' · '+t('fechas no válidas: ')+bad:'')+(add.length?'. '+t('Pulsa Guardar para aplicar'):''))})}
function clrNs(){if(!CE.nonSchool.length||!confirm(t('¿Quitar todos los días no lectivos de la lista?')))return;
 CE.nonSchool=[];$('ns').innerHTML=nsChips();toast(t('Lista vaciada')+'. '+t('Pulsa Guardar para aplicar'))}
function rmNs(v){CE.nonSchool=CE.nonSchool.filter(x=>x!==v);$('ns').innerHTML=nsChips()}
async function saveC(){await run(async()=>{const o={name:$('cn').value,ts:[+$('sd').value,+$('sm').value],te:[+$('ed').value,+$('em').value],nonSchool:CE.nonSchool,lang:+$('cl').value};
 CE=await api('/api/center',o);L=['es','en'][CE.lang]||'es';nav();$('c').textContent=CE.name;renderCenter();toast(t('Guardado'))})}
// ---------- Actualizaciones
let FW=null,fwT,fwArmed=false,fwSel='';
async function updates(){await run(async()=>{FW=await api('/api/fw/status');renderFw();fwPoll()})}
function fwWhat(r){return t(r.installed?'Reinstalar ':(r.cmp<0?'Volver a ':'Instalar '))+r.tag}
function renderFw(){const s=FW,rs=s.releases||[];const idle=['uptodate','available','error'].includes(s.state)&&rs.length;
 if(!fwSel||!rs.find(r=>r.tag===fwSel))fwSel=s.latest||(rs[0]&&rs[0].tag)||'';const r=rs.find(x=>x.tag===fwSel);
 let msg={checking:t('Consultando GitHub…'),uptodate:t('Ya tienes la última versión. Puedes elegir otra abajo.'),available:t('Hay una versión nueva: ')+s.latest,
 downloading:t('Descargando e instalando… no apagues el aparato.'),installed:t('Instalado. El aparato se está reiniciando…'),error:t('Error')+': '+esc(s.error)}[s.state]||t('Pulsa «Buscar actualizaciones» para consultar las últimas versiones publicadas.');
 const pc=s.state==='installed'?100:(s.size?Math.round(s.done/s.size*100):0);const busy=['checking','downloading','installed'].includes(s.state);
 $('v').innerHTML=`<div class="card"><b>${t('Versión instalada')}: v${esc(s.current)}</b><div class="mu">${t('Placa')}: ${esc(s.env)} · ${t('Modelo de datos')}: ${s.data_model}</div></div>
 <div class="card"><div>${msg}</div>${s.notes_url&&s.state==='available'?`<a href="${esc(s.notes_url)}" target="_blank" rel="noopener" style="color:var(--ac)">${t('Notas de la versión')}</a>`:''}
 ${busy&&s.state!=='checking'?`<div class="bar" style="margin-top:10px"><i style="width:${pc}%;background:var(--ac)"></i></div><div class="mu">${pc} %</div>`:''}
 <button class="b big" ${busy?'disabled':''} onclick="fwCheck()">${t('Buscar actualizaciones')}</button>
 ${idle?`<select onchange="fwSel=this.value;fwArmed=false;renderFw()">${rs.map(x=>`<option value="${esc(x.tag)}" ${x.tag===fwSel?'selected':''}>${esc(x.tag)} (${t(x.installed?'instalada':(x.cmp<0?'anterior':'nueva'))}${x.pre?' · '+t('preliminar'):''})</option>`).join('')}</select>
 <div class="mu" style="margin:6px 0">${Math.round(r.size/1024)} KB${r.has_digest?' · SHA-256':''}${r.cmp<0?' · '+t('Versión anterior: solo se instala si su modelo de datos no es inferior al de este aparato.'):''}</div>
 <button class="b ok big" onclick="fwInstall()">${fwArmed?t('Confirmar: ')+fwWhat(r).toLowerCase()+t(' y reiniciar'):fwWhat(r)}</button>`:''}</div>`;
 if(s.state==='installed')fwWaitReboot()}
async function fwPoll(){clearTimeout(fwT);try{FW=await api('/api/fw/status');if(view==='updates')renderFw();
 if(['checking','downloading'].includes(FW.state))fwT=setTimeout(fwPoll,FW.state==='downloading'?800:1000)}catch(e){if(FW&&FW.state==='downloading')fwT=setTimeout(fwPoll,1500)}}
async function fwCheck(){fwArmed=false;await run(async()=>{FW=await api('/api/fw/check',{});renderFw();fwT=setTimeout(fwPoll,800)})}
async function fwInstall(){if(!fwArmed){fwArmed=true;renderFw();setTimeout(()=>{if(fwArmed){fwArmed=false;if(view==='updates')renderFw()}},8000);return}
 fwArmed=false;await run(async()=>{FW=await api('/api/fw/install?tag='+encodeURIComponent(fwSel),{});renderFw();fwT=setTimeout(fwPoll,800)})}
function fwWaitReboot(){const t0=Date.now();const probe=()=>fetch('/api/state',{cache:'no-store'}).then(r=>{if(r.ok)location.reload();else throw 0}).catch(()=>{if(Date.now()-t0<120000)setTimeout(probe,2000)});setTimeout(probe,6000)}
const VIEWS={home,programs,bells,alarms,datetime,center,updates};
home();setInterval(()=>{if(view==='home')home()},4000);
</script></body></html>)HTML";
