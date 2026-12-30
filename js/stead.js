// The rules of the farm: what the animals need, how they grow, and what goes wrong if you forget them.
import {S,save} from './store.js';import {PACKS} from '../data/animal.js';import {STOCK,NAMES,BALE,FEE,KNOWN} from '../data/farm.js';
export {STOCK,NAMES,BALE,FEE,KNOWN};
const lv=id=>S.fit[id]||0,R=Math.random,cl=x=>Math.max(0,Math.min(1,x)),r2=x=>Math.round(x*100)/100;
export const pads=()=>S.farm.pads,open=()=>[0,1,2,3,4][lv('land')],holds=()=>[0,4,5,7,10][lv('land')],barn=()=>[10,30,80,200][lv('barn')];
export const grown=a=>a.age>=1,fit=a=>a.hp>=.75?3:a.hp>=.45?2:1,count=()=>S.farm.pads.reduce((n,p)=>n+p.own.length,0);
export function ready(){while(S.farm.pads.length<open())S.farm.pads.push({k:null,own:[],wat:1,hay:1,fen:1})}
export const name=(k,a)=>`${NAMES[k][+(a.sex==='m')]}`;
export const need=p=>Math.max(1,Math.ceil(p.own.reduce((n,a)=>n+STOCK[p.k].hay*(.5+.5*Math.min(1,a.age)),0)));
const born=(k,age)=>({sex:R()<.5?'m':'f',age,hp:.9,id:S.farm.id=(S.farm.id||0)+1});
// Buying: a paddock holds one kind at a time.
export function canBuy(i,k){const p=S.farm.pads[i];return p&&(!p.own.length||p.k===k)&&p.own.length<holds()&&S.money>=STOCK[k].p}
export function buyStock(i,k){if(!canBuy(i,k))return null;const p=S.farm.pads[i];S.money-=STOCK[k].p;p.k=k;const a=born(k,.15);if(p.own.length)a.sex=p.own.some(x=>x.sex==='f')?(p.own.some(x=>x.sex==='m')?a.sex:'m'):'f';p.own.push(a);save();return a}
export function buyHay(n){n=Math.min(n,barn()-S.farm.bales,Math.floor(S.money/BALE));if(n<=0)return 0;S.farm.bales+=n;S.money-=n*BALE;save();return n}
export function water(i){S.farm.pads[i].wat=1;save()}
export function feed(i){const p=S.farm.pads[i],n=need(p);if(S.farm.bales<n)return false;S.farm.bales-=n;p.hay=1;save();return n}
export function mend(i){const p=S.farm.pads[i],c=[5,8,14,20][lv('fence')];if(S.money<c)return 0;S.money-=c;p.fen=1;save();return c}
export const mendCost=()=>[5,8,14,20][lv('fence')];
export function gone(i,id){const p=S.farm.pads[i];p.own=p.own.filter(a=>a.id!==id);if(!p.own.length)p.k=null;save()}
const tell=t=>{(S.farm.news??=[]).push(t);if(S.farm.news.length>5)S.farm.news.shift()},some=(n,w)=>`${n===1?'A':n} ${w}`;
// One day on the farm.
export function farmDay(){const hand=S.staff.includes('farmhand');for(const [i,p] of S.farm.pads.entries()){if(!p.own.length)continue;const k=p.k,Q=STOCK[k],where=`paddock ${i+1}`,many=PACKS[k].many;
  if(hand){p.wat=1;if(p.hay<.4&&S.farm.bales<need(p))buyHay(need(p)*3);if(p.hay<.4&&S.farm.bales>=need(p)){S.farm.bales-=need(p);p.hay=1}if(p.fen<.4){p.fen=1;S.money=Math.max(0,S.money-mendCost())}}
  if(lv('barn')>2&&p.hay<.4&&S.farm.bales>=need(p)){S.farm.bales-=need(p);p.hay=1}if(lv('water')>2)p.wat=1;
  const wet=p.wat>.02,fed=p.hay>.02;for(const a of p.own){a.age=r2(Math.min(2,a.age+(wet&&fed?1:wet||fed?.4:0)/Q.days));a.hp=r2(Math.max(.1,cl(a.hp+(wet&&fed?.15:wet||fed?-.15:-.35))))}
  if(!wet||!fed)tell(`The ${many} in ${where} ran out of ${!wet&&!fed?'water and hay':!wet?'water':'hay'}. They stopped growing and lost condition.`);
  p.wat=r2(cl(p.wat-[1,.34,.15,0][lv('water')]));p.hay=r2(cl(p.hay-[.5,.34,.2,.2][lv('barn')]));p.fen=r2(cl(p.fen-[.24,.12,.06,.015][lv('fence')]*(.6+R()*.8)));
  if(p.fen<.12&&R()<.55){const a=p.own.splice(R()*p.own.length|0,1)[0];tell(`${name(k,a)} got out through the broken fence in ${where}, and is gone.`);if(!p.own.length)p.k=null;continue}
  const mum=p.own.some(a=>a.sex==='f'&&grown(a)&&a.hp>=.7),dad=p.own.some(a=>a.sex==='m'&&grown(a));if(mum&&dad&&p.own.length<holds()&&R()<Q.born*2.2){const n=k==='pig'?Math.min(holds()-p.own.length,2+(R()*2|0)):1;for(let j=0;j<n;j++)p.own.push(born(k,.02));tell(`${some(n,Q.young[+(n>1)])} ${n>1?'were':'was'} born in ${where}.`)}}}
export const news=()=>{const n=S.farm.news||[];S.farm.news=[];if(n.length)save();return n};
// ---- people who bring you an animal of their own
export const known=()=>S.rep>=KNOWN;
export function knock(){const f=Math.min(1,(S.rep-KNOWN)/340);if(!known()||S.offer||S.day-(S.asked??-9)<(f<.3?4:f<.7?3:2)||R()>.2+.6*f)return;S.asked=S.day;const L=Object.keys(FEE).filter(k=>PACKS[k]&&(k!=='cattle'||S.rep>=150)),a=L[R()*L.length|0];S.offer={a,sex:R()<.5?'f':'m',who:R()*10|0,gutted:R()<.5,fee:Math.round(FEE[a]*(1+Math.min(1,(S.rep-KNOWN)/300))/5)*5}}
export const fame=n=>{S.rep=Math.max(0,(S.rep||0)+n)};
// Their animal is finished: they pay for how well it was cut.
// Payments wait in a list until you have seen them, so none goes by unnoticed.
export const due=o=>Math.round(o.fee*(1+.35*lv('shell'))/5)*5;
export function settle(c){const o=c.own,avg=o.n?o.got/o.n:1,pay=Math.round(due(o)*(avg>=2.6?1.1:avg>=2?1:avg>=1.3?.75:.45));S.money+=pay;S.earned+=pay;const up=avg>=2.6?8:avg>=2?5:avg>=1.3?1:-6;fame(up);const L=S.paid?[].concat(S.paid):[];L.push({who:o.who,a:c.a,pay,up,s:Math.round(avg)});S.paid=L;return L.at(-1)}
