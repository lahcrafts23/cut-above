// Does one butchering job for real: every move, from the side you would work from.
// Cuts leave an open cut behind, pulls lift the meat with your finger, and a bad cut has to be put right.
import {S} from './store.js';import {JOBS,LINE as CUTS,HARM,TROUBLE,VIEWS,I,A,tx,PIECES,LESSONS,CUTS as MEAT,STAGES} from '../data/animal.js';
import * as Fun from './fun.js';import {ITEMS,choices} from '../data/gear.js';import {judge,wound,close,trimmer} from './harm.js';import {esc,mix,pic,maskOf,$} from './ui.js';
export const grams=g=>g>=1000?`${(g/1000).toFixed(1)} kg`:`${Math.round(g/10)*10} g`;
const SAWS={bonesaw:[.3,.255],foldsaw:[.12,.13]};
// Two tools have no cut-out of their own, so they borrow the closest one.
export const look=t=>({paring:'boning',recip:'foldsaw'})[t]||t;
const sv=p=>p.map(([x,y])=>[x*400,y*300]),path=p=>'M'+p.map(q=>q.map(n=>n.toFixed(1)).join(' ')).join('L');
const dist=(a,b)=>Math.hypot(a[0]-b[0],(a[1]-b[1])*.75),length=p=>p.reduce((s,q,i)=>i?s+dist(q,p[i-1]):0,0);
const smooth=p=>{if(p.length<3)return p;const o=[];for(let i=0;i<p.length-1;i++){const a=p[i-1]||p[i],b=p[i],c=p[i+1],d=p[i+2]||c;for(let k=0;k<8;k++){const t=k/8,f=j=>.5*(2*b[j]+(c[j]-a[j])*t+(2*a[j]-5*b[j]+4*c[j]-d[j])*t*t+(3*b[j]-a[j]-3*c[j]+d[j])*t*t*t);o.push([f(0),f(1)])}}o.push(p.at(-1));return o};
export const resample=(p,n=48)=>{const d=[0];for(let i=1;i<p.length;i++)d.push(d[i-1]+dist(p[i],p[i-1]));const T=d.at(-1)||1e-6,o=[];let j=0;for(let i=0;i<=n;i++){const t=T*i/n;while(j<d.length-2&&d[j+1]<t)j++;const k=(t-d[j])/((d[j+1]-d[j])||1);o.push([p[j][0]+(p[j+1][0]-p[j][0])*k,p[j][1]+(p[j+1][1]-p[j][1])*k])}return o};
export function rate(mine,ideal){const a=resample(mine),b=resample(ideal),g=(p,q)=>p.reduce((s,u)=>s+Math.min(...q.map(w=>dist(u,w))),0)/p.length;return Math.round(Math.max(0,Math.min(100,100-(Math.max(g(a,b),g(b,a))-.012)*900)))}
// Each strip is a stack of 4:3 frames.
const frames=im=>Math.max(2,Math.round(im.height/(im.width*.75)));const strips={};
export const strip=n=>strips[n]??=new Promise((ok,no)=>{const i=new Image;i.onload=()=>ok(i);i.onerror=()=>{delete strips[n];no(Error(n))};i.src=`${I}lift/${n}.webp`});
// Draws the lift at u (0 = still on, 1 = right off), blending between frames.
export function drawLift(c,im,u){const x=c.getContext('2d'),w=im.width,FRAMES=frames(im),h=im.height/FRAMES,f=Math.max(0,Math.min(1,u))*(FRAMES-1),i=Math.min(FRAMES-2,Math.floor(f)),k=f-i;if(c.width!==w){c.width=w;c.height=h}x.globalAlpha=1;x.globalCompositeOperation='source-over';x.clearRect(0,0,w,h);x.globalAlpha=1-k;x.drawImage(im,0,i*h,w,h,0,0,w,h);if(k>.01){x.globalAlpha=k;x.globalCompositeOperation='lighter';x.drawImage(im,0,(i+1)*h,w,h,0,0,w,h)}x.globalAlpha=1;x.globalCompositeOperation='source-over'}
// The piece each job is about, and how to spot it on the whole animal.
const SPOT={bung:[[],'Under the tail, at the very back.'],belly:[[],'The belly, between the front and back legs.'],gutout:[[],'Inside the open belly.'],breast:[[],'The breastbone runs between the front legs.'],hide:[[],'Start at the back legs and work forward.'],shoulder:[[2,3],'The top of the front leg.'],loin:[[5],'The long strip along the back, right beside the spine.'],tender:[[12],'Inside, under the spine, near the back legs.'],neck:[[1],'Between the head and the shoulder.'],neckbone:[[28],'The bones up the middle of the neck.'],neckjoint:[[28],'The bones up the middle of the neck.'],flank:[[7],'The soft side, between the last rib and the back leg.'],ribs:[[4],'The meat over the rib cage.'],haunch:[[6,8,9,10,11],'The whole back leg.'],topside:[[10],'The inside of the back leg.'],rump:[[6],'The top of the back leg, by the tail.'],knuckle:[[9],'The front of the thigh, above the knee.'],silverside:[[8],'The back of the thigh.'],shank:[[11],'The lower back leg, like your calf.'],fshank:[[3],'The lower front leg, like your forearm.'],boneout:[[2],'The top of the front leg.'],silver:[[5],'The long strip along the back, right beside the spine.'],steak:[[5],'The long strip along the back, right beside the spine.']};
const HAUNCH=[41,76,-12],FORE=[-36,74,-14],LOIN=[0,97,-7],HOME={topside:[42,78,-4],rump:[44,94,-10],knuckle:[31,70,-12],silverside:[50,74,-12],shank:[45,45,-10],fshank:[-37,46,-12],boneout:FORE,silver:LOIN,steak:LOIN};
const viewOf=v=>VIEWS[v?.img]||VIEWS[v?.lift],apart=(a,b)=>Math.acos(Math.min(1,a.d.reduce((s,x,i)=>s+x*b.d[i],0)))*180/Math.PI;
let Find=null;
// Which of the two searches this move needs: 'deer' = find the piece on the whole animal, 'turn' = turn and zoom to the right view.
function hunts(w){if(w.fast>1)return[];const v=viewOf(mv()),p=w.m&&viewOf(w.j.moves[w.m-1]);if(!w.m)return HOME[w.id]?v?['deer','turn']:['deer']:v?['turn']:[];return v&&p&&apart(v,p)>30?['turn']:[]}
// A small map of the whole deer, with where you are working marked on it.
function where(){const w=J,v=mv(),V=viewOf(v);let x,y,W;if(HOME[w.id]){[x,y]=HOME[w.id];W=V?Math.min(V.w,60):40}else if(V){const [a,b,k]=v.zoom||[.5,.5,1],g=t=>k>1?Math.max(0,Math.min(1,(t*k-.5)/(k-1)))*(1-1/k)+.5/k:.5,f=V.d,u=V.u,r=[f[1]*u[2]-f[2]*u[1],f[2]*u[0]-f[0]*u[2],f[0]*u[1]-f[1]*u[0]],s=v.pts[0],q=[(k>1?g(a):s[0])-.5,-((k>1?g(b):s[1])-.5)*.75];[x,y]=[0,1].map(i=>V.c[i]+(r[i]*q[0]+u[i]*q[1])*V.w);if(Math.abs(f[1])>.9)y=f[1]>0?(w.id==='tender'?88:52):98}else return'';
 const X=(.5-(x+14)/221-.14)/.74*100,Y=(.5-(y-81.5)/165.75)/.8*100;return `<span class="here"><img src="${I}th/${V?.skin?'deer_s':'deer_m'}.webp" alt="Where you are on the ${A.the}"><i style="left:${Math.max(4,Math.min(96,X)).toFixed(1)}%;top:${Math.max(4,Math.min(96,Y)).toFixed(1)}%"></i></span>`}
async function find(kind){const w=J,v=mv(),{P,B}=w,sp=SPOT[w.id],deer=kind==='deer',full=w.help==='full',V=viewOf(v),bench=!deer&&!V.skin&&!V.ids.includes(13);w.finding=kind;P.hidden=false;
 const name=deer||!w.m?w.j.name:v.t;
 B.innerHTML=w.top()+`<p class="sm step"><b>${w.m?`Move ${w.m+1} of ${w.j.moves.length}`:'Find it first'}</b></p><h2>${esc(name)}</h2>`+(deer?`<p class="how">${w.help==='none'?`Find this piece on the ${A.the} and tap it, or zoom in on it.`:`<b>Where it is:</b> ${esc(tx(sp[1]))} Tap it, or zoom in on it.`}</p>`
  :`<p class="how">${!w.m&&!bench&&w.help!=='none'?`<b>Where it is:</b> ${esc(tx(sp[1]))} `:''}Turn the ${bench?'piece':A.the} so you are looking: <b>${esc(v.from.split('. ')[0])}</b>. Then zoom in.</p>${w.help==='none'?'':'<ul class="aim"><li id="f1">Right side</li><li id="f2">Close enough</li></ul>'}`)
  +`<p role="status" id="fsay" class="sm">Swipe to turn. Pinch or use + to zoom.</p><button class="wide" data-w="turnit">Do it for me</button>`;
 pic(P,still(),'draw');let o=P.querySelector('.find');if(!o){o=document.createElement('div');P.append(o)}o.className='find';o.innerHTML='<svg class="fa" viewBox="-50 -50 100 100" hidden><path d="M-34 0H26M8-20L30 0L8 20" fill="none" stroke="#1a0506" stroke-opacity=".6" stroke-width="15" stroke-linecap="round" stroke-linejoin="round"/><path d="M-34 0H26M8-20L30 0L8 20" fill="none" stroke="#5dd39a" stroke-width="8" stroke-linecap="round" stroke-linejoin="round"/></svg><i class="fr" hidden></i><span class="fz"><button data-w="in" aria-label="Zoom in">+</button><button data-w="out" aria-label="Zoom out">−</button></span>';
 const live=()=>J===w&&w.finding===kind&&mv()===v&&o.isConnected,a=o.querySelector('.fa'),r=o.querySelector('.fr'),say=t=>{const e=$('fsay');if(e&&e.textContent!==t)e.textContent=t};
 try{Find??=await import('./find.js');if(!live())return;await Find.start({view:v.img&&VIEWS[v.img]?v.img:v.lift,world:deer?HOME[w.id]:null,bench,zoom:v.zoom,spot:v.pts[0],parts:sp[0],box:o,
  ask(s){if(!live())return;$('f1')?.classList.toggle('on',s.turned);$('f2')?.classList.toggle('on',s.near);const show=full&&!s.turned;a.toggleAttribute('hidden',!show);if(show)a.style.transform=`translate(-50%,-50%) rotate(${Math.atan2(s.drag[1],s.drag[0])*180/Math.PI}deg)`;const ring=full&&s.turned;r.toggleAttribute('hidden',!ring);if(ring){r.style.left=s.at[0]*100+'%';r.style.top=s.at[1]*100+'%'}},
  tapped(t){say(!t.turned?'Right idea, but turn it to the right side first.':t.air?'You missed it. Tap the meat itself.':t.name?`That is the ${t.name}. Keep looking.`:'Not there. Keep looking.')},
  done(){if(!live())return;w.hunt.shift();w.finding=null;if(w.hunt.length)return find(w.hunt[0]);draw()}});if(live())Find.glow(full||w.help==='some'&&deer?sp[0]:null)}
 catch(e){console.error(e);if(!live())return;Find?.stop();w.hunt=[];w.finding=null;o.remove();draw()}}
const lift=u=>{if(J.im)drawLift(J.cv,J.im,u)};
const calm=()=>matchMedia('(prefers-reduced-motion:reduce)').matches;
const DO={cut:'Follow the dotted line with your finger.',saw:'Rub back and forth along the line until you are through.',pull:'Put your finger on the meat and drag along the arrow.',tap:'Tap the spot.'};
let J=null;
// o: {id, tool, kit, help, P (picture box), B (text box), top(), last (button text), done(result), hint()}
export function begin(o){const j=JOBS[o.id];J={...o,j,m:0,pts:[],log:[],ph:'do',cut:[],meter:TROUBLE[o.id][0],fixed:0};if(J.fast>3&&!j.moves.some(v=>v.key))J.fast=3;skip(J);return J}
// With power knives only the main cut is left to do, and the last pull so you still see the piece come away.
const mine=(w,i)=>{const v=w.j.moves[i];return !(w.fast>3)||v.key||v.do==='pull'&&i===w.j.moves.length-1};
const skip=w=>{while(w.m<w.j.moves.length&&!mine(w,w.m)){const v=w.j.moves[w.m];if(v.do==='cut'||v.do==='saw')w.cut.push({img:v.img,pts:v.pts});w.m++}};
const isLast=w=>!w.j.moves.some((_,i)=>i>w.m&&mine(w,i));
export const over=()=>{J=null;leave()};
// Frees the 3D animal when you are not cutting.
export const leave=()=>{Fun.rubbing();Find?.stop();document.querySelector('.find')?.remove();if(J)J.finding=false};export const busy=()=>!!J;
// The still under a pull is only seen if its frames do not load.
const still=()=>mv().img||J.j.moves.slice(0,J.m).reverse().find(x=>x.img)?.img||J.j.end;
const mv=()=>J.j.moves[J.m],shown=()=>J.help==='full'||J.hinted;
export async function draw(){const w=J;if(!w)return;const {P,B}=w,v=mv(),n=w.j.moves.length,c=CUTS[w.id];
 if(w.fin)return meet();
 if(w.fix)return mishap();
 if(w.ph==='do'){if(w.at0!==w.m){w.at0=w.m;w.hunt=hunts(w)}if(w.hunt.length)return find(w.hunt[0])}
 const head=`${where()}<p class="sm step"><b>Move ${w.m+1} of ${n}</b> · ${esc(v.from)}</p><h2>${esc(v.t)}</h2>`,last=isLast(w);
 const next=`<button class="go wide" data-w="next">${last?lastly(w):'Next move'}</button>`;
 let b='';
 if(w.ph==='do')b=(w.help==='none'?`<p>${esc({cut:'Make the cut.',saw:'Saw through it.',pull:'Pull it away.',tap:'Tap the spot.'}[v.do])}</p>`:`<p class="how">${esc(v.say)}</p>${v.hand?`<p class="sm"><b>Other hand:</b> ${esc(v.hand)}</p>`:''}${w.help==='full'||v.do!=='cut'?`<p class="sm">${DO[v.do]}</p>`:'<p class="sm">Cut from the green dot to the yellow one.</p>'}`)
  +(v.do==='pull'?'<button class="wide" data-w="play">Show me</button>':'')+(w.help==='some'&&!w.hinted&&v.do!=='pull'?'<button class="wide" data-w="hint">Hint (half points)</button>':'')+(w.miss?`<p role="status"><b>${esc(w.miss)}</b></p>`:'');
 else if(w.ph==='ok'){const d=w.now;b=v.do==='pull'?`<p class="how"><b>What you should see:</b> ${esc(v.see)}</p>${last?`<p><b>Then:</b> ${esc(w.then||c.next)}</p>`:''}<button class="wide" data-w="again" style="margin-bottom:8px">Watch it again</button>`
   :v.do==='tap'?'<p class="how"><b>That is it.</b></p>':`<div class="row"><div class="big">${d}%</div><p class="grow"><b>${d>=85?'Clean cut.':'Close enough.'}</b>${d<85?' Yellow is the ideal line.':''}</p></div>${v.key?`<p><b>It should feel like:</b> ${esc(c.feel)}</p>`:''}${d<85&&v.key?`<p><b>Watch out:</b> ${esc(c.avoid)}</p>`:''}${last?`<p><b>Then:</b> ${esc(w.then||c.next)}</p>`:''}`;b+=next}
 else b=`<p class="how oops"><b>${esc(v.bad)}</b></p><p>Your line is white. Yellow is where it should go.</p><button class="go wide" data-w="retry">Try that cut again</button>`;
 B.innerHTML=w.top()+head+b;
 const p=await pic(P,still(),'draw');if(J!==w||mv()!==v)return;
 {const f=P.querySelector('.find');if(f){f.classList.add('off');setTimeout(()=>{if(f.classList.contains('off'))f.remove()},380)}}
 if(v.zoom){const [x,y,k]=v.zoom;close(p,[x,y],k)}else close(p);
 p.querySelectorAll('#ink,.harm,.lift').forEach(e=>e.remove());
 if(v.lift){const c=document.createElement('canvas');c.className='lift';p.append(c);w.cv=c;w.im=null;p.querySelector('img').style.visibility='hidden';const im=await strip(v.lift).catch(()=>null);if(J!==w||mv()!==v)return;if(!im){p.querySelector('img').style.visibility='';w.u=0;if(w.ph==='do')B.insertAdjacentHTML('beforeend','<p role="status">The moving picture did not load. You can carry on without it.</p>')}else{w.im=im;w.u=w.ph==='ok'?1:0;drawLift(c,im,w.u)}}
 const s=document.createElementNS('http://www.w3.org/2000/svg','svg');s.setAttribute('viewBox','0 0 400 300');s.id='ink';s.innerHTML=`<g id="slits"></g><g id="inkg"></g>${w.ph==='do'&&(v.do==='cut'||v.do==='saw')?knife(w.tool,150/(v.zoom?.[2]||1)):''}${w.ph==='do'&&v.do==='pull'?'<circle id="fing" r="13" fill="#fff" fill-opacity=".35" stroke="#fff" stroke-width="2" visibility="hidden"/>':''}`;p.append(s);
 slits();marks();if(w.ph==='do'&&v.do==='pull'&&w.fast>2){w.auto=true;w.held=true;w.u=0;s.querySelector('#inkg').innerHTML='';animate(1,()=>{w.auto=false;finish(100);click({w:'next'})},900);return}if(w.ph==='do'&&w.help==='full')demo(s,v)}
const knife=(t,k)=>`<image id="kn" href="img/tools/${look(t)}.webp" width="${(SAWS[look(t)]?k*.87:k).toFixed(0)}" visibility="hidden" style="filter:${Fun.handle()||'none'}"/>`;
// Cuts you have already made stay open: a dark wet slit with pale edges.
function slits(){const v=mv(),e=$('slits');if(!e)return;const k=v.zoom?.[2]||1,a=v.lift?[]:J.cut.filter(c=>c.img===v.img).map(c=>c.pts);if(v.do==='saw'&&J.sawn>0)a.push(resample(v.pts).slice(0,Math.max(2,Math.round(48*J.sawn))));
 e.innerHTML=a.map(p=>{const d=path(sv(smooth(p)));return `<path d="${d}" fill="none" stroke="#d49a8a" stroke-opacity=".75" stroke-width="${(5.6/Math.sqrt(k)).toFixed(1)}" stroke-linecap="round"/><path d="${d}" fill="none" stroke="#5a0a0d" stroke-width="${(4/Math.sqrt(k)).toFixed(1)}" stroke-linecap="round"/><path d="${d}" fill="none" stroke="#160203" stroke-width="${(1.9/Math.sqrt(k)).toFixed(1)}" stroke-linecap="round"/>`}).join('')}
function marks(live){const s=$('inkg'),v=mv();if(!s)return;const k=v.zoom?.[2]||1,I=smooth(v.pts),P=sv(I),e=[P[0],P.at(-1)],W=n=>(n/k).toFixed(2);let h='';
 if(J.ph==='ok'&&v.do==='pull')h='';
 else if(v.do==='tap'){const [x,y]=P[0];if(J.ph==='ok'||J.miss||J.hinted)h=`<circle cx="${x}" cy="${y}" r="${W(22)}" fill="none" stroke="${J.ph==='ok'?'#5dd39a':'#ffd45e'}" stroke-width="${W(4)}"/>`;else if(J.help==='full')h=`<circle cx="${x}" cy="${y}" r="${W(30)}" fill="#ffd45e" fill-opacity=".14" stroke="#ffd45e" stroke-width="${W(2)}" stroke-dasharray="${W(6)} ${W(6)}"/>`}
 else if(J.ph!=='do'){if(J.now<85||J.ph==='slip')h=`<path d="${path(P)}" fill="none" stroke="#ffd45e" stroke-width="${W(3)}" stroke-linecap="round"/>`+(J.mine?`<path d="${path(sv(J.mine))}" fill="none" stroke="#fff" stroke-width="${W(2)}" stroke-linecap="round"/>`:'')}
 else if(v.do==='pull'){if(J.help!=='none'||J.hinted){const a=P.at(-1),b=P.at(-4)||P[0],t=Math.atan2(a[1]-b[1],a[0]-b[0]),q=n=>`${(a[0]-13*Math.cos(t+n)).toFixed(1)} ${(a[1]-13*Math.sin(t+n)).toFixed(1)}`;h=`<path d="${path(P)}" fill="none" stroke="#1a0506" stroke-opacity=".6" stroke-width="9" stroke-linecap="round"/><path d="${path(P)}M${q(.5)}L${a.map(n=>n.toFixed(1)).join(' ')}L${q(-.5)}" fill="none" stroke="#5dd39a" stroke-width="5" stroke-linecap="round" stroke-linejoin="round"/>`}h+=`<circle cx="${P[0][0]}" cy="${P[0][1]}" r="11" fill="#5dd39a" fill-opacity=".85" stroke="#35090e" stroke-width="2"/>`}
 else{if(shown())h=`<path d="${path(P)}" fill="none" stroke="#1a0506" stroke-opacity=".55" stroke-width="${W(5)}"/><path d="${path(P)}" fill="none" stroke="#ffd45e" stroke-width="${W(2.8)}" stroke-dasharray="${W(7)} ${W(5)}"/>`;if(J.help!=='none')h+=e.map((q,i)=>`<circle cx="${q[0]}" cy="${q[1]}" r="${W(6)}" fill="${i?'#ffd45e':'#5dd39a'}" stroke="#35090e" stroke-width="${W(2)}"/>`).join('');if(live&&v.do==='cut')h+=`<path d="${path(sv(live))}" fill="none" stroke="#fff" stroke-width="${W(3)}" stroke-linecap="round"/>`}
 s.innerHTML=h}
// Puts the tool's working point at x,y. Knives lean like a held knife and turn a little with the cut; saws lie along it.
function hold([x,y],push=0,dir){const k=$('kn'),v=mv();if(!k)return;const w=SAWS[look(J.tool)],z=v.zoom?.[2]||1;let r=36,ox=0,oy=2/z;if(w){const p=sv(v.pts),q=p.at(-1);r=Math.atan2(q[1]-p[0][1],q[0]-p[0][0])*180/Math.PI;if(r>90)r-=180;if(r<-90)r+=180;ox=(w[0]*130-push)/z;oy=w[1]*130/z}else if(dir!=null)r=36+14*Math.sin(dir);
 k.setAttribute('transform',`translate(${x.toFixed(1)} ${y.toFixed(1)}) rotate(${r.toFixed(1)}) translate(${(-ox).toFixed(1)} ${-oy})`);k.setAttribute('visibility','visible')}
// Shows the move until you put your finger down.
function demo(s,v){if(v.do==='tap')return;const p=resample(smooth(v.pts),60),w=J,t0=performance.now();if(calm()){if(v.do!=='pull')hold(sv(p)[0]);return}
 const f=t=>{if(!s.isConnected||J!==w||w.ph!=='do'||w.pen||w.held)return;const u=((t-t0)%3800)/3800,k=Math.max(0,Math.min(1,(u-.1)/.7)),j=Math.min(59,Math.floor(k*60)),m=k*60-j,a=p[j],b=p[j+1],x=(a[0]+(b[0]-a[0])*m)*400,y=(a[1]+(b[1]-a[1])*m)*300;
  if(v.do==='pull'){const g=$('fing');g?.setAttribute('cx',x);g?.setAttribute('cy',y);g?.setAttribute('visibility','visible');if(w.im){w.u=k<1?k:u<.93?1:0;drawLift(w.cv,w.im,w.u)}}else if(v.do==='saw'){const z=.5-.5*Math.cos(t/170),q=p[Math.round(z*60)];hold([q[0]*400,q[1]*300])}else hold([x,y],0,Math.atan2(b[1]-a[1],b[0]-a[0]));requestAnimationFrame(f)};requestAnimationFrame(f)}
function finish(score){const w=J,v=mv();Fun.rubbing();if(v.do==='cut'||v.do==='saw')Fun.clean(score>=85&&!w.slip,w.P);else if(v.do==='pull')Fun.sfx('wet');w.now=score;w.ph='ok';w.miss=null;if(v.do!=='pull')w.pts.push(w.hinted?score/2:w.slip?Math.min(score,60):score);if(v.do==='cut'||v.do==='saw')w.cut.push({img:v.img,pts:v.pts});w.pen=null;w.held=false;draw()}
function animate(to,after,ms=700){const w=J,from=w.u||0,t0=performance.now();if(!w.im){w.u=to;return after?.()}w.held=true;const f=t=>{if(J!==w||!w.cv?.isConnected)return;const k=calm()?1:Math.min(1,(t-t0)/ms);w.u=from+(to-from)*k;drawLift(w.cv,w.im,w.u);if(k<1)requestAnimationFrame(f);else after?.()};requestAnimationFrame(f)}
export function stroke(kind,x,y){const w=J;if(!w||w.finding)return;if(w.fin)return open(kind,x,y);if(w.fix)return rub(kind,x,y);if(w.ph!=='do')return;const v=mv();
 if(v.do==='tap'){if(kind==='down')w.at=[x,y];else if(kind==='up'&&w.at){const d=dist(w.at,v.pts[0]);w.at=null;if(d<.1)finish(w.miss?50:100);else{w.miss='Not there. Look where the ring is.';draw()}}return}
 if(v.do==='pull'){if(w.auto)return;const I=resample(v.pts,40);if(kind==='down'){w.held=true;w.u=w.grab=0;w.pt=[x,y];$('fing')?.setAttribute('visibility','hidden');lift(0)}else if(kind==='move'&&w.held){
   // How far along the arrow the finger has gone, from wherever it first took hold.
   const T=length(I),q=[x-w.pt[0],(y-w.pt[1])*.75],i=Math.min(39,Math.floor(w.u*40)),a=I[i],b=I[i+1],d=[b[0]-a[0],(b[1]-a[1])*.75],l=Math.hypot(...d)||1;w.u=Math.max(0,Math.min(1,w.u+(q[0]*d[0]+q[1]*d[1])/l/T));w.pt=[x,y];Fun.rubbing('pull',Math.hypot(...q));lift(w.u);if(w.u>.93){w.held=false;finish(100)}}
  else if(w.held){w.held=false;if(w.u>.55){w.auto=true;animate(1,()=>{w.auto=false;finish(100)},350)}else{w.auto=true;animate(0,()=>{w.auto=false;w.held=false;w.miss='Keep pulling all the way along the arrow.';draw()},250)}}return}
 const I=smooth(v.pts),L=length(I);
 if(v.do==='saw'){if(kind==='down'){w.pen=[[x,y]];w.run??=0;w.off??=[];hold([x*400,y*300])}else if(kind==='move'&&w.pen){const p=w.pen.at(-1),d=dist([x,y],p);if(d<.004)return;w.pen.push([x,y]);Fun.rubbing('saw',d);const R=w.rs??=resample(I);w.run+=d;w.off.push(Math.min(...R.map(q=>dist([x,y],q))));hold([x*400,y*300]);w.sawn=Math.min(1,w.run/(L*5));slits();if(w.sawn>=1){const o=w.off.reduce((a,b)=>a+b)/w.off.length;w.mine=resample(w.pen);w.run=undefined;w.off=undefined;w.rs=undefined;w.sawn=0;verdict(Math.round(Math.max(0,Math.min(100,100-(o-.02)*900))))}}else{w.pen=null;Fun.rubbing()}return}
 if(kind==='down'){w.pen=[[x,y]];hold([x*400,y*300])}else if(!w.pen)return;else if(kind==='move'){const a=w.pen.at(-1);Fun.rubbing('cut',dist([x,y],a));w.pen.push([x,y]);marks(w.pen);hold([x*400,y*300],0,Math.atan2(y-a[1],x-a[0]))}
 else{const p=w.pen;w.pen=null;Fun.rubbing();if(kind==='cancel'||length(p)<Math.min(.05,L*.35)){marks();return}w.mine=p;verdict(rate(p,I))}}
function verdict(d){const w=J,v=mv();if(d>=60)return finish(d);w.now=d;w.pen=null;w.hinted&&=true;Fun.rubbing();Fun.clean(false);Fun.sfx('bad');
 if(v.key){const h=HARM[w.id],t=TROUBLE[w.id];w.fix={t,h,opts:mix(t[2]),ph:'what',j:judge(w.mine,smooth(v.pts),h),g:h.g[0]*(.7+(60-d)/60*.6)};w.pts.push(d);w.cut.push({img:v.img,pts:v.pts})}else{w.ph='slip';w.slip=true}draw()}
// A bad cut plays out as it would for real: see the damage, choose what to do, then trim it off yourself.
async function mishap(){const w=J,f=w.fix,h=f.h,v=mv(),t=f.t,ok=f.pick!=null&&f.opts[f.pick]===t[2][0],last=isLast(w);
 w.P.hidden=f.ph==='choose';
 w.B.innerHTML=w.top()+(f.ph==='what'?`<h2 class="oops">${esc(f.j.why)}</h2><p><b>In real life:</b> ${esc(h.life)}</p><button class="go wide" data-w="choose">Fix it</button>`
  :f.ph==='choose'?`<h2>What do you do now?</h2><p>${esc(f.j.why)}</p><div class="opts">${f.opts.map((o,i)=>`<button data-wf="${i}">${esc(o)}</button>`).join('')}</div>`
  :f.ph==='bad'?`<h2 class="oops">That makes it worse</h2><p>${esc(h.bad[t[2].indexOf(f.opts[f.pick])-1])}</p><p><b>The right fix:</b> ${esc(t[2][0])}.</p><button class="go wide" data-w="rub">Do it properly</button>`
  :f.ph==='rub'?`<h2>${ok?'Right. Now do it.':'Now do it properly.'}</h2><p>${esc(h.rub)} Rub your finger over all of the damage.</p><div class="prog"><i id="gone" style="width:0"></i></div>`
  :`<h2>Fixed</h2><p>${esc(h.done)}</p><p><b>It cost you:</b> about ${grams(f.g)} of meat${ok?`. Left alone, it could have been ${grams(h.g[1])}.`:', because the first try made it worse.'}</p><p><b>Next time:</b> ${esc(t[3])}</p><button class="go wide" data-w="next">${last?lastly(w):'Next move'}</button>`);
 if(f.ph==='choose')return;const p=await pic(w.P,v.img,'draw');if(J!==w||w.fix!==f)return;
 if(f.ph==='done'){f.c?.remove();return close(p)}
 if(!f.c){f.c=wound(p,h.kind,f.j);f.c.classList.add('grow');f.c.style.setProperty('--x',f.j.at[0]*100+'%');f.c.style.setProperty('--y',f.j.at[1]*100+'%')}else p.append(f.c);
 close(p,f.j.at);if(f.ph==='rub'){f.c.classList.remove('grow');f.tr=trimmer(f.c);const c=CUTS[w.id],k=w.tools||S.kits[c.kit],t=k.includes(h.tool)?h.tool:choices({...CUTS.shoulder,best:h.tool},k).best||h.tool,s=document.createElementNS('http://www.w3.org/2000/svg','svg');s.setAttribute('viewBox','0 0 400 300');s.id='ink';s.innerHTML=knife(t,75);p.append(s)}}
const toOpen=q=>q.open&&!q.later;
const lastly=w=>w.meet&&PIECES[w.id]?PIECES[w.id].title?'Have a look':'See what you have got':w.last;
// ---- the piece is off: meet it, cut it open, then move on
export function labels(p,L){p.querySelectorAll('.lab').forEach(e=>e.remove());p.insertAdjacentHTML('beforeend',L.map(([x,y,t,s])=>`<span class="lab ${s}" style="left:${x*100}%;top:${y*100}%"><i></i><b>${esc(t.startsWith('cut_')?MEAT[t.slice(4)].name.split(' (')[0]:t)}</b></span>`).join(''))}
const lessonOf=id=>LESSONS.flatMap(g=>g.items).find(x=>x.id===(PIECES[id].lesson||id));
async function meet(){const w=J,q=PIECES[w.id],x=lessonOf(w.id),c=x.cut&&MEAT[x.cut],name=x.name||c.name,{P,B}=w,cutting=w.fin==='open'&&!w.cutat;
 if(q.title){const o=q.organs&&STAGES.find(s=>s.id==='gut').steps.find(s=>s.img==='organs');B.innerHTML=w.top()+`<p class="sm step"><b>${esc(q.step)}</b></p><h2>${esc(q.title)}</h2><p class="how">${esc(q.tell)}</p>${o?`<p><b>Look out for:</b> ${esc(o.do.slice(1).join(' ').replace(/^Warning signs are s/,'S'))}</p>`:''}<button class="go wide" data-w="next">${w.last}</button>`;const p=await pic(P,q.img,'draw');if(J!==w)return;close(p);p.querySelectorAll('#ink,.harm,.lift,.lab').forEach(e=>e.remove());p.querySelector('img').style.visibility='';return labels(p,q.labels)}
 const where=`<span class="whole"><span class="pic"><img src="${I}${q.on[0]}.webp" alt="Where it came from on the ${A.the}"></span></span>`;
 B.innerHTML=w.top()+(w.fin==='meet'?`${where}<p class="sm step"><b>What you cut off</b></p><h2>${esc(name)}</h2><p class="how"><b>How to know it:</b> ${esc(q.tell)}</p>${x.aka?`<p><b>Also called:</b> ${esc(x.aka)}</p>`:''}<p><b>On your own body:</b> ${esc(x.you)}</p><button class="go wide" data-w="next">${toOpen(q)?'Now cut it open':w.last}</button>`
  :cutting?`<p class="sm step"><b>${esc(name)}</b></p><h2>${q.bone?'Saw off a round':'Slice across the grain'}</h2><p class="how">${q.bone?'A knife will not go through this bone. If you have no saw, leave it whole or cut the meat off the bone.':`<b>Grain:</b> ${esc(c.grain)}`}</p><p><b>Trim it first:</b> ${esc(c.trim)}</p><p class="sm">Follow the dotted line with your finger.</p>${w.miss?`<p role="status"><b>${esc(w.miss)}</b></p>`:''}`
  :`<p class="sm step"><b>Cut open</b></p><h2>${esc(name)}</h2><p class="how"><b>Good for:</b> ${esc(x.use)}</p><p><b>Bone:</b> ${esc(c.bone)}</p><p><b>Ageing:</b> ${esc(c.age)}</p><button class="go wide" data-w="next">${esc(w.last)}</button>`);
 const p=await pic(P,w.fin==='open'&&!cutting?q.open:q.img,'draw');if(J!==w)return;close(p);p.querySelectorAll('#ink,.harm,.lift,.lab').forEach(e=>e.remove());p.querySelector('img').style.visibility='';
 if(w.fin==='meet'){labels(p,q.labels);const e=B.querySelector('.whole .pic');if(e)maskOf(e,...q.on,'#ffd45e',.5)}
 else if(cutting){const s=document.createElementNS('http://www.w3.org/2000/svg','svg');s.setAttribute('viewBox','0 0 400 300');s.id='ink';const d=path(sv(smooth(q.line)));s.innerHTML=`<path d="${d}" fill="none" stroke="#1a0506" stroke-opacity=".55" stroke-width="5"/><path d="${d}" fill="none" stroke="#ffd45e" stroke-width="2.8" stroke-dasharray="7 5"/><path id="mine" fill="none" stroke="#fff" stroke-width="3" stroke-linecap="round"/><circle cx="${q.line[0][0]*400}" cy="${q.line[0][1]*300}" r="6" fill="#5dd39a" stroke="#35090e" stroke-width="2"/>${knife(q.bone?'bonesaw':w.tool,150)}`;p.append(s)}}
function open(kind,x,y){const w=J;if(w.fin!=='open'||w.cutat)return;const q=PIECES[w.id],k=$('kn'),at=()=>{k?.setAttribute('transform',`translate(${x*400} ${y*300}) rotate(${q.bone?60:36})${q.bone?' translate(-39 -33)':''}`);k?.setAttribute('visibility','visible')};
 if(kind==='down'){w.pen=[[x,y]];at()}else if(!w.pen)return;else if(kind==='move'){w.pen.push([x,y]);$('mine')?.setAttribute('d',path(sv(w.pen)));at()}
 else{const p=w.pen;w.pen=null;if(kind==='cancel'||length(p)<.05)return;if(rate(p,smooth(q.line))>=45){w.cutat=true;w.miss=null}else w.miss='Keep to the line. It goes straight across the grain.';draw()}}
function rub(kind,x,y){const f=J.fix;if(f.ph!=='rub'||!f.tr)return;if(kind==='down'||kind==='move'){if(kind==='down')f.on=true;if(!f.on)return;f.tr.move(x,y,kind==='down');const k=$('kn');if(k){k.setAttribute('transform',`translate(${(x*400).toFixed(1)} ${(y*300).toFixed(1)}) rotate(36)`);k.setAttribute('visibility','visible')}if(kind==='move'&&(f.n=(f.n||0)+1)%4)return}else f.on=false;
 const g=f.tr.gone(),e=$('gone');if(e)e.style.width=Math.min(100,g/.9*100)+'%';if(g>=.9){f.tr.clear();f.ph='done';J.log.push({n:J.j.name,why:f.j.why,g:f.g});draw()}}
export function click(d){const w=J;if(!w)return false;
 if('wf'in d){const f=w.fix;f.pick=+d.wf;const ok=f.opts[f.pick]===f.t[2][0];w.fixed+=ok?1:-1;if(ok)w.pts[w.pts.length-1]=Math.min(75,w.pts.at(-1)+25);else f.g=f.h.g[1]*.7;f.ph=ok?'rub':'bad';draw();return true}
 if(!('w'in d))return false;const a=d.w;if(w.finding){if(a==='turnit')Find?.help();else if(a==='in'||a==='out')Find?.zoom(a==='in'?1.6:1/1.6);return true}
 if(a==='hint'){w.hinted=true;draw()}else if(a==='retry'){w.ph='do';w.mine=null;draw()}else if(a==='choose'||a==='rub'){w.fix.ph=a;draw()}
 else if(a==='play'){if(w.auto)return true;w.auto=true;w.held=true;w.u=0;animate(1,()=>{w.auto=false;finish(100)},1500)}
 else if(a==='again'){if(w.auto)return true;if(w.im){w.auto=true;w.u=0;animate(1,()=>{w.auto=false},1800)}}
 else if(a==='next'){if(w.auto)return true;w.fix=null;w.mine=null;w.hinted=w.slip=false;w.miss=null;w.ph='do';w.m++;skip(w);if(w.fin||w.m>=w.j.moves.length){const q=w.meet&&PIECES[w.id];if(q&&w.fin!=='open'&&!(w.fin&&!toOpen(q))){w.fin=w.fin?'open':'meet';w.m=w.j.moves.length-1;w.cutat=null;w.P.hidden=false;scrollTo(0,0);return draw(),true}const n=w.pts.length||1;w.done({score:Math.round(w.pts.reduce((a,b)=>a+b,0)/n),log:w.log,fixed:w.fixed,meter:w.meter});return true}w.P.hidden=false;scrollTo(0,0);draw()}
 return true}
