// "Learn every cut": meet it, watch it come off, do it yourself. Plus the naming quiz, which sits under Questions.
import {S,save} from './store.js';import {FIRST,WORDS,LESSONS,JOBS,CUTS as MEAT,LINE as CUTS,I,A} from '../data/animal.js';
import {ITEMS,choices,canSaw} from '../data/gear.js';import {$,esc,mix,pic,maskOf} from './ui.js';import {strip,drawLift} from './work.js';
const ALL=LESSONS.flatMap(g=>g.items),find=id=>ALL.find(x=>x.id===id),nameOf=x=>x.name||(x.cut?MEAT[x.cut].name:JOBS[x.id].name);
const L=()=>S.learn||(S.learn={did:[],named:[],first:false});
export function done(id){if(id==='neckjoint')id='neckbone';const l=L();if(!l.did.includes(id))l.did.push(id);save()}
export const progress=()=>({n:ALL.filter(x=>L().did.includes(x.id)).length,all:ALL.length});
const state=x=>L().did.includes(x.id)?'Done':'';
export const after=id=>{const n=ALL[ALL.indexOf(find(id==='neckjoint'?'neckbone':id))+1];return n&&{id:n.id,name:nameOf(n)}};
export function list(){const p=progress(),nx=ALL.find(x=>!state(x));return `<div class="pad"><a href="#butcher">Butchering</a><h1 style="margin-top:8px">Learn every cut</h1><p class="sm"><b>${A.name}</b> · <a href="#animals">Change animal</a></p><p>Start here if you have never done this. Each cut shows you what it is, how it comes off, and lets you do it yourself.</p>
 <div class="prog" style="margin-bottom:6px"><i style="width:${p.n/p.all*100}%"></i></div><p class="sm">${p.n} of ${p.all} done</p>
 <div class="list"><a class="btn${L().first?'':' go'}" href="#first"><span><b>Never seen a dead animal?</b><br><small style="color:inherit">What to expect, and the words you need</small></span></a>${L().first&&nx?`<a class="btn go" href="#cut-${nx.id}"><span><b>Next: ${esc(nameOf(nx))}</b></span></a>`:''}</div>
 ${LESSONS.map(g=>`<h2>${g.g}</h2><div class="list">${g.items.map(x=>`<a class="btn cl" href="#cut-${x.id}"><img src="${I}th/${x.piece||JOBS[x.id].end}.webp" alt="" width="64" height="48" loading="lazy"><span class="grow"><b>${esc(nameOf(x))}</b>${x.aka?`<br><small>${esc(x.aka)}</small>`:''}</span><span class="tag">${state(x)}</span></a>`).join('')}</div>`).join('')}</div>`}
export function first(){return `<div class="stage"><div id="fp"></div></div><div class="pad"><a href="#learn">All cuts</a><div id="fb"></div></div>`}
let card=0;
export function firstCard(){if(!$('fb'))return;const n=FIRST.length+1,w=card===n-1,c=FIRST[card];$('fp').parentElement.hidden=w;if(!w)pic($('fp'),c[2]);
 $('fb').innerHTML=`<div class="prog" style="margin:8px 0 12px"><i style="width:${(card+1)/n*100}%"></i></div>${w?`<h2>Words you will hear</h2><dl class="words">${WORDS.map(([a,b])=>`<dt>${a}</dt><dd>${b}</dd>`).join('')}</dl>`:`<h2>${esc(c[0])}</h2><p class="how">${esc(c[1])}</p>`}<div class="row"><button data-fc="-1" ${card?'':'disabled'}>Back</button><button class="go grow" data-fc="1">${w?'Start with the first cut':'Next'}</button></div>`}
export function lesson(id){if(id==='neckjoint')id='neckbone';const x=find(id);if(!x)return list();
 const job=JOBS[id==='neckbone'&&!canSaw(S.kits.home)?'neckjoint':id],c=CUTS[id==='neckbone'&&!canSaw(S.kits.home)?'neckjoint':id],K=choices(c,S.kits[c.kit]),m=x.cut&&MEAT[x.cut],i=ALL.indexOf(x),nx=ALL[i+1];
 return `<div class="pad"><a href="#learn">All cuts</a><h1 style="margin-top:8px">${esc(nameOf(x))}</h1>${x.aka?`<p><b>Also called:</b> ${esc(x.aka)}</p>`:''}</div>
 ${x.piece?`<div class="stage"><div data-pic="${x.piece}"></div></div>`:''}<div class="pad"><dl class="words"><dt>What it is</dt><dd>${esc(x.what||m.where)}</dd>${x.you?`<dt>On your own body</dt><dd>${esc(x.you)}</dd>`:''}<dt>What it looks like</dt><dd>${esc(x.looks)}</dd><dt>What it is for</dt><dd>${esc(x.use)}</dd></dl></div>
 ${x.on?`<div class="stage"><div data-pic="${x.on[0]}" data-part="${x.on[1]}"></div></div><div class="pad" style="padding-bottom:0"><p class="sm">Lit up: where it is on the ${A.the}.</p></div>`:''}
 <div class="pad"><h2>How to do it</h2><p><b>Use:</b> ${esc(ITEMS[K.best||c.best].name.toLowerCase())}. ${esc(K.best?K.why:c.why)}</p><button class="go wide" data-one="${id}">Do it yourself</button></div>
 ${job.moves.map((v,k)=>`<div class="mv"><div class="stage"><div data-mv="${job===JOBS.neckjoint?'neckjoint':id}.${k}"></div></div><div class="pad"><p class="sm step"><b>Move ${k+1} of ${job.moves.length}</b> · ${esc(v.from)}</p><h3>${esc(v.t)}</h3><p>${esc(v.say)}</p>${v.hand?`<p><b>Other hand:</b> ${esc(v.hand)}</p>`:''}${v.see?`<p><b>You should see:</b> ${esc(v.see)}</p>`:''}${v.lift?'<button data-watch>Watch it</button>':''}</div></div>`).join('')}
 <div class="pad"><p><b>It should feel like:</b> ${esc(c.feel)}</p><p><b>Watch out:</b> ${esc(c.avoid)}</p><p><b>Then:</b> ${esc(c.next)}</p>
 ${m?`<div class="card"><h3>After it is off</h3><p><b>Trim:</b> ${esc(m.trim)}</p><p><b>Grain:</b> ${esc(m.grain)}</p><p><b>Bone:</b> ${esc(m.bone)}</p><p><b>Ageing:</b> ${esc(m.age)}</p></div>`:''}
 <div class="list"><button class="go" data-one="${id}" style="justify-content:center">Do it yourself</button>${nx?`<a class="btn" href="#cut-${nx.id}" style="justify-content:center">Next: ${esc(nameOf(nx))}</a>`:''}</div></div>`}
// ---- naming
let Q=null;
const PIECES=ALL.filter(x=>x.cut);
export function names(){Q={left:mix(PIECES),n:PIECES.length,ok:0,miss:0,x:null};return `<div class="split"><div class="stage" id="qp"></div><div class="pad"><a href="#quiz">Questions</a><div id="qb"></div></div></div>`}
export async function question(){if(!Q||!$('qb'))return;const x=Q.left[0];if(!x){$('qp').hidden=true;$('qb').innerHTML=`<h1>All named</h1><p>${Q.miss?`You missed ${Q.miss} on the way, and got every one in the end.`:'You knew every one first time.'}</p><div class="list"><button class="go" data-names style="justify-content:center">Go again</button></div>`;return}
 if(Q.x!==x){Q.x=x;Q.pick=null;const near=mix(ALL.filter(y=>y!==x&&y.piece&&y.piece!==x.piece&&nameOf(y)!==nameOf(x)&&(x.cut?y.cut:true)));Q.o=mix([x,...near.slice(0,3)]);Q.on=x.on&&Math.random()<.5}
 const p=Q.pick,right=p===x,g=Q.on;
 $('qb').innerHTML=`<div class="prog" style="margin:8px 0"><i style="width:${Q.ok/Q.n*100}%"></i></div><h2>${p?right?'Right':'Not that one':g?'What is the lit part called?':esc(x.q||'What is this called?')}</h2>${p?`<p class="how"><b>${esc(nameOf(x))}.</b> ${esc(x.looks)}</p>${x.you?`<p><b>On your own body:</b> ${esc(x.you)}</p>`:''}${right?'':`<p>You said ${esc(nameOf(p).toLowerCase())}. This one will come round again.</p>`}<button class="go wide" data-qn>Next</button>`:`<div class="opts">${Q.o.map((o,i)=>`<button data-qa="${i}">${esc(nameOf(o))}</button>`).join('')}</div>`}`;
 const e=await pic($('qp'),g?x.on[0]:x.piece);if(g)light(e,x.on)}
async function light(p,[n,k]){if(k>0)return maskOf(p,n,k,'#ffd45e',.45);return maskOf(p,n,[6,8,9,10,11],'#ffd45e',.45)}
export function ready(){card=0;firstCard();question();const io=new IntersectionObserver(es=>es.forEach(async e=>{if(!e.isIntersecting)return;io.unobserve(e.target);const d=e.target,D=d.dataset;if(D.pic){const p=await pic(d,D.pic);if(D.part)light(p,[D.pic,+D.part])}else still(d)}),{rootMargin:'300px'});
 document.querySelectorAll('[data-pic],[data-mv]').forEach(d=>{d.style.aspectRatio='4/3';d.style.maxWidth='900px';d.style.margin='auto';io.observe(d)})}
const sm=p=>'M'+p.map(q=>`${(q[0]*400).toFixed(1)} ${(q[1]*300).toFixed(1)}`).join('L');
async function still(d){const [id,k]=d.dataset.mv.split('.'),v=JOBS[id].moves[k],p=await pic(d,v.img||'meat'),z=v.zoom?.[2]||1;if(v.zoom){const o=t=>Math.max(0,Math.min(1,(t*z-.5)/(z-1)));p.style.transformOrigin=`${o(v.zoom[0])*100}% ${o(v.zoom[1])*100}%`;p.style.transform=`scale(${z})`}
 if(v.lift){p.querySelector('img').style.visibility='hidden';const c=document.createElement('canvas');p.append(c);const im=await strip(v.lift).catch(()=>null);if(im){d.lift=im;drawLift(c,im,0)}}
 const P=v.pts,a=P.at(-1),b=P.at(-2)||a,t=Math.atan2((a[1]-b[1])*300,(a[0]-b[0])*400),q=n=>`${(a[0]*400-13/z*Math.cos(t+n)).toFixed(1)} ${(a[1]*300-13/z*Math.sin(t+n)).toFixed(1)}`,w=n=>(n/z).toFixed(1);
 p.insertAdjacentHTML('beforeend',`<svg viewBox="0 0 400 300" aria-hidden="true">${v.do==='tap'?`<circle cx="${a[0]*400}" cy="${a[1]*300}" r="${w(20)}" fill="none" stroke="#ffd45e" stroke-width="${w(4)}"/>`:v.do==='pull'?`<path d="${sm(P)}M${q(.5)}L${(a[0]*400).toFixed(1)} ${(a[1]*300).toFixed(1)}L${q(-.5)}" fill="none" stroke="#5dd39a" stroke-width="5" stroke-linecap="round" stroke-linejoin="round"/>`:`<path d="${sm(P)}" fill="none" stroke="#1a0506" stroke-opacity=".6" stroke-width="${w(6)}"/><path d="${sm(P)}" fill="none" stroke="#ffd45e" stroke-width="${w(3)}" stroke-dasharray="${w(7)} ${w(5)}"/><circle cx="${P[0][0]*400}" cy="${P[0][1]*300}" r="${w(6)}" fill="#5dd39a" stroke="#35090e" stroke-width="${w(2)}"/>`}</svg>`)}
function watch(b){const d=b.closest('.mv').querySelector('[data-mv]'),c=d.querySelector('canvas'),s=d.querySelector('svg');if(!d.lift||d.on)return;d.on=true;s.style.opacity=0;const t0=performance.now(),f=t=>{if(!c.isConnected)return;const k=Math.min(1,(t-t0)/1800);drawLift(c,d.lift,k);if(k<1)requestAnimationFrame(f);else setTimeout(()=>{d.on=false;drawLift(c,d.lift,0);s.style.opacity=1},1500)};requestAnimationFrame(f)}
export function click(d,b){if('fc'in d){card+=+d.fc;if(card>FIRST.length){L().first=true;save();location.hash='cut-bung';return true}card=Math.max(0,card);firstCard();scrollTo(0,0);return true}
 if('watch'in d){watch(b);return true}
 if('names'in d){Q={...Q,left:mix(PIECES),n:PIECES.length,ok:0,miss:0,x:null};$('qp').hidden=false;question();return true}
 if('qa'in d){Q.pick=Q.o[+d.qa];question();return true}
 if('qn'in d){const x=Q.left.shift(),ok=Q.pick===x;if(ok){Q.ok++;const l=L();if(!l.named.includes(x.id))l.named.push(x.id);save();}else{Q.miss++;Q.left.splice(Math.min(3,Q.left.length),0,x)}Q.x=null;question();scrollTo(0,0);return true}
 return false}
