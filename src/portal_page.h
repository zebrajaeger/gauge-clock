#pragma once

static const char portalPage[] = R"PORTAL(<!doctype html>
<html lang="de"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Gauge Clock WLAN</title><style>
body{font:16px system-ui,sans-serif;margin:1.2rem auto;padding:0 1rem;max-width:34rem;background:#f3f5f7;color:#142536}
button,input{font:inherit;box-sizing:border-box;padding:.8rem;width:100%;margin:.4rem 0}button{cursor:pointer}
label{display:block;margin-top:1rem}ul{padding:0;list-style:none}li button{text-align:left;background:white;border:1px solid #bac6ce;border-radius:.4rem}
#status{padding:1rem;background:#fff;border-radius:.5rem;overflow-wrap:anywhere}small{display:block}
</style></head><body><h1>Gauge Clock · WLAN</h1><p>Netz auswählen oder eigene SSID eingeben. Das Setup-Netz hat keinen Internetzugang.</p>
<button id="scan" type="button">WLANs erneut suchen</button><p id="scanStatus" role="status"></p><ul id="networks"></ul>
<form id="setup"><label for="ssid">SSID (auch versteckte Netze)</label><input id="ssid" name="ssid" maxlength="32" required autocomplete="off">
<label for="password">WLAN-Passwort (leer für offene Netze)</label><input id="password" name="password" type="password" autocomplete="new-password">
<label><input id="show" type="checkbox" style="width:auto"> Passwort anzeigen</label>
<button id="connect" type="submit">Verbinden und speichern</button></form><p id="status" role="status" aria-live="polite">Bereit</p>
<small>Manueller Zugang: http://192.168.4.1 · Zugangsdaten werden erst nach erfolgreicher Verbindung gespeichert.</small>
<script>
const token='__PORTAL_TOKEN__';
let selectedHex='';
const byId=id=>document.getElementById(id);
const headers={'Content-Type':'application/x-www-form-urlencoded','X-Portal-Token':token};
async function request(path,options){const r=await fetch(path,{cache:'no-store',...options});const data=await r.json();if(!r.ok)throw new Error(data.message||'Anfrage fehlgeschlagen');return data;}
async function networks(){try{const data=await request('/api/networks');byId('scanStatus').textContent=data.message;
byId('networks').replaceChildren();for(const n of data.networks){const li=document.createElement('li'),b=document.createElement('button');
const label=new TextDecoder('utf-8').decode(Uint8Array.from(n.hex.match(/../g)||[],h=>parseInt(h,16)));
b.type='button';b.textContent=label+' · '+n.rssi+' dBm · '+(n.supported?(n.open?'offen':'geschützt'):'nicht unterstützt');b.disabled=!n.supported;
b.onclick=()=>{byId('ssid').value=label;selectedHex=n.hex;byId('password').focus();};li.append(b);byId('networks').append(li);}}
catch(e){byId('scanStatus').textContent='Scan nicht erreichbar; manuelle SSID bleibt möglich.';}}
byId('ssid').oninput=()=>{selectedHex='';};byId('show').onchange=()=>{byId('password').type=byId('show').checked?'text':'password';};
byId('scan').onclick=async()=>{try{await request('/api/scan',{method:'POST',headers,body:''});await networks();}catch(e){byId('scanStatus').textContent=e.message;}};
byId('setup').onsubmit=async e=>{e.preventDefault();const body=new URLSearchParams();
if(selectedHex)body.set('ssid_hex',selectedHex);else body.set('ssid',byId('ssid').value);body.set('password',byId('password').value);
try{const data=await request('/api/connect',{method:'POST',headers,body:body.toString()});byId('status').textContent=data.message;byId('password').value='';}
catch(error){byId('status').textContent=error.message;}};
async function status(){try{const d=await request('/api/status');byId('status').textContent=d.message;byId('connect').disabled=d.busy;byId('scan').disabled=d.busy;
if(d.state==='connected')byId('status').textContent='Gespeichert. Setup schließt in 10 Sekunden. Zum Heim-WLAN zurückwechseln.';}
catch(e){byId('status').textContent='Setup nicht erreichbar. Nach erfolgreichem Speichern zum Heim-WLAN wechseln; sonst Setup-Netz erneut verbinden.';}}
networks();status();setInterval(status,2000);setInterval(networks,5000);
</script></body></html>)PORTAL";
