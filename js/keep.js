// The rules of the shop: what hangs where, what is on your tray, the chiller, the days, and the people you hire.
import {S,save} from './store.js';import {A,JOBS,CUTS,LESSONS} from '../data/animal.js';import {TRACKS,STAFF} from '../data/shop.js';
export {TRACKS,STAFF};export const lv=id=>S.fit[id]||0,works=id=>S.staff.includes(id);
export const RAIL=['bung','belly','gutout','hide','tender','shoulder','loin','neck','neckbone','flank','ribs','haunch'].filter(id=>JOBS[id]);
export const BENCH=['fshank','topside','rump','knuckle','silverside','shank'].filter(id=>JOBS[id]);
export const PIPE=[...RAIL.slice(0,RAIL.indexOf('shoulder')+1),'fshank',...RAIL.slice(RAIL.indexOf('shoulder')+1),...BENCH.slice(1)];
const NEEDS=id=>id==='fshank'?'shoulder':BENCH.includes(id)?'haunch':null,over=(c,id)=>c.done.includes(id)||c.lost.includes(id);
export const left=(c=S.carc)=>c?PIPE.filter(id=>!over(c,id)):[];
// where: 'rail', 'bench' or nothing for whichever comes first.
export const next=(where,c=S.carc)=>c?PIPE.find(id=>!over(c,id)&&(!where||(where==='bench')===BENCH.includes(id))&&(!NEEDS(id)||c.done.includes(NEEDS(id))||over(c,NEEDS(id)))):undefined;
export const onRail=()=>!!next('rail'),onBench=()=>!!next('bench');
export const total=o=>Object.values(o).reduce((a,k)=>a+k.n,0),kinds=o=>Object.values(o).filter(k=>k.n).length;
export const CAP={tray:()=>[8,14,20][lv('bench')],cold:()=>[6,14,40,60][lv('cold')],count:()=>[6,14,30][lv('count')]};
export const room=()=>CAP.tray()-total(S.tray),full=()=>room()<=0;
const add=(o,c,n,q)=>{const k=o[c]||{n:0,q};o[c]={n:k.n+n,q:Math.round((k.q*k.n+q*n)/(k.n+n))}};
// Moves portions from one place to another until it is full. Returns how many moved.
export function move(from,to){let r=CAP[to]()-total(S[KEY[to]]),m=0;const F=S[KEY[from]],T=S[KEY[to]];for(let go=true;go&&r>0;){go=false;for(const c of Object.keys(F).sort((a,b)=>(T[a]?.n||0)-(T[b]?.n||0))){if(r<=0)break;add(T,c,1,F[c].q);if(--F[c].n<=0)delete F[c];r--;m++;go=true}}save();return m}
const KEY={tray:'tray',cold:'cold',count:'stock'};
const pieceOf=id=>{const x=LESSONS.flatMap(g=>g.items).find(x=>x.id===id);return x?.cut&&CUTS[x.cut]?x.cut:null};
// A finished job on a hunted animal: how many portions it gives, and onto the tray they go.
export function piece(id,s,q,ideal){const c=pieceOf(id);if(!c)return null;const n=1+(s===3)+(ideal?1:0)+(BENCH.includes(id)?lv('bench')>1:lv('rail')>0);add(S.tray,c,n,Math.max(1,Math.min(s,q)));save();return{c,n}}
export function did(id){const c=S.carc;if(!c)return;id=id==='neckjoint'?'neckbone':id;c.done.push(id);if(!left(c).length)S.carc=S.wait.shift()||null;save()}
export const slots=()=>lv('rail')>1?2:1,hanging=()=>(S.carc?1:0)+S.wait.length,canHang=()=>hanging()<slots();
export function hang(q,lost,shot){const c={q,shot,lost:lost.filter(id=>PIPE.includes(id)),done:[]};if(!S.carc)S.carc=c;else S.wait.push(c);save()}
// A whole animal can go in the chiller once the skin is off and before any meat comes off.
export const chillable=()=>lv('cold')>1&&S.chill.length<lv('cold')-1&&S.carc&&S.carc.done.includes('hide')&&!S.carc.done.some(id=>RAIL.indexOf(id)>RAIL.indexOf('hide'));
export function chillIn(){S.chill.push({...S.carc,day:S.day});S.carc=S.wait.shift()||null;save()}
export function chillOut(){if(!S.chill.length||!canHang())return false;const {day,...c}=S.chill.shift();if(S.day>day&&!c.aged){c.q=Math.min(3,c.q+1);c.aged=true}if(!S.carc)S.carc=c;else S.wait.push(c);save();return c}
// A day passes when you shut the shop or come home from a hunt.
export function dayEnd(){S.day++;let off=0,up=0;if(lv('count')<2)for(const c in S.stock)if(S.stock[c].q>1){S.stock[c].q--;off++}if(lv('cold')>2)for(const c in S.cold)if(S.cold[c].q<3){S.cold[c].q++;up++}save();return{off,up}}
export const earns=()=>[1,1.1,1.25][lv('shell')];
export const mastered=id=>(S.mast[id==='neckjoint'?'neckbone':id]||0)>=85;
export function buy(id){const t=TRACKS.find(t=>t.id===id),x=t?.L[lv(id)+1];if(x){if(S.money<x[1])return null;S.money-=x[1];S.fit[id]=lv(id)+1;save();return x[0]}const h=STAFF.find(s=>s.id===id);if(h&&!works(id)&&S.money>=h.p&&S.earned>=h.rank){S.money-=h.p;S.staff.push(id);S.seen_at=Date.now();save();return `${h.n} starts today`}return null}
// Too few kinds of meat to open, and no room for more: the pub takes the lot at half price.
export const pubPrice=price=>Math.round(Object.keys(S.stock).reduce((a,c)=>a+S.stock[c].n*price(c)*(.45+.18*S.stock[c].q)*.5,0));
export function pub(price){const m=pubPrice(price);S.stock={};S.money+=m;S.earned+=m;save();return m}
// ---- people at work. Each does one thing every so many seconds.
const EVERY={shelf:10,cutter:45,seller:35,hunter:240},clock={};
export function work(dt,price,say=()=>{}){const did_={};for(const id of S.staff){clock[id]=(clock[id]||0)+dt;if(clock[id]<EVERY[id])continue;clock[id]=0;
  if(id==='shelf'){const n=move('tray','count')+move('cold','count')+move('tray','cold');if(n)did_.shelf=n}
  if(id==='cutter'){const j=[next('bench'),next('rail')].find(x=>x&&mastered(x));if(j&&!full()){const p=piece(j,2,S.carc.q,false);did(j);did_.cutter={j,p}}}
  if(id==='seller'){const c=Object.keys(S.stock).filter(c=>S.stock[c].n);if(c.length){const k=c[Math.random()*c.length|0],m=Math.max(2,Math.round(price(k)*(.45+.18*S.stock[k].q)*.55*earns()));if(--S.stock[k].n<=0)delete S.stock[k];S.money+=m;S.earned+=m;did_.seller=m}}
  if(id==='hunter'){if(!S.carc&&!S.chill.length){hang(2,[],'clean');did_.hunter=1}}}
 S.seen_at=Date.now();if(Object.keys(did_).length){save();say(did_)}return did_}
// What they got done while you were away, up to two hours.
export function away(price){const t=S.seen_at;S.seen_at=Date.now();if(!t||!S.staff.length){save();return null}const secs=Math.min(7200,(Date.now()-t)/1000);if(secs<60){save();return null}const r={shelf:0,cutter:0,seller:0,hunter:0};for(let s=0;s<secs;s+=10)work(10,price,d=>{if(d.shelf)r.shelf+=d.shelf;if(d.cutter)r.cutter++;if(d.seller)r.seller+=d.seller;if(d.hunter)r.hunter++});for(const k in clock)clock[k]=0;save();return r.shelf||r.cutter||r.seller||r.hunter?r:null}
