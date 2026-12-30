// The moving parts of the meat works: the belt, the robot arms and the truck at the dock.
import * as T from '../vendor/three.module.min.js';
const cl=(x,a,b)=>Math.max(a,Math.min(b,x)),ease=x=>{x=cl(x,0,1);return x*x*(3-2*x)};
export function life(L,lv){const G=new T.Group,M=(c,r=.45,m=0)=>new T.MeshStandardMaterial({color:c,roughness:r,metalness:m,envMapIntensity:.75}),yel=M(0xe08a12,.38),dark=M(0x202225,.5),steel=M(0xc4c9cd,.28,1),white=M(0xe9ecee,.35),red=M(0x8c1717,.4),tyre=M(0x141414,.85),card=M(0xa9825a,.85);
 const box=(p,m,w,h,d,x=0,y=0,z=0)=>{const q=new T.Mesh(new T.BoxGeometry(w,h,d),m);q.position.set(x,y,z);p.add(q);return q},cyl=(p,m,a,b,h,x=0,y=0,z=0,rx=0,rz=0)=>{const q=new T.Mesh(new T.CylinderGeometry(a,b,h,28),m);q.position.set(x,y,z);q.rotation.set(rx,0,rz);p.add(q);return q};
 // A six-joint arm like the ones in real plants: turning base, two long links, and a wrist with a spinning blade.
 const arms=[];function arm(x,z,i){const g=new T.Group;g.position.set(x,.6,z);cyl(g,dark,.24,.27,.12,0,.06);const turn=new T.Group;g.add(turn);cyl(turn,yel,.19,.23,.30,0,.25);box(turn,yel,.30,.26,.24,0,.46);const up=new T.Group;up.position.set(0,.52,0);turn.add(up);cyl(up,dark,.125,.125,.36,0,0,0,0,Math.PI/2);const u=box(up,yel,.17,.72,.20,0,.36);u.geometry.translate(0,0,0);cyl(up,yel,.12,.12,.19,0,.72,0,0,Math.PI/2);cyl(up,dark,.05,.05,.24,0,.72,0,0,Math.PI/2);const fo=new T.Group;fo.position.y=.72;up.add(fo);box(fo,yel,.15,.17,.30,0,.03,.05);cyl(fo,yel,.055,.085,.62,0,.03,.46,Math.PI/2);const wr=new T.Group;wr.position.set(0,.03,.80);fo.add(wr);cyl(wr,dark,.06,.06,.12,0,0,0,0,Math.PI/2);cyl(wr,steel,.035,.045,.16,0,-.10);const bl=cyl(wr,steel,.12,.12,.006,0,-.19);box(wr,red,.03,.03,.03,.05,-.03,.05);
  G.add(g);arms.push({g,turn,up,fo,wr,bl,t:i*2.3})}
 L.arms.forEach((a,i)=>arm(...a,i));
 // The truck backs up to the open roller door, so from inside you see its back.
 const tr=new T.Group;box(tr,white,2.5,2.6,.05,-0,0,0).visible=false;for(const s of[-1,1])box(tr,white,.06,2.6,7,s*1.25,2.2,3.5);box(tr,white,2.56,.06,7,0,3.5,3.5);box(tr,steel,2.5,.10,7,0,.88,3.5);box(tr,white,2.5,2.6,.05,0,2.2,7);for(const s of[-1,1]){box(tr,steel,.05,2.62,.05,s*1.25,2.2,0);const d=box(tr,white,1.2,2.55,.045,s*1.86,2.2,.05);d.rotation.y=s*.25;box(tr,red,.16,.10,.04,s*1.1,.76,0);for(const z of[2.2,3.3]){cyl(tr,tyre,.46,.46,.28,s*1.02,.46,z,0,Math.PI/2)}}
 const load=new T.Group;for(let i=0;i<18;i++)box(load,card,.56,.40,.5,-.75+(i%3)*.75,1.14+(i/9|0)*.42,1.0+((i/3|0)%3)*.6);tr.add(load);box(tr,dark,2.3,.12,.3,0,.70,.1);tr.position.set(L.dock[0],0,L.dock[1]);G.add(tr);
 let t=0,out=0,goodsIn=0;const trays=[];
 return{G,trays,set(list){trays.length=0;trays.push(...list)},
  // The truck leaves when something was delivered or picked up, and the next one backs in.
  did(d){if((d.lorry||d.ship)&&out<=0){out=16;goodsIn=d.lorry?0:1}},
  step(dt,busy){t+=dt;const n=[0,1,3,3][lv('robot')],fast=lv('robot')>2?1.9:1;arms.forEach((a,i)=>{a.g.visible=i<n;if(!a.g.visible)return;const on=busy?1:0;a.w=(a.w??0)+(on-(a.w??0))*Math.min(1,dt*2);a.t+=dt*fast*(.25+.75*a.w);const k=a.t*1.15,s=Math.sin(k),c=Math.cos(k*.5),w=a.w;a.turn.rotation.y=c*.55*w;const dip=ease(.5+.5*Math.sin(k*2))*w;a.up.rotation.x=.18+.30*dip+.05*s*w;a.fo.rotation.x=.52+.26*dip;a.wr.rotation.x=-(a.up.rotation.x+a.fo.rotation.x);a.bl.rotation.y+=dt*26*w});
   const run=busy||lv('ship')||lv('robot');const [x0,x1]=L.belt;trays.forEach((g,i)=>{g.position.x=x0+((i*(x1-x0)/trays.length+(this.run||0))%(x1-x0))});if(run)this.run=(this.run||0)+dt*.28*(lv('robot')>2?1.8:1);
   tr.visible=lv('lorry')+lv('ship')>0;if(out>0){out-=dt;const q=16-out;tr.position.z=L.dock[1]+(q<5?ease(q/5)*26:q<9?26:26*(1-ease((q-9)/6)));load.visible=q<7?!!goodsIn:!goodsIn}}}}
