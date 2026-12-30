// Before you cut: the whole animal in 3D. Turn it until you look from the right side, then zoom in on the spot.
import * as T from '../vendor/three.module.min.js';import {OrbitControls} from '../vendor/OrbitControls.js';import {mesh} from './view3d.js';import {VIEWS,tx} from '../data/animal.js';
const V=a=>new T.Vector3(...a),FAR=400;let F=null;const base=i=>i>40?i-40:i;
export const NAMES={1:'neck',2:'shoulder',3:'fore shank',4:'ribs',5:'backstrap',6:'rump',7:'flank',8:'silverside',9:'knuckle',10:'topside',11:'hind shank',12:'tenderloin',13:'bone',28:'neck bones',29:'leg bone',30:'leg bone',31:'head'};
async function make(){const R=new T.WebGLRenderer({antialias:true,alpha:true});R.setPixelRatio(Math.min(devicePixelRatio,2));R.toneMapping=T.ACESFilmicToneMapping;R.toneMappingExposure=1.45;R.domElement.className='f3';
 const sc=new T.Scene,cam=new T.OrthographicCamera(-1,1,1,-1,1,1000),g=new T.Group;sc.add(new T.HemisphereLight(0xfff1e6,0x54332c,1.7));
 // The light travels with you, so no side is ever dark.
 const k=new T.DirectionalLight(0xfff4e8,3),f=new T.DirectionalLight(0xbfd2ff,.9);k.position.set(-160,220,260);f.position.set(240,60,200);cam.add(k,f,k.target,f.target);k.target.position.set(0,0,-400);f.target.position.set(0,0,-400);sc.add(cam,g);
 const c=new OrbitControls(cam,R.domElement);c.enableDamping=true;c.dampingFactor=.12;c.enablePan=true;c.screenSpacePanning=true;c.zoomToCursor=true;c.minZoom=.8;c.maxZoom=9;c.rotateSpeed=.9;c.touches={ONE:T.TOUCH.ROTATE,TWO:T.TOUCH.DOLLY_PAN};
 R.domElement.addEventListener('webglcontextlost',()=>{if(F&&F.R===R&&F.o){const o=F.o;stop();o.done()}});
 return{R,sc,cam,c,g,W:230,layers:{}}}
// Which triangles belong to what is still on the deer.
function filter(m,keep){const g=m.mesh.geometry,full=m.full??=g.index.array,p=g.attributes.position.array,o=new Uint32Array(full.length);let n=0;for(let i=0;i<full.length;i+=3){const a=full[i];if(keep(m.id[a],p[a*3],p[a*3+2])){o[n++]=a;o[n++]=full[i+1];o[n++]=full[i+2]}}g.setIndex(new T.BufferAttribute(o.slice(0,n),1))}
async function state(v){const key=JSON.stringify([v.ids,v.skin,v.lay,v.org,v.sx,v.near]);if(F.key===key)return;const want={};if(v.ids.length)want.parts=1;if(v.skin==='open')want.open=1;else if(v.skin&&v.lay)want.lay=1;else if(v.skin)want.skin=1;if(v.org)want.organs=1;
 const L=await Promise.all(Object.keys(want).map(async n=>[n,await mesh(n)]));if(!F)return;for(const k in F.layers)F.layers[k].mesh.visible=false;
 for(const [n,m] of L){F.layers[n]=m;F.g.add(m.mesh);if(n==='parts')Object.assign(m.mesh.material,{clearcoat:.2,roughness:.52});m.mesh.visible=true;if(n==='parts'){const S=new Set(v.ids);filter(m,(id,x,z)=>S.has(id)&&(!v.near||id>40||z<.3))}if(n==='skin')filter(m,(id,x)=>x<v.sx)}F.key=key}
function size(){const b=F.box,w=b.clientWidth,h=b.clientHeight;if(!w||!h)return;F.R.setSize(w,h,false);const a=w/h;F.ar=a;F.half=a>4/3?F.W*.75/2:F.W/a/2;Object.assign(F.cam,{top:F.half,bottom:-F.half,left:-F.half*a,right:F.half*a});F.cam.updateProjectionMatrix();F.dirty=true}
// Where a point of the animal is on screen, 0 to 1.
const at=p=>{const q=p.clone().project(F.cam);return[(q.x+1)/2,(1-q.y)/2]};
const wide=()=>F.half*2*4/3/F.cam.zoom; // width in cm of the picture you see now
const dir=()=>F.cam.getWorldDirection(new T.Vector3);
// o: {view, zoom:[x,y,k], box, ask(state), done(), keepCam, whole, spot, parts}
export async function start(o){F??=await make();const v=o.world?{...VIEWS.meat,near:0}:VIEWS[o.view];F.box=o.box;F.o=o;F.v=v;F.end=false;F.auto=null;o.box.append(F.R.domElement);F.c.enabled=true;size();if(v.d[1]>.98&&v.skin===1)v.lay=1;await state(v);if(!F||F.o!==o)return;
 // Pictures from above the belly show the deer on its back, so lay the 3D one on its back too.
 const flip=v.d[1]>.98&&v.skin?1:0,X=p=>flip?new T.Vector3(p.x,-p.y,-p.z):p;if(flip!==F.flip)F.last=null;F.flip=flip;F.g.rotation.x=flip?Math.PI:0;F.g.updateMatrixWorld(true);
 const f=X(V(v.d)),u=X(V(v.u)),r=f.clone().cross(u).normalize();F.up=u;F.f=f;F.tw=v.w;F.mid=X(V(v.c));if(o.zoom){const [x,y,k]=o.zoom,g=t=>Math.max(0,Math.min(1,(t*k-.5)/(k-1)))*(1-1/k)+.5/k;F.mid.add(r.clone().multiplyScalar((g(x)-.5)*v.w)).add(u.clone().multiplyScalar(-(g(y)-.5)*v.w*.75));F.tw=v.w/k}
 // the spot to look for: where the work starts, not just the middle of the picture
 const [x,y]=o.spot||[.5,.5];F.spot=o.world?V(o.world):X(V(v.c)).add(r.multiplyScalar((x-.5)*v.w)).add(u.clone().multiplyScalar(-(y-.5)*v.w*.75));
 F.any=!!o.world;if(o.world){F.mid=F.spot.clone();F.tw=95}const all=X(V(o.bench?v.c:[-14,80,0])),W=o.bench?v.w*1.7:230;F.W=W;size();
 // Start from the whole animal, a little to one side of where you looked last.
 const d0=F.last||new T.Vector3(.35,-.22,1).normalize(),t=all,flat=Math.abs(d0.y)>.93?new T.Vector3(d0.x*.4+.2,d0.y*.75,d0.z*.4+.55).normalize():d0;F.cam.up.set(0,1,0);F.cam.zoom=1;F.c.target.copy(t);F.cam.position.copy(t).addScaledVector(flat,-FAR);F.cam.lookAt(t);F.cam.updateProjectionMatrix();F.c.saveState();F.c.update();F.dirty=true;hook();if(!F.raf)loop()}
function loop(){F.raf=requestAnimationFrame(loop);if(!F.box?.isConnected){return}if(F.box.clientWidth!==F.bw||F.box.clientHeight!==F.bh){F.bw=F.box.clientWidth;F.bh=F.box.clientHeight;size()}
 if(F.auto)F.auto(performance.now());else if(!F.end)F.c.update();const k=F.cam.matrixWorld.elements.map(x=>x.toFixed(3)).join()+F.cam.zoom.toFixed(3);if(k!==F.k||F.dirty){F.k=k;F.dirty=false;F.R.render(F.sc,F.cam);F.o.ask?.(status())}}
// How close you are: turned the right way, zoomed in, and which way to swipe if not.
export function status(){const d=dir(),cos=Math.max(-1,Math.min(1,d.dot(F.f))),ang=Math.acos(cos)*180/Math.PI,p=at(F.spot),near=F.tw>200||wide()<=Math.min(F.tw*1.55,F.o.bench?999:185),mid=p[0]>.1&&p[0]<.9&&p[1]>.08&&p[1]<.92,turned=F.any||ang<32;
 // drag: the finger direction that brings you round. Right on screen is +x, down is +y.
 const s=q=>{const w=new T.Spherical().setFromVector3(q);return[w.theta,w.phi]},[a,b]=s(d.clone().negate()),[A,B]=s(F.f.clone().negate());let t=A-a;while(t>Math.PI)t-=2*Math.PI;while(t<-Math.PI)t+=2*Math.PI;if(B<.35||B>2.79)t=0;return{turned,near:near&&mid,ang,at:p,drag:[-t,b-B],wide:wide(),tw:F.tw}}
function check(){if(F.end||F.auto)return;const s=status();if(s.turned&&s.near)land()}
// Glide to exactly the camera the picture was made with, then hand over.
function land(ms=520){if(F.end)return;F.end=true;F.c.enabled=false;glide(F.any?null:F.f,ms,()=>{const o=F?.o;if(F)F.last=dir().clone();o?.done()})}
function glide(f,ms,then,zoom=true){f??=dir();const c=F.cam,q0=c.quaternion.clone(),p0=F.c.target.clone(),z0=c.zoom,up=F.any||!zoom?new T.Vector3(0,1,0):F.up,q1=new T.Quaternion().setFromRotationMatrix(new T.Matrix4().lookAt(new T.Vector3,f,up)),p1=zoom?F.mid.clone():p0,z1=zoom?(F.ar>4/3?F.half*2/(F.tw*.75):F.half*2*F.ar/F.tw):z0,t0=performance.now(),g=F;
 F.auto=t=>{const k=Math.min(1,(t-t0)/ms),e=k*k*(3-2*k),q=q0.clone().slerp(q1,e),p=p0.clone().lerp(p1,e);c.quaternion.copy(q);c.position.copy(p).addScaledVector(new T.Vector3(0,0,1).applyQuaternion(q),FAR);c.zoom=z0*(z1/z0)**e;c.updateProjectionMatrix();c.updateMatrixWorld();F.c.target.copy(p);if(k>=1){g.auto=null;F.dirty=true;then()}}}
// "Turn it for me": turns first, then zooms, slowly enough to follow.
export function help(){if(!F||F.end||F.auto)return;F.end=true;F.c.enabled=false;const go=()=>{F.end=false;land(1000)};F.any?go():glide(F.f.clone(),1100,go,false)}
export function zoom(k){if(!F||F.auto||F.end)return;const c=F.cam,s=status();if(k>1&&(s.turned||s.near))F.c.target.lerp(F.spot,.55);const d=dir();c.zoom=Math.max(.8,Math.min(9,c.zoom*k));c.position.copy(F.c.target).addScaledVector(d,-FAR);c.updateProjectionMatrix();F.dirty=true;setTimeout(()=>F&&check(),120)}
function hook(){if(F.hooked)return;F.hooked=true;const e=F.R.domElement,P=new Map;let moved=false,s=null;
 e.addEventListener('pointerdown',v=>{P.set(v.pointerId,1);if(P.size===1){moved=false;s=[v.clientX,v.clientY,performance.now()]}else moved=true;F.held=true;F.o.touched?.()});e.addEventListener('pointermove',v=>{if(s&&Math.hypot(v.clientX-s[0],v.clientY-s[1])>9)moved=true});
 const up=v=>{P.delete(v.pointerId);if(P.size)return;F.held=false;if(!moved&&s&&v.type==='pointerup')tap(v);else setTimeout(()=>F&&!F.held&&check(),260);s=null};e.addEventListener('pointerup',up);e.addEventListener('pointercancel',up);e.addEventListener('wheel',()=>setTimeout(()=>F&&check(),350),{passive:true})}
// A tap means "it is here". Right place and right side: zoom in. Otherwise say what you tapped.
function tap(v){if(F.end||F.auto)return;const r=F.R.domElement.getBoundingClientRect(),x=(v.clientX-r.left)/r.width,y=(v.clientY-r.top)/r.height,ray=new T.Raycaster;ray.setFromCamera(new T.Vector2(x*2-1,1-y*2),F.cam);
 const h=ray.intersectObjects(Object.values(F.layers).map(m=>m.mesh).filter(m=>m.visible))[0],L=h&&Object.entries(F.layers).find(([,m])=>m.mesh===h.object),id=L&&L[0]==='parts'?base(L[1].id[h.face.a]):0,s=status(),d=Math.hypot((x-s.at[0])*F.ar,y-s.at[1]),hit=d<Math.max(.13,Math.min(.3,.11*F.cam.zoom))||!!F.o.parts?.includes(id);
 if(hit&&s.turned)return land(700);F.o.tapped?.({hit,turned:s.turned,name:tx(NAMES[id]||''),air:!h})}
// Lights up pieces, so you can see what you are looking for.
export function glow(ids){const m=F?.layers.parts;if(!m)return;const a=m.mesh.geometry.attributes.color;m.base??=a.array.slice();a.array.set(m.base);if(ids)for(let i=0;i<m.id.length;i++)if(ids.includes(base(m.id[i]))){a.array[i*3]=m.base[i*3]*.6+.36;a.array[i*3+1]=m.base[i*3+1]*.6+.22;a.array[i*3+2]=m.base[i*3+2]*.6+.02}a.needsUpdate=true;F.dirty=true}
export const forget=()=>{if(F)F.last=null};
export function stop(){if(!F)return;cancelAnimationFrame(F.raf);const g=F;F=null;for(const k in g.layers){const m=g.layers[k];g.g.remove(m.mesh);if(m.full)m.mesh.geometry.setIndex(new T.BufferAttribute(m.full,1));if(m.base){m.mesh.geometry.attributes.color.array.set(m.base);m.mesh.geometry.attributes.color.needsUpdate=true}m.mesh.geometry.dispose();m.mesh.visible=true}g.c.dispose();g.R.dispose();g.R.forceContextLoss();g.R.domElement.remove()}
