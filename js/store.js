import {START} from '../data/gear.js';import {KIND,PACKS,DEER} from '../data/animal.js';
// Gear and settings are shared. Levels, lessons, plan and job are kept for each animal.
const KEY='cut-above',MINE=['cut','cbest','run','passed','best','learn','plan','job','where','stock','carc'],base=()=>({v:1,money:0,earned:0,owned:[],handle:'',days:{n:0,last:''},daily:'',sound:true,stock:{},carc:null,tools:['hunt'],seen:false,kits:{bush:[...START.bush],home:[...START.home]},help:'full',passed:0,best:{},cut:null,cbest:{},run:null,where:{},job:null,plan:{species:DEER?'Red deer':PACKS[KIND].name,kg:DEER?75:Math.round(PACKS[KIND].kg*(KIND==='pig'?.8:.7)),weighed:'gutted',age:'adult',sex:'hind',rut:false,wild:DEER,damage:0,uses:{steak:40,curry:40,mince:20},pick:{}}});
const read=k=>{try{return JSON.parse(localStorage.getItem(k))}catch{return null}};
function load(){const s=read(KEY);if(!s||s.v!==1)return base();if(DEER)return merge(s);const m=read(KEY+':'+KIND)||{passed:Math.min(2,s.passed||0)},b=base();const o=merge({...s,...Object.fromEntries(MINE.map(k=>[k,b[k]])),...m});if(!m.learn)delete o.learn;if(s.learn?.first)(o.learn??={did:[],named:[],first:true}).first=true;return o}
// Which of the nine topics have cutting in them, in order. Older saves had one set of levels for both.
export const CARVE=[4,5,6,7,9];
function merge(s){const b=base();s={...s,cut:s.cut??CARVE.filter(n=>n<=(s.passed||0)).length};return {...b,...s,kits:{...b.kits,...s.kits},plan:{...b.plan,...s.plan}}}
export const S=load();
export const save=()=>{try{if(DEER)localStorage.setItem(KEY,JSON.stringify(S));else{const s=read(KEY)||base(),o={...s,...S};for(const k of MINE)o[k]=s[k];localStorage.setItem(KEY,JSON.stringify(o));localStorage.setItem(KEY+':'+KIND,JSON.stringify(Object.fromEntries(MINE.map(k=>[k,S[k]]))))}}catch{}};
export const backup=()=>JSON.stringify({app:KEY,saved:new Date().toISOString(),data:DEER?S:read(KEY)||base(),more:Object.fromEntries(Object.keys(PACKS).map(k=>[k,read(KEY+':'+k)]).filter(x=>x[1]))});
export function restore(text){const j=JSON.parse(text);if(j.app!==KEY||j.data?.v!==1||!Array.isArray(j.data.kits?.bush)||!Array.isArray(j.data.kits?.home)||typeof j.data.plan!=='object')throw Error('bad file');localStorage.setItem(KEY,JSON.stringify(j.data));for(const k in PACKS){const m=j.more?.[k];if(k!=='deer'&&m&&typeof m==='object')localStorage.setItem(KEY+':'+k,JSON.stringify(m))}for(const k in S)delete S[k];Object.assign(S,load());save()}
export function wipe(){for(const k of ['cut-above-animal',KEY,...Object.keys(PACKS).map(k=>KEY+':'+k)])localStorage.removeItem(k)}
