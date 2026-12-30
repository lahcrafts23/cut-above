// Works out which cut goes to which use, for the split the person asked for.
import {CUTS,USES,FIT,A,KIND} from '../data/animal.js';import {CATALOGUE} from '../data/animals.js';
export const boneless=p=>p.kg*((A.yield||{live:.352,gutted:.48,carcass:.64})[p.weighed]||.48)*[1,.92,.82][p.damage||0];
export function fit(cut,use,p){let f=FIT[cut][use]?.[0]||0;const old=p.age==='old'||p.rut;
 if(use==='steak'&&f){if(old&&['topside','knuckle','silverside','shoulder'].includes(cut))f=Math.max(1,f-1);if(old&&cut==='rump')f=2;if(p.age==='young'&&cut==='topside')f=3}
 return f}
// Only part of these cuts really makes steak. Any other poor steak cut gives half at best.
const PART={shoulder:KIND==='pig'?10:KIND==='cattle'?6:4,silverside:5},most=(c,u,p)=>u!=='steak'?1e3:PART[c]??(fit(c,u,p)<2?Math.round(CUTS[c].share/2):1e3);
// The most of this animal that can be made into one thing, as a share of its boneless meat.
export const cap=(u,p)=>Object.keys(CUTS).reduce((s,c)=>s+(fit(c,u,p)?Math.min(CUTS[c].share,most(c,u,p)):0),0);
// Shares that add up to 100 and never ask for more than the animal has. `held` is the slider being moved: the others make room for it.
export function split(uses,p,held){const on=Object.entries(uses).filter(([u,n])=>USES[u]&&n>0).map(([u,n])=>({u,n,c:cap(u,p)})),out={},h=on.find(x=>x.u===held);
 const share=(l,room)=>{let open=[...l];for(const x of l)out[x.u]=0;while(open.length&&room>1e-6){const t=open.reduce((s,x)=>s+x.n,0),over=open.filter(x=>x.n/t*room>x.c-out[x.u]+1e-9);if(!over.length){for(const x of open)out[x.u]+=x.n/t*room;return 0}for(const x of over){room-=x.c;out[x.u]=x.c}open=open.filter(x=>!over.includes(x))}return room};
 if(h&&on.length>1){out[h.u]=Math.min(h.n,h.c,100-2*(on.length-1));const left=share(on.filter(x=>x!==h),100-out[h.u]);out[h.u]=Math.min(h.c,out[h.u]+left)}else share(on,100);
 return on.map(x=>[x.u,out[x.u]])}
// Kilos for each cut: what was put on the scales, and an estimate for the rest. With no weight at all, a typical animal of this kind.
export function weights(p){const w=p.cw||{},cs=Object.keys(CUTS),on=cs.filter(c=>w[c]>0),sum=on.reduce((s,c)=>s+w[c],0),sh=on.reduce((s,c)=>s+CUTS[c].share,0);
 const t=!p.nokg?boneless(p):on.length?sum/sh*100:boneless({...p,kg:CATALOGUE.find(a=>a.name===p.species)?.kg||A.kg,weighed:'live'}),each={};for(const c of cs)each[c]=w[c]>0?w[c]:t*CUTS[c].share/100;
 return {each,total:Object.values(each).reduce((a,b)=>a+b,0),how:!p.nokg?'weight':on.length?'scales':'typical',on}}
// Smallest-cost flow, one percent at a time: cuts -> uses. Going over a target is allowed but costs.
export function plan(p){const want=split(p.uses,p),uses=want.map(w=>w[0]),cuts=Object.keys(CUTS),out={},left=want.map(w=>w[1]);
 const free=[];for(const c of cuts){const o=p.pick?.[c];if(o&&uses.includes(o)){out[c]={[o]:CUTS[c].share};left[uses.indexOf(o)]-=CUTS[c].share}else free.push(c)}
 const have=[];for(const c of free){if(uses.some(u=>fit(c,u,p)))have.push(c);else{const alt=['mince','slow','curry','steak'].sort((a,b)=>fit(c,b,p)-fit(c,a,p))[0];out[c]={[alt]:CUTS[c].share,extra:true}}}
 const n=have.length,m=uses.length,S=0,T=n+m+1,E=[],G=Array.from({length:T+1},()=>[]);
 const add=(a,b,cap,cost)=>{G[a].push(E.length);E.push({b,cap,cost});G[b].push(E.length);E.push({b:a,cap:0,cost:-cost})};
 have.forEach((c,i)=>{add(S,1+i,CUTS[c].share,0);uses.forEach((u,j)=>{const f=fit(c,u,p);if(f)add(1+i,1+n+j,most(c,u,p),-f*10-(f===3?4:0))})});
 uses.forEach((u,j)=>{add(1+n+j,T,Math.max(0,Math.round(left[j])),0);add(1+n+j,T,1e3,26)});
 for(;;){const d=Array(T+1).fill(1e9),from=[];d[S]=0;for(let k=0;k<=T;k++){let ch=false;for(let a=0;a<=T;a++)if(d[a]<1e9)for(const e of G[a])if(E[e].cap>0&&d[a]+E[e].cost<d[E[e].b]-1e-9){d[E[e].b]=d[a]+E[e].cost;from[E[e].b]=e;ch=true}if(!ch)break}
  if(d[T]>=1e9)break;let f=1e9;for(let a=T;a!==S;a=E[from[a]^1].b)f=Math.min(f,E[from[a]].cap);for(let a=T;a!==S;a=E[from[a]^1].b){E[from[a]].cap-=f;E[from[a]^1].cap+=f}}
 have.forEach((c,i)=>{const o={};for(const e of G[1+i])if(!(e&1)&&E[e].b>n)if(E[e^1].cap>0)o[uses[E[e].b-1-n]]=E[e^1].cap;
  const k=Object.keys(o).sort((a,b)=>o[b]-o[a]);for(const u of k.slice(1))if(o[u]<3&&o[k[0]]+o[u]<=most(c,k[0],p)){o[k[0]]+=o[u];delete o[u]}
  const rest=CUTS[c].share-k.reduce((s,u)=>s+(o[u]||0),0);if(rest>0){o.mince=(o.mince||0)+rest;o.extra=true}out[c]=o});
 const w=weights(p),got={},useKg={};for(const c of cuts)for(const u in out[c])if(u!=='extra'){got[u]=(got[u]||0)+out[c][u];useKg[u]=(useKg[u]||0)+w.each[c]*out[c][u]/CUTS[c].share}
 return {out,kg:w.total,each:w.each,how:w.how,on:w.on,useKg,got,want:Object.fromEntries(want),cuts}}
export function ageing(cool,p){let [a,b]=cool.age;if(!b)return null;if(KIND==='pig')return [a,b];if(p.age==='old'||p.rut){if(cool.name==='Walk-in chiller'){a=Math.max(a,7);b=Math.max(b,10)}else a=b}if(p.age==='young'){a=Math.min(a,2);b=Math.max(2,Math.round(b*.6))}return [a,b]}
