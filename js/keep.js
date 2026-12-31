// The rules of the shop: what hangs where, what is on your tray, the chiller, the days, and the people you hire.
import {S,save,skill} from './store.js';import {A,JOBS,CUTS,LESSONS,FIT,KIND,I,PACKS,setKind} from '../data/animal.js';import {AUTO,TRACKS,MILLS,EDGE,FAST,HUNTING,STAFF,CREW} from '../data/shop.js';import {CURED,top} from '../data/market.js';import {KINDS} from '../data/kinds.js';import {FARM} from '../data/farm.js';import {BEASTS} from '../data/hunt.js';import {SMALL} from '../data/small.js';import * as Stead from './stead.js';
export {AUTO,TRACKS,MILLS,EDGE,FAST,HUNTING,STAFF,FARM,CREW};const EVERYTHING=[...TRACKS,...CREW,...AUTO,...MILLS,...EDGE,...FAST,...HUNTING,...FARM];export const lv=id=>S.fit[id]||0,works=id=>S.staff.includes(id),count=id=>works(id)?S.crew?.[id]||1:0,big=()=>Math.max(0,lv('shell')-4),limit=id=>id==='farmhand'?1:big()?id==='cutter'?[0,8,10][big()]:[0,6,8][big()]:1+lv('shell'),wage=h=>Math.round(h.p*1.7**count(h.id)/10)*10;
export const HANDS=['Tama','Sam','Lin','Priya','Wiremu','Dan','Kiri','Beth','Hemi','Rosa'];
export const RAIL=['bung','belly','gutout','hide','tender','shoulder','loin','neck','neckbone','flank','ribs','haunch'].filter(id=>JOBS[id]);
export const BENCH=['fshank','topside','rump','knuckle','silverside','shank'].filter(id=>JOBS[id]);
export const PIPE=[...RAIL.slice(0,RAIL.indexOf('shoulder')+1),'fshank',...RAIL.slice(RAIL.indexOf('shoulder')+1),...BENCH.slice(1)];
const NEEDS=id=>id==='fshank'?'shoulder':BENCH.includes(id)?'haunch':null,over=(c,id)=>c.done.includes(id)||c.lost.includes(id);
export const kind=c=>c?.a||KIND,pipe=c=>KINDS[kind(c)]?.pipe||PIPE,jobName=(id,c)=>KINDS[kind(c)]?.name[id]||JOBS[id]?.name||'';
export const left=(c=S.carc)=>c?pipe(c).filter(id=>!over(c,id)):[];
// where: 'rail', 'bench' or nothing for whichever comes first.
export const next=(where,c=S.carc)=>c?pipe(c).find(id=>!over(c,id)&&(!where||(where==='bench')===BENCH.includes(id))&&(!NEEDS(id)||c.done.includes(NEEDS(id))||over(c,NEEDS(id)))):undefined;
export const onRail=(c=S.carc)=>!!next('rail',c),onBench=()=>!!next('bench');
export const total=o=>Object.values(o).reduce((a,k)=>a+k.n,0),kinds=o=>Object.values(o).filter(k=>k.n).length;
export const CAP={tray:()=>big()?[0,120,250][big()]:[8,14,24,40,70][lv('bench')],cold:()=>big()?[0,400,1500][big()]:[6,14,40,80,200][lv('cold')],count:()=>big()?[0,300,600][big()]:[6,14,30,70,150][lv('count')]};
export const room=()=>CAP.tray()-total(S.tray),full=()=>room()<=0,stuck=()=>full()&&!S.carc?.own;// a customer's own animal goes in their box, not on your tray
// Every portion carries what the shop needs to know about it, so meat from any animal can sit on one counter.
const add=(o,c,n,q,m)=>{const k=o[c]||{n:0,q};o[c]={...(m||k),n:k.n+n,q:Math.round((k.q*k.n+q*n)/(k.n+n))}};
export const price=c=>Math.round(top(KIND,c)*.62),grams=c=>Math.round(PACKS[KIND].kg*(KIND==='pig'?.55:.36)*CUTS[c].share/100/2*1000/10)*10;
// Every piece says which animal it came from: beef rump, pork shoulder, lamb backstrap.
const MEATS={deer:'Venison',sheep:'Lamb',goat:'Goat',pig:'Pork',cattle:'Beef',tahr:'Tahr',chamois:'Chamois'};
// What an animal is called. Ones from far away are cut up like one of ours, but keep their own name.
export const named=k=>{const b=BEASTS[k];return b?.a?{a:b.a,the:b.a,many:b.many,name:b.a[0].toUpperCase()+b.a.slice(1)}:PACKS[k]||{a:'animal',many:'animals',name:'Animal'}},beast=c=>named(c?.as||c?.a||KIND);
export const called=x=>{const w=x.as?BEASTS[x.as]?.meat:MEATS[x.a];return !w||x.u==='cured'||x.t.toLowerCase().includes(w.toLowerCase())?x.t:`${w} ${x.t[0].toLowerCase()}${x.t.slice(1)}`};
export const card=c=>({a:KIND,c,t:CUTS[c].name.split(' (')[0],i:I,pc:LESSONS.flatMap(g=>g.items).find(x=>x.cut===c&&x.piece)?.piece,p:price(c),f:FIT[c]||{},g:grams(c)});
// Moves portions from one place to another until it is full. Returns how many moved.
export function move(from,to){let r=CAP[to]()-total(S[KEY[to]]),m=0;const F=S[KEY[from]],T=S[KEY[to]];for(let go=true;go&&r>0;){go=false;for(const c of Object.keys(F).sort((a,b)=>(T[a]?.n||0)-(T[b]?.n||0))){if(r<=0)break;add(T,c,1,F[c].q,F[c]);if(--F[c].n<=0)delete F[c];r--;m++;go=true}}save();return m}
const KEY={tray:'tray',cold:'cold',count:'stock'};
export const pieceOf=id=>{const x=LESSONS.flatMap(g=>g.items).find(x=>x.id===id);return x?.cut&&CUTS[x.cut]?x.cut:null};
// Birds, kangaroos and the like wait beside the bench and need no hook.
// Fresh ones are yours first: nobody touches them while you are out, or for a minute after you walk in.
export const bag=c=>{S.small.push({...c,fresh:1});save()};
// Hired butchers only do jobs you have scored 60% on, unless you tell them to do anything.
export const birdOk=as=>Math.max(S.birds?.[as]||0,S.mast['small_'+as]||0)>=60;
const able=(i,j)=>S.loose||i>=count('cutter')||mastered(j),canBy=(i,c)=>!c.fresh&&cutJob(c).some(j=>able(i,j)),bird=i=>S.small.find(c=>!c.fresh&&!c.busy&&!(c.rest>0)&&(S.loose||i>=count('cutter')||birdOk(c.as)));
export function dress(c,q){const D=SMALL[c.as].cuts,B=BEASTS[c.as],out=[];for(const id in D){const x=D[id],n=x.n+(q>2?1:0)+(c.big>=1.3?1:0),it={a:'deer',as:c.as,c:id,t:x.t,i:'img/small/',pc:x.pc,p:Math.round(x.p*(B.worth||1)),f:x.f,g:x.g};add(S.tray,`${c.as}.${id}`,n,Math.min(q,c.q),it);out.push({n,t:x.t,pc:x.pc})}S.small=S.small.filter(x=>x!==c);save();return out}
// A finished job on a hunted animal: how many portions it gives, and onto the tray they go.
export function piece(id,s,q,ideal,C=S.carc){const k=kind(C),at=KINDS[k]?.card[id],c=at?.c||pieceOf(id);if(!c)return null;const O=C?.own;if(O){O.n=(O.n||0)+1;O.got=(O.got||0)+Math.max(1,s);save();return{c,n:0,own:O.who}}const n=1+(C?.fat?1:0)+(C?.big>=1.3?2:C?.big>=1.12?1:0)+(s===3)+(ideal?1:0)+(BENCH.includes(id)?[0,0,1,2,4][lv('bench')]:[0,1,1,2,4][lv('rail')])+(C?.aged&&lv('cold')>3?2:0);{const B=BEASTS[C?.as],it=at||card(c);add(S.tray,`${B?C.as:k}.${c}`,n,Math.max(1,Math.min(s,q)),B?{...it,as:C.as,p:Math.round(it.p*B.worth)}:it)};save();return{c,n}}
export function did(id,c=S.carc){let paid;if(!c)return;id=id==='neckjoint'?'neckbone':id;c.done.push(id);if(!left(c).length){if(c.own)paid=Stead.settle(c);S.wait=S.wait.filter(x=>x!==c);if(c===S.carc)nextUp()}save();return paid}
// The next animal for you: one that nobody else is working on.
export function nextUp(){const i=S.wait.findIndex(c=>c.by==null);S.carc=i<0?null:S.wait.splice(i,1)[0]}
export const all=()=>[...(S.carc?[S.carc]:[]),...S.wait];
export const slots=()=>big()?[0,10,16][big()]:[1,2,3,4,6][lv('rail')],carry=()=>[1,2,4,8][lv('carry')],
// What to buy to bring more home from a hunt.
moreCarry=()=>{const x=HUNTING.find(t=>t.id==='carry').L[lv('carry')+1];return x?`To bring home ${[1,2,4,8][lv('carry')+1]}, buy the ${x[0].toLowerCase()} for $${x[1]}. It is in the order book, under Hunting gear.`:''},hanging=()=>all().filter(onRail).length,canHang=()=>hanging()<slots();
// Work on the animal that is hanging: if it is another kind, the app has to load that kind's lessons and pictures.
export function swap(then){if(!S.carc||(S.carc.a||KIND)===KIND||!PACKS[S.carc.a])return false;save();setKind(S.carc.a);if(then)try{sessionStorage.setItem('cut-next',then)}catch{}location.hash='room';location.reload();return true}
export function hang(q,lost,shot,more={}){const c={a:KIND,...more,q,shot,lost:lost.filter(id=>pipe(more).includes(id)),done:more.done||[]};if(!S.carc)S.carc=c;else S.wait.push(c);save()}
// A whole animal can go in the chiller once the skin is off and before any meat comes off.
export const chillRoom=()=>(big()?[0,6,12][big()]:[0,0,1,2,3][lv('cold')])-S.chill.length;
export const chillable=(c=S.carc)=>chillRoom()>0&&!!c&&c.done.includes('hide')&&!c.done.some(id=>!['bung','belly','gutout','hide'].includes(id));
export function chillIn(c=S.carc){if(!chillable(c))return false;const {by,...x}=c;S.chill.push({...x,day:S.day});if(c===S.carc)nextUp();else S.wait=S.wait.filter(x=>x!==c);save();return true}
// With every hook full, one that is ready for the chiller can change places with the one coming out.
export const swapFor=()=>all().find(c=>onRail(c)&&c.done.includes('hide')&&!c.done.some(id=>!['bung','belly','gutout','hide'].includes(id)));
export function chillOut(i=0){let into=null;if(!S.chill[i])return false;if(!canHang()){into=swapFor();if(!into)return false;if(into===S.carc)nextUp();else S.wait=S.wait.filter(x=>x!==into)}const {day,...c}=S.chill.splice(i,1)[0];if(S.day>day&&!c.aged){c.q=Math.min(3,c.q+1);c.aged=true}if(into){const {by,mine,...x}=into;S.chill.push({...x,day:S.day});c.swap=into.a||KIND}else delete c.swap;if(!S.carc)S.carc=c;else S.wait.push(c);save();return c}
// Who works on what. Each butcher has an animal of their own, and yours is S.carc.
export function mine(c){if(!S.wait.includes(c))return;S.wait=S.wait.filter(x=>x!==c);delete c.by;if(S.carc){delete S.carc.mine;S.wait.unshift(S.carc)}S.carc=c;c.mine=1;save()}
export function give(c,i){delete c.mine;for(const x of S.wait)if(x.by===i)delete x.by;if(c===S.carc){S.carc=null;S.wait.push(c);c.by=i;nextUp()}else c.by=i;save()}
// A day passes when you shut the shop or come home from a hunt.
export function dayEnd(){S.day++;let off=0,up=0;if(lv('count')<2)for(const c in S.stock)if(S.stock[c].q>1){S.stock[c].q--;off++}if(lv('cold')>2)for(const c in S.cold)if(S.cold[c].q<3){S.cold[c].q++;up++}Stead.farmDay();Stead.knock();save();return{off,up}}
export const earns=()=>[1,1.15,1.4,1.9,3,4.5,7][lv('shell')]*[1,1.05,1.15,1.4,1.8][lv('edge')];
// ---- mince and sausages. Fine cuts can be minced too, but it is a waste, so the mince comes out worse.
const RATE=[0,1,1.5,2,3],pool=k=>(S.tray[k]?.n||0)+(S.cold[k]?.n||0);
export const forMill=()=>[...new Set([...Object.keys(S.tray),...Object.keys(S.cold)])].filter(k=>!(S.tray[k]||S.cold[k]).u&&(S.tray[k]||S.cold[k]).f).map(k=>({k,n:pool(k),...(S.tray[k]||S.cold[k]),n:pool(k)})).sort((a,b)=>(b.f.mince?.[0]||0)-(a.f.mince?.[0]||0)),forFill=()=>[...new Set([...Object.keys(S.tray),...Object.keys(S.cold)])].filter(k=>(S.tray[k]||S.cold[k]).u==='mince').map(k=>({k,...(S.tray[k]||S.cold[k]),n:pool(k)}));
const take=(k,n)=>{for(const o of[S.tray,S.cold]){const m=Math.min(n,o[k]?.n||0);if(m){n-=m;if((o[k].n-=m)<=0)delete o[k]}}};
export function make(what,k,n=1,fat=0){const src=S.tray[k]||S.cold[k];if(!src)return null;n=Math.min(n,pool(k));const lvl=lv(what==='mince'?'mill':'stuff');if(!lvl)return null;const f=src.f?.mince?.[0]||0,q=Math.max(1,Math.min(3,src.q+(what==='mince'?(f>=3?0:f===2?0:-1):fat)));S.rem??={};const out=n*RATE[lvl]+(S.rem[what]||0),m=Math.floor(out);S.rem[what]=out-m;const meat=src.as?BEASTS[src.as].meat:PACKS[src.a]?.meat.split(' or ').at(-1)||'meat',kd=src.as||src.a,T=meat[0].toUpperCase()+meat.slice(1);take(k,n);if(m)add(S.tray,`${kd}.${what}`,m,q,{a:src.a,...(src.as?{as:src.as}:{}),c:what,u:what,t:what==='mince'?`${T} mince`:`${T} sausages`,i:'img/shop/',pc:what,p:Math.round((what==='mince'?({sheep:31,pig:22,cattle:25}[src.a]||24):42)*(src.as?BEASTS[src.as].worth:1)),f:{},g:500});save();return{n:m,q,t:S.tray[`${kd}.${what}`]?.t,used:n}}
// Mince, sausages or bacon still out the back while there is none on the counter: some comes out by itself, even if the counter is full.
export function fetch(){const got=[];for(const u of['mince','sausage','cured']){if(Object.values(S.stock).some(x=>x.u===u&&x.n>0))continue;for(const o of[S.tray,S.cold]){const k=Object.keys(o).find(k=>o[k].u===u&&o[k].n>0);if(!k)continue;const {n,q,...at}=o[k],m=Math.min(4,n);add(S.stock,k,m,q,at);if((o[k].n-=m)<=0)delete o[k];got.push(at.t);break}}if(got.length)save();return got}
// Curing goes by weight. Too little cure is not safe and too much is poisonous, so a wrong dose goes in the bin.
// What a cut turns into. Far-off animals are dried. Bears never are: drying does not kill the worm they carry.
export const cures=x=>x.as?BEASTS[x.as].as==='pig'?null:CURED[x.a]?.[x.c]&&[`${BEASTS[x.as].meat} biltong`,Math.round(CURED[x.a][x.c][1]*BEASTS[x.as].worth)]:CURED[x.a]?.[x.c];
export const forCure=()=>[...new Set([...Object.keys(S.tray),...Object.keys(S.cold)])].map(k=>({k,...(S.tray[k]||S.cold[k]),n:pool(k)})).filter(x=>!x.u&&cures(x));
export function cure(k,ok){const src=S.tray[k]||S.cold[k],l=lv('cure');if(!src||!l||!cures(src))return null;const [t,p]=cures(src),n=Math.min(2,pool(k));take(k,n);if(!ok){save();return{n:0,t,used:n}}S.rem??={};const out=n*RATE[l]+(S.rem.cure||0),m=Math.floor(out);S.rem.cure=out-m;if(m)add(S.tray,`${src.as||src.a}.cured_${t.toLowerCase().replace(/ /g,'_')}`,m,src.q,{a:src.a,...(src.as?{as:src.as}:{}),c:'cured',u:'cured',t,i:src.i,pc:src.pc,p:Math.round(p*.8),f:{},g:/jerky|biltong/.test(t)?200:500});save();return{n:m,q:src.q,t,used:n}}
// Someone's own animal, hung up for you to cut.
export function takeOffer(){const o=S.offer;if(!o||!canHang())return false;const c={a:o.a,sex:o.sex,big:1,q:3,shot:'clean',lost:[],done:o.gutted?['bung','belly','gutout'].filter(id=>PIPE.includes(id)):[],own:{who:o.who,fee:o.fee}};if(!S.carc)S.carc=c;else S.wait.push(c);S.offer=null;save();return c}
export function turnAway(){S.offer=null;save()}
// How far the speed upgrades go on this job. They wait until you have done it once at 60% or more.
export const quick=id=>(S.mast[id==='neckjoint'?'neckbone':id]||0)>=60?lv('fast'):0;
export const mastered=id=>skill(id)>=60||id==='neckbone'&&skill('neckjoint')>=60;
// The supermarket comes after the best of everything in the shop, and the factory machines need the factory.
export const blocked=id=>id==='shell'&&lv('shell')===4&&['bench','rail','cold','count'].some(t=>lv(t)<4)?'Get the best bench, rail, cold store and counter first':AUTO.some(t=>t.id===id)&&big()<2?'Needs the factory':'';
export function buy(id){const t=EVERYTHING.find(t=>t.id===id),x=t?.L[lv(id)+1];if(x){if(S.money<x[1]||id==='stuff'&&!lv('mill')||['fence','water','barn'].includes(id)&&!lv('land')||blocked(id))return null;S.money-=x[1];S.fit[id]=lv(id)+1;if(id==='land')Stead.ready();save();return x[0]}const h=STAFF.find(s=>s.id===id);if(h&&count(id)<limit(id)&&S.money>=wage(h)&&S.earned>=h.rank){S.money-=wage(h);const n=count(id)+1;if(n===1)S.staff.push(id);(S.crew??={})[id]=n;S.seen_at=Date.now();save();return n===1?`${h.n} starts today`:id==='cutter'?`${HANDS[n-1]} starts today`:`You now have ${n}`}return null}
// Too few kinds of meat to open, and no room for more: the pub takes the lot at half price.
export const pubPrice=()=>Math.round(Object.keys(S.stock).reduce((a,c)=>a+S.stock[c].n*S.stock[c].p*(.45+.18*S.stock[c].q)*.5,0));
export function pub(){const m=pubPrice();S.stock={};S.money+=m;S.earned+=m;save();return m}
// ---- people at work. Each does one thing every so many seconds.
const WILD=['deer','pig','goat'],wilds=()=>S.areas?.includes('alps')?[...WILD,'tahr','chamois']:WILD;
// Left alone, hunters keep one animal ahead of the butchers.
export const hunting=()=>canHang()&&!S.chill.length&&all().length<(count('cutter')?count('cutter')+count('hunter')-1:1);
const EVERY={shelf:10,cutter:45,seller:20,hunter:240},HURRY={shelf:5,cutter:12,seller:9,hunter:30},clock={},pushed=id=>S.boost?.[id];
// Seconds for one cutting job: on their own, and after you say Get to work.
export const pace=()=>(pushed('cutter')?[12,9,6,4]:[45,32,22,14])[lv('train')];
const cutJob=c=>c?[next('bench',c),next('rail',c)].filter(Boolean):[],can=c=>cutJob(c).length>0,
// The animal a butcher is on: the one you gave them, else a spare one, else they help with yours.
 own=i=>S.wait.find(c=>c.by===i),
space=()=>CAP.cold()>total(S.cold)||CAP.count()>total(S.stock);
// Nobody stands about: every butcher starts on whatever is hanging, and with no animal of their own they help a mate.
export const target=i=>{const o=own(i);if(o&&canBy(i,o))return o;const F=S.wait.filter(c=>c.by==null&&canBy(i,c)),k=[...Array(i).keys()].filter(j=>{const q=own(j);return !(q&&canBy(j,q))}).length;if(F[k])return F[k];const P=[...(S.carc&&!S.carc.mine?[S.carc]:[]),...S.wait].filter(c=>canBy(i,c));return P.length?P[(k-F.length)%P.length]:null};
// Out of work with a hook free: the next animal that has had its day in the chiller comes out.
const ready=n=>{const i=canHang()?S.chill.findIndex(c=>S.day>c.day&&canBy(n,c)):-1;return i<0?null:chillOut(i)||null};
// How many others are already on the same animal, so the next one takes a different job if there is one.
const mates=(i,c)=>[...Array(i).keys()].filter(j=>target(j)===c).length,jobFor=(i,c)=>{const L=cutJob(c).filter(j=>able(i,j)).sort((a,b)=>mastered(b)-mastered(a));return L[mates(i,c)%(L.length||1)]};
export function butcher(i){const c=target(i);const b=!c&&bird(i);if(b)return full()&&!space()?[0,'The tray, cold store and counter are all full.']:[1,`Cutting up the ${named(b.as).a}`];if(!c){const w=[...(S.carc&&!S.carc.mine?[S.carc]:[]),...S.wait].find(can),v=S.small.find(x=>!birdOk(x.as));if(w&&!S.loose)return[0,`Waiting for you. You have not scored 60% yet on: ${jobName(cutJob(w)[0],w).toLowerCase()}, ${named(w.as||w.a)?.name.toLowerCase()||PACKS[kind(w)].name.toLowerCase()}.`];if(v&&!S.loose)return[0,`Waiting for you. Cut up a ${named(v.as).a} yourself first, and score 60%.`];if(S.small.length)return[0,`Leaving the ${named(S.small[0].as).a} for you for now.`]}if(!c)return S.carc?.mine?[0,'The only animal left is yours. Hand it over in Choose animals, or bring home another.']:[0,'Nothing to cut up. Bring an animal home first.'];const j=jobFor(i,c),n=mates(i,c);return !c.own&&full()&&!space()?[0,'The tray, cold store and counter are all full.']:[1,`${PACKS[kind(c)].name}: ${n?'helping to ':''}${jobName(j,c).toLowerCase()}`]}
// The job a butcher is on: which animal, which cut, where, and which hook it hangs from.
// Robot arms count as extra pairs of hands after the butchers.
export const robots=()=>big()>1?[0,1,3,3][lv('robot')]:0,who=i=>i<count('cutter')?HANDS[i]:'A robot arm';
export const railed=()=>all().filter(c=>onRail(c));
export function task(i){const c=target(i);if(!c||!butcher(i)[0])return null;const j=jobFor(i,c),bench=BENCH.includes(j);return{c,j,bench,slot:bench?i:railed().indexOf(c)+100*mates(i,c)}}
export {can};
// What each person is doing, or why they are not: [can they work, words].
// How many pieces a counter hand sells at a time: a better counter serves more people.
export const serves=()=>1+lv('count');
export function status(id){if(id==='shelf')return !total(S.tray)&&!total(S.cold)?[0,'Nothing to put away.']:total(S.tray)&&space()||total(S.cold)&&CAP.count()>total(S.stock)?[1,'Ready to put the meat away.']:[0,'The counter and the cold store are full.'];
if(id==='cutter'){let r=[0,'Nothing to cut up. Bring an animal home first.'];for(let i=0;i<count(id);i++){const x=butcher(i);if(x[0])return x;r=x}return r}
 if(id==='seller')return total(S.stock)?[1,`${total(S.stock)} portions to sell.`]:[0,'Nothing on the counter to sell.'];
 if(id==='hunter')return pushed(id)||hunting()?[0,'Out on the hill. Back soon.']:canHang()?[1,'Ready to go out.']:[0,'No free hook to hang an animal on.'];
 return[0,'Does the farm jobs every day.']}
// Puts someone to work now. They start at once and work faster until there is nothing left to do.
export function push(id,say){if(!works(id)||!status(id)[0])return false;(S.boost??={})[id]=1;clock[id]=id==='hunter'?0:HURRY[id];if(id==='cutter')for(let i=0;i<count(id);i++)clock['cutter'+i]=99;save();if(id!=='hunter')work(0,say);return true}
export function work(dt,say=()=>{}){const did_={},men=count('cutter');for(const c of S.small)if(!c.fresh&&c.rest>0)c.rest-=dt;for(let i=0;i<men+robots();i++){const k='cutter'+i;clock[k]=(clock[k]||0)+dt;if(clock[k]<(i>=men?lv('robot')>2?9:22:pace()))continue;clock[k]=0;const v=bird(i),c=target(i)||(v?null:ready(i));if(!c){if(v){if(full()){move('tray','cold');if(full())move('tray','count')}if(!full()){const k=v.as;dress(v,2);(did_.small??=[]).push({i,k})}}continue}const j=jobFor(i,c);if(!j)continue;const mine_=own(i);if(mine_&&mine_!==c)delete mine_.by;if(c!==S.carc&&c.by==null)c.by=i;if(full()&&!c.own){move('tray','cold');if(full())move('tray','count')}if(full()&&!c.own)continue;const p=piece(j,mastered(j)?2:1,c.q,false,c);const paid=did(j,c);if(paid)(did_.paid??=[]).push(paid);(did_.cut??=[]).push({i,j,a:kind(c),p})}
 if(pushed('cutter')&&!status('cutter')[0])delete S.boost.cutter;
 for(const id of S.staff){if(id==='cutter')continue;clock[id]=(clock[id]||0)+dt*count(id);if(clock[id]<(pushed(id)?HURRY:EVERY)[id])continue;clock[id]=0;
  if(id==='shelf'){const n=move('tray','count')+move('cold','count')+move('tray','cold');if(n)did_.shelf=n}
  if(id==='seller'){let got=0,n=0;for(;n<serves();n++){const c=Object.keys(S.stock).filter(c=>S.stock[c].n);if(!c.length)break;const k=c[Math.random()*c.length|0],m=Math.max(2,Math.round(S.stock[k].p*(.45+.18*S.stock[k].q)*.55*earns()));if(--S.stock[k].n<=0)delete S.stock[k];S.money+=m;S.earned+=m;got+=m}if(n){did_.seller=got;did_.sold=n}}
  if(id==='hunter'){if(pushed(id)?canHang():hunting()){const k=Math.random()<.5?KIND:wilds()[Math.random()*wilds().length|0];hang(2,[],'clean',{a:k,sex:Math.random()<.5?'m':'f',big:1});did_.hunter=k}if(S.boost)delete S.boost.hunter}
  if(pushed(id)&&!status(id)[0])delete S.boost[id]}
 if(big()>1)factory(dt,did_);
 S.seen_at=Date.now();if(Object.keys(did_).length){save();say(did_)}return did_}
// The factory machines: animals in, tough cuts through the mincer, and packed meat out.
const FARMED=['cattle','pig','sheep','goat','deer'];
function factory(dt,out){const due=(id,every)=>{if(!lv(id))return false;clock[id]=(clock[id]||0)+dt;if(clock[id]<every[lv(id)])return false;clock[id]=0;return true};
 if(due('lorry',[0,90,40,20])&&hanging()+S.chill.length<slots()){const a=FARMED[Math.random()*FARMED.length|0];hang(2,[],'clean',{a,sex:Math.random()<.5?'m':'f',big:1});out.lorry=a}
 if(due('line',[0,24,12,6])){if(full())move('tray','cold');if(!full()){const m=lv('mill')&&forMill().find(x=>x.f.mince?.[0]>=3&&x.n>2),f=lv('stuff')&&forFill().find(x=>x.n>4),u=lv('cure')&&forCure().find(x=>x.n>2),L=[m&&(()=>make('mince',m.k,2)),f&&(()=>make('sausage',f.k,2)),u&&(()=>cure(u.k,true))].filter(Boolean);if(L.length){const r=L[clock.turn=((clock.turn||0)+1)%L.length]();if(r?.n)out.line=r}}}
 if(due('ship',[0,30,25,20])){let n=[0,6,20,60][lv('ship')],m=0,c=0;if(total(S.tray))move('tray','cold');for(const k of Object.keys(S.cold).sort((a,b)=>S.cold[b].n-S.cold[a].n)){const x=S.cold[k],t=Math.min(n-c,Math.ceil(x.n/2));if(t<=0)break;m+=t*x.p*(.45+.18*x.q)*.4*earns();c+=t;if((x.n-=t)<=0)delete S.cold[k]}m=Math.round(m);if(c){S.money+=m;S.earned+=m;out.ship={n:c,m}}}}
// What they got done while you were away, up to two hours.
const settle=()=>{for(const c of all())delete c.fresh;for(const c of S.small)if(c.fresh){delete c.fresh;c.rest=60}};
export function away(){const r=catchUp();settle();save();return r}
function catchUp(){const t=S.seen_at;S.seen_at=Date.now();if(!t||!S.staff.length&&big()<2){save();return null}const secs=Math.min(7200,(Date.now()-t)/1000);if(secs<60){save();return null}const r={shelf:0,cutter:0,seller:0,hunter:0,lorry:0,ship:0};for(let s=0;s<secs;s+=10)work(10,d=>{if(d.shelf)r.shelf+=d.shelf;r.cutter+=d.cut?.length||0;for(const x of d.small||[])(r.birds??={})[x.k]=(r.birds[x.k]||0)+1;if(d.seller)r.seller+=d.seller;if(d.hunter)r.hunter++;if(d.lorry)r.lorry++;if(d.ship)r.ship+=d.ship.m});for(const k in clock)clock[k]=0;save();return Object.values(r).some(Boolean)?r:null}
