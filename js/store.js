import {START} from '../data/gear.js';
const KEY='cut-above',base=()=>({v:1,seen:false,kits:{bush:[...START.bush],home:[...START.home]},help:'full',passed:0,best:{},where:{},job:null,plan:{species:'Red deer',kg:75,weighed:'gutted',age:'adult',sex:'hind',rut:false,wild:true,damage:0,uses:{steak:40,curry:40,mince:20},pick:{}}});
function load(){try{const s=JSON.parse(localStorage.getItem(KEY));return s&&s.v===1?merge(s):base()}catch{return base()}}
function merge(s){const b=base();return {...b,...s,kits:{...b.kits,...s.kits},plan:{...b.plan,...s.plan}}}
export const S=load();
export const save=()=>{try{localStorage.setItem(KEY,JSON.stringify(S))}catch{}};
export const backup=()=>JSON.stringify({app:KEY,saved:new Date().toISOString(),data:S});
export function restore(text){const j=JSON.parse(text);if(j.app!==KEY||j.data?.v!==1||!Array.isArray(j.data.kits?.bush)||!Array.isArray(j.data.kits?.home)||typeof j.data.plan!=='object')throw Error('bad file');Object.assign(S,merge(j.data));save()}
