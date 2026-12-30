// Writes data/kinds.js: what a hired butcher needs to know about each animal, so they can cut one kind while the app has another open.  node tools/kinds.mjs
import {execFileSync} from 'node:child_process';import {writeFileSync} from 'node:fs';
const one=k=>JSON.parse(execFileSync(process.execPath,['--input-type=module','-e',`globalThis.localStorage={getItem:x=>x==='cut-above-animal'?'${k}':null,setItem(){}};const A=await import('./data/animal.js'),K=await import('./js/keep.js');if(A.KIND!=='${k}')throw Error('${k}');const o={pipe:K.PIPE,name:{},card:{}};for(const j of K.PIPE){o.name[j]=A.JOBS[j].name;const c=K.pieceOf(j);if(c)o.card[j]=K.card(c)}console.log(JSON.stringify(o))`],{encoding:'utf8'}));
const out={};for(const k of ['deer','sheep','goat','pig','cattle','tahr','chamois'])out[k]=one(k);
writeFileSync('data/kinds.js','// Made by tools/kinds.mjs. Do not edit.\nexport const KINDS='+JSON.stringify(out)+';\n');console.log('kinds',Object.keys(out).length);
