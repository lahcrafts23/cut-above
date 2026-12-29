// The game side: money, rank, streaks, today's cut and sounds. Nothing in Real job uses this.
import {S,save} from './store.js';import {LESSONS,JOBS,CUTS} from '../data/animal.js';import {toast,$} from './ui.js';import {HUNTGEAR,KNIVES} from '../data/hunt.js';import {ITEMS} from '../data/gear.js';
export {HUNTGEAR};export const TOOLS=KNIVES.map(([id,p,d])=>({id,p,d,n:ITEMS[id].name,tool:true}));
export const RANKS=[[0,'Apprentice'],[100,'Shop hand'],[350,'Butcher'],[900,'Head butcher'],[1800,'Shop owner'],[3500,'Master butcher']];
export const rank=(n=S.earned)=>RANKS.filter(r=>n>=r[0]).at(-1),nextRank=()=>RANKS.find(r=>S.earned<r[0]);
// Things to buy. The first group changes how the shop works; handles only change how your knives look.
export const BUY=[{id:'marks',n:'Marked board',p:80,d:'Shows the quarter, half and three-quarter marks when you cut to weight.'},{id:'chairs',n:'A few chairs',p:120,d:'Customers wait twice as long.'},{id:'fridge',n:'Display fridge',p:220,d:'Keeps meat longer, so every piece gives one more portion.'},{id:'sign',n:'Painted sign',p:300,d:'Brings in seven customers a day instead of five.'}];
export const HANDLES=[{id:'',n:'Plain wood',p:0,f:''},{id:'gold',n:'Kauri gold',p:60,f:'hue-rotate(22deg) saturate(1.9) brightness(1.12)'},{id:'green',n:'Forest green',p:90,f:'hue-rotate(100deg) saturate(1.7)'},{id:'blue',n:'Deep blue',p:90,f:'hue-rotate(190deg) saturate(1.8)'},{id:'berry',n:'Berry red',p:150,f:'hue-rotate(325deg) saturate(2.4)'}];
export const has=id=>S.owned.includes(id),handle=()=>HANDLES.find(h=>h.id===S.handle)?.f||'';
export function buy(id){const x=[...BUY,...HANDLES,...TOOLS,...HUNTGEAR].find(b=>b.id===id);if(!x)return;if(x.tool){if(S.tools.includes(id)||S.money<x.p)return;S.money-=x.p;S.tools.push(id);save();sfx('coin');toast(`${x.n}: yours`);return}const h=HANDLES.includes(x);if(h&&(!x.p||has(id))){S.handle=id;save();return}if(has(id)||S.money<x.p)return;S.money-=x.p;S.owned.push(id);if(h)S.handle=id;save();sfx('coin');toast(`${x.n}: yours`)}
export const today=(d=new Date)=>`${d.getFullYear()}-${d.getMonth()+1}-${d.getDate()}`;
const yesterday=()=>{const d=new Date;d.setDate(d.getDate()-1);return today(d)};
export const streak=()=>[today(),yesterday()].includes(S.days.last)?S.days.n:0;
function played(){if(S.days.last===today())return;S.days={n:streak()+1,last:today()}}
export function pay(n){const was=rank()[1];n=Math.round(n);S.money+=n;S.earned+=n;played();save();const now=rank()[1];if(was!==now)setTimeout(()=>{sfx('up');toast(`You are now ${/^[AEIOU]/.test(now)?'an':'a'} ${now.toLowerCase()}!`)},1600);return n}
export const stars=p=>p>=85?3:p>=70?2:p>=50?1:0,starText=n=>'★'.repeat(n)+'☆'.repeat(3-n);
const pieceOf=id=>{const x=LESSONS.flatMap(g=>g.items).find(x=>x.id===id);return x?.cut&&CUTS[x.cut]?x.cut:null};
// A finished job pays, and the piece goes on your shop counter.
export function finished(id,p,daily,hunted,ideal){const s=stars(p);if(hunted){const c=pieceOf(id);if(c){const q=Math.max(1,Math.min(s,hunted.q)),n=1+(s===3)+(ideal?1:0)+(has('fridge')?1:0),k=S.stock[c]||{n:0,q:0};S.stock[c]={n:Math.min(12,k.n+n),q:k.n?Math.round((k.q*k.n+q*n)/(k.n+n)):q};played();save();toast(`${starText(s)} ${CUTS[c].name.split(' (')[0]}: ${n} for the counter${ideal?'':'. A better knife would save more'}`)}else toast(`${starText(s)} Done`);sfx('combo',s*2);return}if(!s){toast('No pay for that one. Have another go.');return}let n=2+JOBS[id].moves.length*s/3+s;const ok=daily&&p>=80&&S.daily!==today();if(ok){n*=2;S.daily=today()}n=pay(n);sfx('coin');toast(`${starText(s)} +$${n}${ok?', double for today’s cut':''}`)}
// One job a day pays double.
export function daily(){const a=LESSONS.flatMap(g=>g.items).filter(x=>x.cut||['belly','hide','boneout','silver','steak'].includes(x.id)).map(x=>x.id),t=today();let h=7;for(const c of t)h=(h*31+c.charCodeAt(0))>>>0;return {id:a[h%a.length],done:S.daily===t}}
// Clean cuts in a row, across jobs.
let run=0;
export function clean(ok,box){if(!ok){run=0;return}run++;if(run<3)return;sfx('combo',run);const e=document.createElement('b');e.className='combo';e.textContent=`${run} clean cuts in a row`;box?.append(e);setTimeout(()=>e.remove(),1500);if(run%5===0){pay(5);setTimeout(()=>toast(`${run} in a row: +$5`),300)}}
// ---- sounds, made on the spot so there is nothing to download
let A=null,noise=null,live=null;
const on=()=>S.sound!==false,ctx=()=>{if(!on())return null;try{A??=new (window.AudioContext||window.webkitAudioContext);if(A.state==='suspended')A.resume();if(!noise){noise=A.createBuffer(1,A.sampleRate*2,A.sampleRate);const d=noise.getChannelData(0);let b=0;for(let i=0;i<d.length;i++){b=.94*b+.06*(Math.random()*2-1);d[i]=b*3.2+(Math.random()*2-1)*.22}}return A}catch{return null}};
function hiss(type,f,q,v){const s=A.createBufferSource(),k=A.createBiquadFilter(),g=A.createGain();s.buffer=noise;s.loop=true;k.type=type;k.frequency.value=f;k.Q.value=q;g.gain.value=v;s.connect(k).connect(g).connect(A.destination);s.start(0,Math.random());return {s,k,g}}
const beep=(f,t,l,v,ty='sine')=>{const o=A.createOscillator(),g=A.createGain();o.type=ty;o.frequency.value=f;g.gain.setValueAtTime(0,t);g.gain.linearRampToValueAtTime(v,t+.008);g.gain.exponentialRampToValueAtTime(.0005,t+l);o.connect(g).connect(A.destination);o.start(t);o.stop(t+l+.02)};
export function sfx(n,k=0){if(!ctx())return;const t=A.currentTime;
 if(n==='coin'){beep(1180,t,.18,.10,'triangle');beep(1760,t+.07,.32,.10,'triangle')}
 else if(n==='combo'){const b=523*2**(Math.min(12,k)/12);beep(b,t,.14,.09,'triangle');beep(b*1.5,t+.08,.2,.09,'triangle')}
 else if(n==='up')[523,659,784,1047].forEach((f,i)=>beep(f,t+i*.11,.35,.1,'triangle'));
 else if(n==='shot'){const h=hiss('lowpass',1400,.4,0);h.g.gain.setValueAtTime(.9,t);h.g.gain.exponentialRampToValueAtTime(.001,t+1.1);h.k.frequency.setValueAtTime(2600,t);h.k.frequency.exponentialRampToValueAtTime(160,t+.8);h.s.stop(t+1.2);beep(70,t,.3,.4)}
 else if(n==='bell'){beep(2093,t,.9,.06);beep(2637,t+.02,.7,.04)}
 else if(n==='bad'){beep(170,t,.25,.16,'triangle');beep(120,t+.09,.3,.16,'triangle')}
 else if(n==='chop'){const h=hiss('lowpass',900,.6,.0);h.g.gain.setValueAtTime(.5,t);h.g.gain.exponentialRampToValueAtTime(.001,t+.13);h.s.stop(t+.16);beep(95,t,.13,.3)}
 else if(n==='wet'){const h=hiss('bandpass',420,1.6,0);h.k.frequency.setValueAtTime(700,t);h.k.frequency.exponentialRampToValueAtTime(220,t+.3);h.g.gain.setValueAtTime(.55,t);h.g.gain.exponentialRampToValueAtTime(.001,t+.34);h.s.stop(t+.36)}}
// A sound that lasts as long as the knife, saw or pull is moving.
export function rubbing(kind,speed){if(!kind){if(live){const l=live;live=null;const t=A.currentTime;l.g.gain.setTargetAtTime(0,t,.03);l.s.stop(t+.2)}return}if(!ctx())return;live??=kind==='saw'?hiss('bandpass',1500,.9,0):kind==='pull'?hiss('bandpass',380,1.2,0):hiss('bandpass',2300,.5,0);const t=A.currentTime,v=Math.min(1,speed*22)*(kind==='saw'?.38:kind==='pull'?.5:.13);live.g.gain.setTargetAtTime(v,t,.02);live.g.gain.setTargetAtTime(0,t+.09,.05)}
