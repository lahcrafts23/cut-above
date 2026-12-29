// Works out which cut goes to which use, for the split the person asked for.
import {CUTS,USES,FIT,A,KIND} from '../data/animal.js';
export const boneless=p=>p.kg*((A.yield||{live:.352,gutted:.48,carcass:.64})[p.weighed]||.48)*[1,.92,.82][p.damage||0];
export function fit(cut,use,p){let f=FIT[cut][use]?.[0]||0;const old=p.age==='old'||p.rut;
 if(use==='steak'&&f){if(old&&['topside','knuckle','silverside','shoulder'].includes(cut))f=Math.max(1,f-1);if(old&&cut==='rump')f=2;if(p.age==='young'&&cut==='topside')f=3}
 return f}
// Only part of these cuts really makes steak.
const PART={shoulder:{steak:4},silverside:{steak:5}},most=(c,u)=>PART[c]?.[u]||1e3;
export function split(uses){const on=Object.entries(uses).filter(([u,n])=>USES[u]&&n>0),t=on.reduce((s,[,n])=>s+n,0);return on.map(([u,n])=>[u,n/t*100])}
// Smallest-cost flow, one percent at a time: cuts -> uses. Going over a target is allowed but costs.
export function plan(p){const want=split(p.uses),uses=want.map(w=>w[0]),cuts=Object.keys(CUTS),out={},left=want.map(w=>w[1]);
 const free=[];for(const c of cuts){const o=p.pick?.[c];if(o&&uses.includes(o)){out[c]={[o]:CUTS[c].share};left[uses.indexOf(o)]-=CUTS[c].share}else free.push(c)}
 const have=[];for(const c of free){if(uses.some(u=>fit(c,u,p)))have.push(c);else{const alt=['mince','slow','curry','steak'].sort((a,b)=>fit(c,b,p)-fit(c,a,p))[0];out[c]={[alt]:CUTS[c].share,extra:true}}}
 const n=have.length,m=uses.length,S=0,T=n+m+1,E=[],G=Array.from({length:T+1},()=>[]);
 const add=(a,b,cap,cost)=>{G[a].push(E.length);E.push({b,cap,cost});G[b].push(E.length);E.push({b:a,cap:0,cost:-cost})};
 have.forEach((c,i)=>{add(S,1+i,CUTS[c].share,0);uses.forEach((u,j)=>{const f=fit(c,u,p);if(f)add(1+i,1+n+j,most(c,u),-f*10-(f===3?4:0))})});
 uses.forEach((u,j)=>{add(1+n+j,T,Math.max(0,Math.round(left[j])),0);add(1+n+j,T,1e3,26)});
 for(;;){const d=Array(T+1).fill(1e9),from=[];d[S]=0;for(let k=0;k<=T;k++){let ch=false;for(let a=0;a<=T;a++)if(d[a]<1e9)for(const e of G[a])if(E[e].cap>0&&d[a]+E[e].cost<d[E[e].b]-1e-9){d[E[e].b]=d[a]+E[e].cost;from[E[e].b]=e;ch=true}if(!ch)break}
  if(d[T]>=1e9)break;let f=1e9;for(let a=T;a!==S;a=E[from[a]^1].b)f=Math.min(f,E[from[a]].cap);for(let a=T;a!==S;a=E[from[a]^1].b){E[from[a]].cap-=f;E[from[a]^1].cap+=f}}
 have.forEach((c,i)=>{const o={};for(const e of G[1+i])if(!(e&1)&&E[e].b>n)if(E[e^1].cap>0)o[uses[E[e].b-1-n]]=E[e^1].cap;
  const k=Object.keys(o).sort((a,b)=>o[b]-o[a]);for(const u of k.slice(1))if(o[u]<3&&o[k[0]]+o[u]<=most(c,k[0])){o[k[0]]+=o[u];delete o[u]}
  const rest=CUTS[c].share-k.reduce((s,u)=>s+(o[u]||0),0);if(rest>0){o.mince=(o.mince||0)+rest;o.extra=true}out[c]=o});
 const kg=boneless(p),got={};for(const c of cuts)for(const u in out[c])if(u!=='extra')got[u]=(got[u]||0)+out[c][u];
 return {out,kg,got,want:Object.fromEntries(want),cuts}}
export function ageing(cool,p){let [a,b]=cool.age;if(!b)return null;if(KIND==='pig')return [a,b];if(p.age==='old'||p.rut){if(cool.name==='Walk-in chiller'){a=Math.max(a,7);b=Math.max(b,10)}else a=b}if(p.age==='young'){a=Math.min(a,2);b=Math.max(2,Math.round(b*.6))}return [a,b]}
