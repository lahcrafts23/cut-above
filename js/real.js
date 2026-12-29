// Real photos beside the steps, and full size with the credit when tapped.
import {REAL,STEP,JOB} from '../data/real.js';import {esc} from './ui.js';
const of=a=>(a||[]).filter(i=>REAL[i]);
const kind=r=>r.animal?`${r.animal}, not a deer`:'Real photo';
const box=a=>a.length?`<div class="real"><p><b>What it really looks like</b></p><div class="rr">${a.map(i=>`<button data-real="${a.join()}" data-at="${i}"><img src="img/real/${i}.webp" alt="${esc(REAL[i].t)}" loading="lazy"><span>${esc(REAL[i].t)}${REAL[i].animal?`<br><small>${esc(kind(REAL[i]))}</small>`:''}</span></button>`).join('')}</div></div>`:'';
export const forStep=(stage,k)=>box(of(STEP[stage+'.'+k]));
export const forJob=id=>box(of(JOB[id]));
export const button=id=>{const a=of(JOB[id]);return a.length?`<button class="rb" data-real="${a.join()}">Real photo${a.length>1?"s":""}</button>`:''};
export const by=r=>`${r.lic==='Public domain'?'Public domain photo':'Photo'} by ${esc(r.by)}${r.lic==='Public domain'?'':`, <a href="${esc(r.lurl)}" target="_blank" rel="noopener">${esc(r.lic)}</a>`}`;
export function open(ids,at){const a=ids.split(',');let k=Math.max(0,a.indexOf(at));const d=document.createElement('dialog');d.className='bigp realp';
 const draw=()=>{const r=REAL[a[k]];d.innerHTML=`<img src="img/real/${a[k]}.webp" alt="${esc(r.t)}"><div class="pad"><h2>${esc(r.t)}</h2>${r.animal?`<p><b>${esc(kind(r))}.</b></p>`:''}<p>${esc(r.see)}</p><p class="sm">${by(r)}. ${r.blur?'Cropped and partly blurred.':'Cropped.'}</p>${a.length>1?`<button class="wide" data-go>Next photo (${k+1} of ${a.length})</button>`:''}<button class="go wide" data-shut>Close</button></div>`};
 d.addEventListener('close',()=>d.remove());d.addEventListener('click',e=>{if(e.target===d||e.target.closest('[data-shut]'))d.close();else if(e.target.closest('[data-go]')){k=(k+1)%a.length;draw();d.querySelector('[data-go]').focus()}});draw();document.body.append(d);d.showModal()}
export const credits=()=>Object.values(REAL).map(r=>`<p><b>${esc(r.t)}:</b> <a href="${esc(r.url)}" target="_blank" rel="noopener">${esc(r.title)}</a>. ${by(r)}. ${r.blur?'Cropped and partly blurred.':'Cropped.'}</p>`).join('');
