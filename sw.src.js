// Offline support. tools/build.py writes sw.js from this file.
const V='__V__',CORE='core-'+V,FILES=__FILES__;
self.addEventListener('install',e=>e.waitUntil((async()=>{const c=await caches.open(CORE);await Promise.all(FILES.map(async f=>{const r=await fetch(f,{cache:'reload'});if(!r.ok)throw Error(f);await c.put(f,r)}));
 if(await caches.has('pack-deer')){const p=await caches.open('pack-new');const l=await(await fetch('pack-deer.json',{cache:'reload'})).json();for(const f of l.files){const r=await fetch(f,{cache:'reload'});if(!r.ok)throw Error(f);await p.put(f,r)}}})()));
self.addEventListener('activate',e=>e.waitUntil((async()=>{for(const k of await caches.keys())if(k.startsWith('core-')&&k!==CORE)await caches.delete(k);
 if(await caches.has('pack-new')){const n=await caches.open('pack-new');await caches.delete('pack-deer');const p=await caches.open('pack-deer');for(const q of await n.keys())await p.put(q,await n.match(q));await caches.delete('pack-new')}await self.clients.claim()})()));
self.addEventListener('message',e=>{if(e.data==='go')self.skipWaiting()});
self.addEventListener('fetch',e=>{const u=new URL(e.request.url);if(e.request.method!=='GET'||u.origin!==location.origin)return;
 e.respondWith((async()=>{const q=e.request.mode==='navigate'?'./':e.request;if(e.request.cache==='reload')return fetch(e.request);const h=await(await caches.open(CORE)).match(q,{ignoreSearch:true})||(await caches.has('pack-deer')&&await(await caches.open('pack-deer')).match(q,{ignoreSearch:true}));return h||fetch(e.request)})())});
