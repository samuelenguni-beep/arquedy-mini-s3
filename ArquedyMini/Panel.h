#pragma once
static const char html[] PROGMEM=R"ARQ(<!doctype html><html lang="pt-BR"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Arquedy Mini</title>
<style>
*{box-sizing:border-box}body{margin:auto;padding:20px 16px 60px;background:#09121e;color:#e6f4ff;font:16px system-ui;max-width:710px}
header,nav,.row{display:flex;align-items:center;gap:10px;flex-wrap:wrap}header{justify-content:space-between}h1{font-size:24px;letter-spacing:-.8px}h2{font-size:19px;margin:0 0 14px}small,label,p{color:#aec4d8}section,article{background:#112237;border:1px solid #233c54;border-radius:20px;padding:18px;margin:14px 0}nav{position:sticky;top:0;background:#09121ef0;padding:10px 0;z-index:2;gap:6px}
input,select,button{border:1px solid #385572;border-radius:12px;color:#fff;background:#0c1929;font:inherit;padding:11px;min-width:0}input,select{width:100%;margin:6px 0 13px}button{background:#56ebcb;color:#06221f;font-weight:700;cursor:pointer}nav button,.soft{background:#172c44;color:#c3dfeb;font-size:14px}button.on{color:#061820;background:#56ebcb}b,strong{color:#66f5d3}.row>*{flex:1}label{display:block}#toast{position:fixed;bottom:10px;left:5%;right:5%;text-align:center;padding:10px;border-radius:14px;background:#064a49;z-index:3}#toast:empty{display:none}.face{display:flex;justify-content:center;align-items:center;width:85px;height:70px;background:#06131f;border-radius:18px;gap:13px;position:relative}.face i{width:12px;height:18px;background:#54efed;border-radius:8px}.face:after{content:"";position:absolute;top:47px;width:13px;height:5px;border-bottom:2px solid cyan;border-radius:100%}
table{width:100%;font-size:13px;text-align:center}td,th{padding:6px 1px;border-bottom:1px solid #29415a}#month{display:grid;grid-template-columns:repeat(7,1fr);text-align:center;gap:6px}#month span{padding:6px 0}#month .today{background:#2b5861;border-radius:9px}a{color:#76e2ff}
</style>
<header><h1>Arquedy <b>Mini</b></h1><small>PAINEL LOCAL · VIDA</small></header>
<section id="login"><h2>Conectar ao pet</h2><p>Abra Painel no dispositivo e digite o código exibido.</p><input id="key" type="password" inputmode="numeric" maxlength="10" placeholder="Código do painel"><button id="enter">Entrar</button></section>
<main hidden><nav></nav>
<div data-tab="Hoje"><section><div class="row"><div style="flex:none" class="face"><i></i><i></i></div><div><h2 id="title"></h2><div id="level"></div></div></div><p id="summary"></p><button id="refresh" class="soft">Atualizar</button></section>
<section><h2>Mensagem no display</h2><input id="msg" maxlength="80" placeholder="Oi, Arquedy!"><button id="send">Enviar</button></section>
<section><h2>Conversar com o Arquedy</h2><p>Requer a ponte opcional com Ollama no computador. A pergunta expira em dois minutos.</p><input id="ask" maxlength="140" placeholder="Pergunta curta"><button id="query">Perguntar</button></section><section><h2>Previsão do tempo</h2><p id="forecast">Use coordenadas aproximadas da cidade. Só o navegador as envia ao Open-Meteo ao tocar no botão.</p>
<div class="row"><label>Latitude<input id="lat" inputmode="decimal" placeholder="−90 a 90"></label><label>Longitude<input id="lon" inputmode="decimal" placeholder="−180 a 180"></label></div><button id="weather">Ver previsão e enviar</button> <a href="https://open-meteo.com/">Open-Meteo</a></section></div>
<div data-tab="Pet" hidden><section><h2>Personalidade</h2><form id="pet"><label>Nome<input name="name" maxlength="16" required></label><label>Sarcasmo (%)<input type="number" name="sarcasm" min="0" max="100"></label>
<div class="row"><label>Olhos<select name="size"><option>Pequenos</option><option>Médios</option><option>Grandes</option></select></label><label>Cor<select name="palette"><option>Dinâmica</option><option>Ciano</option><option>Violeta</option><option>Menta</option></select></label></div>
<div class="row"><label>Dormir (hora)<input type="number" min="18" max="23" name="sleep"></label><label>Acordar (hora)<input type="number" min="0" max="11" name="wake"></label></div>
<label>Energia<select name="eco"><option>Mesa</option><option>Portátil</option></select></label>
<label>Avisos do iPhone<select name="notify"><option>Desativados</option><option>Somente categoria</option></select></label>
<button>Salvar pet</button></form></section></div>
<div data-tab="Rotina" hidden>
<section><h2>Tarefas</h2><p id="taskStatus"></p>
<form id="newTask">
<label>O que fazer<input id="taskTitle" maxlength="40" required placeholder="Ex. Conferir o filtro"></label>
<label>Data e hora de Brasília<input id="taskWhen" type="datetime-local" required></label>
<label>Aviso<select id="taskTune"><option>Florir</option><option>Gotas</option><option>Silencioso</option></select></label>
<label>Prioridade<select id="priority"><option>Baixa</option><option selected>Normal</option><option>Alta</option></select></label>
<label>Antecedência em minutos (0 desativa)<input type="number" id="lead" min="0" max="120" value="0" required></label>
<p>Repetir a partir da data escolhida. Deixe vazio para uma vez.</p><div id="week" class="row"></div>
<button>Agendar tarefa</button></form>
<p>O visor mostra o texto sem acentos. Cada aviso toca uma vez.</p>
<div id="taskList"></div><h2>Últimas conclusões</h2><div id="finished"></div></section><section><h2>Metas e horários</h2><form id="routine"><label>Foco diário em minutos<input type="number" name="goal" min="1" max="600"></label><label>Pomodoro<select name="auto"><option>Um ciclo</option><option>Automático com pausas</option></select></label><label>Copos de 250 ml<input name="cups" min="1" max="20" type="number"></label><label>Lembrete de água<select name="water"><option>Desligado</option><option>30 min</option><option>60 min</option><option>90 min</option><option>120 min</option></select></label><div id="alarms"></div><button>Salvar rotina</button></form></section><section><h2>Relógio local</h2><input type="datetime-local" id="date"><button id="clock">Ajustar sem NTP</button><p>UTC−3. A próxima sincronização de rede pode substituir o horário manual.</p><div id="month"></div></section></div>
<div data-tab="Vida" hidden>
<section><h2>Personalidade</h2><table><thead><tr><th>Traço</th><th>DNA</th><th>Atual</th></tr></thead><tbody id="traits"></tbody></table><p id="emotions"></p><p id="season"></p></section>
<section><h2>Carta do dia</h2><p id="mail"></p><p id="best"></p></section>
<section><h2>Minhas regras</h2><p>Uma reação por regra ao dia. Respeita sono, foco e alarmes. CPU e MQTT exigem a VPS configurada.</p><form id="rules"><div id="slots"></div><button>Salvar regras</button></form></section>
<section><h2>Saúde do dispositivo</h2><p id="metrics"></p></section></div>
<div data-tab="Dados" hidden><section><h2>Atividade • últimos 30 dias</h2><table><thead><tr><th>Data</th><th>Foco</th><th>Séries</th><th>Vitórias</th><th>Copos</th></tr></thead><tbody id="days"></tbody></table><h2 style="margin-top:20px">Treinos recentes</h2><table><tbody id="workouts"></tbody></table><p id="records"></p></section>
<section><h2>Backup</h2><p>Arquivo de progresso e personalidade, sem dados de Wi-Fi. A restauração substitui o progresso e reinicia o pet.</p><button id="save">Baixar cópia</button><input id="file" type="file" accept=".arq"><button id="restore" class="soft">Restaurar cópia</button></section></div>
<div data-tab="Sistema" hidden><section><h2>Diagnóstico</h2><p id="diag"></p></section><section><h2>Rede Wi-Fi</h2><p>Use somente em rede privada de confiança. A conexão local usa HTTP.</p><form id="net"><input name="ssid" maxlength="32" placeholder="Rede 2,4 GHz" required><input type="password" name="pass" minlength="8" maxlength="63" autocomplete="new-password" placeholder="Senha" required><button>Salvar e reiniciar</button></form></section>
<section id="ota"><h2>Atualização</h2><p id="otaInfo"></p><input type="file" id="bin" accept=".bin"><button id="flash">Enviar firmware</button></section></div></main>
<div id="toast"></div>
<script>
const $=id=>document.getElementById(id),tabs=[...document.querySelectorAll('[data-tab]')];let key='',timeout;
function toast(s){$('toast').textContent=s;clearTimeout(timeout);timeout=setTimeout(()=>$('toast').textContent='',4800)}
window.onunhandledrejection=e=>toast(e.reason.message);
for(let t of tabs){let b=document.createElement('button');b.textContent=t.dataset.tab;b.onclick=()=>{tabs.forEach(a=>a.hidden=a!==t);document.querySelectorAll('nav button').forEach(a=>a.classList.toggle('on',a===b))};document.querySelector('nav').append(b)}
document.querySelector('nav button').click();
async function api(url,args={}){
 let r=await fetch('/'+url,{method:'POST',headers:{'X-Arq':key},body:args instanceof FormData?args:new URLSearchParams(args)});
 let a=await r.text();if(!r.ok)throw Error(a||'Sem resposta');return a
}
for(let i=0;i<3;i++)$('alarms').insertAdjacentHTML('beforeend','<article><label>Alarme '+(i+1)+'<input type="time" name="time'+i+'" required></label><input name="note'+i+'" maxlength="20"><select name="on'+i+'"><option>Desligado</option><option>Ligado</option></select></article>');
const fmt=d=>d?new Date(d*86400000).toLocaleDateString('pt-BR',{timeZone:'UTC'}):'Sem data';
function table(id,rows){$(id).replaceChildren();for(let a of rows){let tr=$(id).insertRow();for(let v of a)tr.insertCell().textContent=v}}
const weekdays=['Dom','Seg','Ter','Qua','Qui','Sex','Sáb'];
weekdays.forEach((d,i)=>$('week').insertAdjacentHTML('beforeend','<label>'+d+'<input type="checkbox" value="'+(1<<i)+'"></label>'));
let revision;
function renderTasks(s){
 revision=s.revision;
 $('taskStatus').textContent=s.agendaError?'Falha na memória da agenda. Verifique a placa.':s.tasks.length+'/12 tarefas. '+(s.clockOK?'':'Ajuste o relógio abaixo antes de agendar.');
 $('taskList').replaceChildren();
 $('finished').replaceChildren();
 s.finished.forEach(([at,name])=>{
   const p=document.createElement('p');p.textContent=new Date(at*1000).toLocaleString('pt-BR',{timeZone:'America/Sao_Paulo'})+' · '+name;
   $('finished').append(p)
 });
 s.tasks.forEach(([stamp,title,tune,priority,days,lead],i)=>{
   const row=document.createElement('article'),label=document.createElement('p'),del=document.createElement('button');
   label.textContent=title+' · '+new Date(stamp*1000).toLocaleString('pt-BR',{timeZone:'America/Sao_Paulo',dateStyle:'short',timeStyle:'short'})+' · '+$('taskTune').options[tune].text;
   label.textContent+=' · '+$('priority').options[priority].text+' · '+(days?weekdays.filter((d,k)=>days&(1<<k)).join(' '):'Uma vez')+(lead?' · '+lead+' min antes':'')+(stamp*1000<Date.now()?' · ATRASADA':'');
   del.textContent=days?'Excluir série':'Excluir';
   del.onclick=async()=>{
     if(!confirm((days?'Excluir toda a série de ':'Excluir ')+title+'?'))return;
     toast(await api('task',{revision:s.revision,remove:i}));await refresh(false)
   };
   row.append(label,del);$('taskList').append(row)
 })
}
$('newTask').onsubmit=async e=>{
 e.preventDefault();
 const title=$('taskTitle').value.normalize('NFD').replace(/[\u0300-\u036f]/g,'').trim();
 toast(await api('task',{revision,title,when:$('taskWhen').value,tune:$('taskTune').selectedIndex,priority:$('priority').selectedIndex,lead:$('lead').value,days:[...document.querySelectorAll('#week :checked')].reduce((mask,c)=>mask|Number(c.value),0)}));
 $('newTask').reset();await refresh(false)
};
const triggers=['Desligada','Na hora','Sexta a partir de','Tarefas feitas','Horas sem interação','Temperatura externa ≥ °C','Sinal MQTT','CPU da VPS ≥ %','São Paulo venceu hoje'];
const effects=['Comemorar com som','Preocupação','Sono','Risada com som','Carinho'];
const limits=[[0,0],[0,23],[0,23],[1,12],[1,24],[0,60],[0,0],[1,100],[0,0]];
function renderRules(rows){
 $('slots').replaceChildren();
 rows.forEach(([t,v,e],i)=>{
  const block=document.createElement('article');
  function field(label,name,options,value){
   const el=document.createElement(options?'select':'input'),l=document.createElement('label');
   l.textContent=label;el.name=name+i;
   if(options)options.forEach((s,j)=>el.add(new Option(s,j)));
   else {el.type='number';el.required=true}
   el.value=value;l.append(el);block.append(l);return el
  }
  const trigger=field('Quando','t',triggers,t),val=field('Valor','v',null,v);
  field('Reação','e',effects,e);
  function range(){
   const [lo,hi]=limits[trigger.value];val.min=lo;val.max=hi;
   val.value=Math.min(hi,Math.max(lo,Number(val.value)));val.parentNode.hidden=hi===0
  }
  trigger.onchange=range;range();$('slots').append(block)
 })
}
async function readLife(){
 const p=JSON.parse(await api('vida'));
 const names=['Curiosidade','Paciência','Sociabilidade','Brincadeira','Sensibilidade'];
 table('traits',p.traits.map((r,i)=>[names[i],...r]));
 const [a,b,c,points,medals,slot]=p.stats;
 $('emotions').textContent='Irritação '+a+' · Afeto '+b+' · Tédio '+c;
 $('season').textContent='Mês atual '+points+' / 15 pontos · Medalhas '+(['Jan','Fev','Mar','Abr','Mai','Jun','Jul','Ago','Set','Out','Nov','Dez'].filter((_,i)=>medals&(1<<i)).join(', ')||'nenhuma');
 $('mail').textContent=p.letter||'Aguardando relógio';
 $('best').textContent=slot<0?'Aprendendo seus horários de foco…':'Mais focos concluídos entre '+slot*4+'h e '+(slot+1)*4+'h nos últimos sete dias.';
 const [ram,ms,writes,error,age]=p.health;
 $('metrics').textContent='Menor heap livre observado '+ram+' B · Desenho mais lento '+ms+' ms · Gravações de personalidade '+writes+(error?' · Erro de gravação':'')+' · VPS '+(age<0?'sem sincronização nesta sessão':age+' s desde a sincronização');
 renderRules(p.rules)
}
$('rules').onsubmit=async e=>{e.preventDefault();toast(await api('vida',{write:1,...Object.fromEntries(new FormData(e.target))}));await readLife()};
async function refresh(fill){
 let s=JSON.parse(await api('state'));renderTasks(s);$('login').hidden=true;document.querySelector('main').hidden=false;
 $('title').textContent=s.name;$('level').textContent='Nível '+(1+Math.floor(s.xp/100))+' • '+s.xp+' XP';
 $('summary').textContent=s.stats;$('diag').textContent=s.diag;$('records').textContent=s.records;
 table('days',s.days.map(([d,...x])=>[fmt(d),...x]));table('workouts',s.log.map(([d,t,n])=>[fmt(d),Math.floor(t/60)+' min '+t%60+' s',n+' séries']));
 $('otaInfo').textContent=s.ota?'No pet, em Painel WiFi, segure o segundo controle por 3 s. Envie apenas o .ino.bin da mesma placa em até 60 s.':'Sem segunda partição de aplicativo. Atualize pelo USB.';$('flash').disabled=!s.ota;
 if(fill)await readLife();
 if(fill)for(let c of document.querySelectorAll('[name]'))if(c.name in s){if(c.tagName==='SELECT')c.selectedIndex=s[c.name];else c.value=s[c.name]}
}
$('enter').onclick=()=>{key=$('key').value;refresh(true)};$('refresh').onclick=()=>refresh(true);
for(let id of ['pet','net','routine'])$(id).onsubmit=async e=>{e.preventDefault();let o={};for(let c of e.target.elements)if(c.name)o[c.name]=c.tagName==='SELECT'?c.selectedIndex:c.value;toast(await api(id,o));if(id!=='net')await refresh(true)};
$('query').onclick=async()=>toast(await api('ask',{text:$('ask').value}));
$('send').onclick=async()=>toast(await api('msg',{text:$('msg').value}));
$('clock').onclick=async()=>{toast(await api('clock',{date:$('date').value}));await refresh(false)};
let now=new Date();$('date').value=new Date(+now-now.getTimezoneOffset()*60000).toISOString().slice(0,16);
function calendar(){let v=new Date($('date').value);if(!isFinite(v))return;let m=v.getMonth(),y=v.getFullYear(),d=new Date(y,m,1);$('month').innerHTML=['D','S','T','Q','Q','S','S'].map(x=>'<span>'+x+'</span>').join('')+'<span></span>'.repeat(d.getDay());while(d.getMonth()===m){$('month').insertAdjacentHTML('beforeend','<span class="'+(v.getDate()===d.getDate()?'today':'')+'">'+d.getDate()+'</span>');d.setDate(d.getDate()+1)}}
calendar();$('date').onchange=calendar;
function coordinate(id,max){
 const raw=$(id).value.trim().replace(',','.').replace('−','-');
 const value=Number(raw);
 if(!raw || !Number.isFinite(value) || Math.abs(value)>max)throw Error('Confira a latitude e a longitude.');
 return value.toFixed(3);
}
$('weather').onclick=async()=>{
 const params=new URLSearchParams({latitude:coordinate('lat',90),longitude:coordinate('lon',180),
   current:'temperature_2m',daily:'temperature_2m_max,temperature_2m_min,precipitation_probability_max',forecast_days:'2',timezone:'auto'});
 const response=await fetch('https://api.open-meteo.com/v1/forecast?'+params);
 if(!response.ok)throw Error('Previsão indisponível');
 const w=await response.json(),d=w.daily;
 const t='Agora '+Math.round(w.current.temperature_2m)+' C. Amanha '+Math.round(d.temperature_2m_min[1])+' a '+Math.round(d.temperature_2m_max[1])+' C. Chuva '+d.precipitation_probability_max[1]+'%';
 $('forecast').textContent=t;toast(await api('msg',{text:t}))
};
$('save').onclick=async()=>{let a=document.createElement('a');a.href=URL.createObjectURL(new Blob([await api('backup')]));a.download='Arquedy-vida.arq';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),8000)};
$('restore').onclick=async()=>{let f=$('file').files[0];if(f&&f.size<4096&&confirm('Substituir o progresso e reiniciar?'))toast(await api('restore',{data:await f.text()}))};
$('flash').onclick=async()=>{let f=$('bin').files[0];if(f&&confirm('Gravar o firmware e reiniciar?')){let form=new FormData();form.append('firmware',f);toast(await api('update',form))}};
</script></html>)ARQ";
