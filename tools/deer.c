// Builds every deer picture and 3D mesh from one signed-distance model.
// cc -O3 -ffast-math -fopenmp deer.c -lm -o deer && ./deer <outdir>
// Units: cm. x: head(-) to tail(+), y: up, z: side (mirrored).
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct{float x,y,z;}V;
static V v(float x,float y,float z){V r={x,y,z};return r;}
static V sub(V a,V b){return v(a.x-b.x,a.y-b.y,a.z-b.z);} static V add(V a,V b){return v(a.x+b.x,a.y+b.y,a.z+b.z);}
static V mul(V a,float k){return v(a.x*k,a.y*k,a.z*k);} static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static float len(V a){return sqrtf(dot(a,a));} static V norm(V a){return mul(a,1/(len(a)+1e-9f));}
static float cl(float x,float a,float b){return x<a?a:x>b?b:x;}
static float mixf(float a,float b,float t){return a+(b-a)*t;}
static float ss(float a,float b,float x){x=cl((x-a)/(b-a),0,1);return x*x*(3-2*x);}
static float cone(V p,V a,V b,float r1,float r2){V d=sub(b,a),q=sub(p,a);float t=cl(dot(q,d)/dot(d,d),0,1);return len(sub(q,mul(d,t)))-mixf(r1,r2,t);}
static float ell(V p,V c,V r){V q=sub(p,c);V a=v(q.x/r.x,q.y/r.y,q.z/r.z),b=v(a.x/r.x,a.y/r.y,a.z/r.z);float k0=len(a),k1=len(b);return k1<1e-6f?-fminf(r.x,fminf(r.y,r.z)):k0*(k0-1)/k1;}
static float smin(float a,float b,float k){float h=fmaxf(k-fabsf(a-b),0)/k;return fminf(a,b)-h*h*k*.25f;}
static float hash(int x,int y,int z){unsigned n=x*374761393u+y*668265263u+z*2147483647u;n=(n^(n>>13))*1274126177u;return ((n^(n>>16))&0xffff)/65535.f;}
static float noise(V p){int x=floorf(p.x),y=floorf(p.y),z=floorf(p.z);float a=p.x-x,b=p.y-y,c=p.z-z;a=a*a*(3-2*a);b=b*b*(3-2*b);c=c*c*(3-2*c);
 #define H(i,j,k) hash(x+i,y+j,z+k)
 return mixf(mixf(mixf(H(0,0,0),H(1,0,0),a),mixf(H(0,1,0),H(1,1,0),a),b),mixf(mixf(H(0,0,1),H(1,0,1),a),mixf(H(0,1,1),H(1,1,1),a),b),c);}
static float fbm(V p){return noise(p)*.5f+noise(mul(p,2.03f))*.27f+noise(mul(p,4.1f))*.15f+noise(mul(p,8.3f))*.08f;}
static V mx(V a,V b,float t){return add(mul(a,1-t),mul(b,t));}
// part ids
enum{NONE,NECK,SHOULDER,FSHANK,RIBS,BACKSTRAP,RUMP,FLANK,SILVER,KNUCKLE,TOPSIDE,HSHANK,TENDER,BONE,HIDE,HOOF,EYE,ANTLER,NOSE,RUMEN,GUT,LIVER,LUNG,HEART,KIDNEY,CAVITY,BELLYFUR,FAT,NID};
typedef struct{int skin,muscle,bones,organs,open;unsigned off;float skinx;int half;}Scene;
static Scene S;static int MESH=0; // meshes skip fur detail; the shader adds it
#define OFF(i) (S.off>>(i)&1)
typedef struct{float d;int id;float r1,r2;}R; // r1,r2: two nearest parts, for the seams between them
static __thread float GAP=9;
static void u(R*r,float d,int id,float k){if(d<r->r1){r->r2=r->r1;r->r1=d;}else if(d<r->r2)r->r2=d;if(d<r->d)r->id=id;r->d=k>0?smin(r->d,d,k):fminf(r->d,d);}
static float torso(V p){ // smooth trunk volume, used by hide, ribs and cavity
 float d=ell(p,v(-22,80,0),v(33,24.5f,13.6f));d=smin(d,ell(p,v(12,82,0),v(33,20.5f,16)),14);d=smin(d,ell(p,v(38,88,0),v(18,15,12)),10);return d;}
static float bonesF(V p,int inner){V m=p;m.z=fabsf(p.z);float d=1e9;
 // spine
 float sx=cl(p.x,-44,46);float sy=96+2.2f*sinf((sx+10)*.045f);float kn=.35f*cosf(p.x*2*M_PI/4.2f);
 d=len(v(p.x-sx,p.y-sy,p.z))-1.9f-kn;
 {float cx=roundf(p.x/4.2f)*4.2f;cx=cl(cx,-42,42);float h=cx<-14?8.5f:5.f;d=fminf(d,cone(p,v(cx,sy,0),v(cx+1.4f,sy+h,0),.75f,.7f));if(cx>8&&cx<34)d=fminf(d,cone(m,v(cx,sy-.5f,0),v(cx-.5f,sy-1.2f,6.6f),.75f,.6f));}
 // neck bones
 {V a=v(-44,94,0),b=v(-66,116,0),q=sub(p,a),e=sub(b,a);float t=cl(dot(q,e)/dot(e,e),0,1);d=smin(d,len(sub(q,mul(e,t)))-2.3f-.7f*cosf(t*2*M_PI*6),1);}
 // ribs: 13 curved rods lying just inside the trunk surface
 {float tr=torso(p);float lean=(p.y-80)*.28f;float rx=(p.x+lean);float i=cl(roundf((rx+42)/4.1f),0,12);float off=rx+42-i*4.1f;float low=58+fmaxf(0,i-7)*4.2f;float dd=sqrtf(off*off+(tr+1.3f)*(tr+1.3f))-.95f;dd=fmaxf(dd,low-p.y);dd=fmaxf(dd,p.y-97);d=smin(d,dd,.8f);}
 d=fminf(d,cone(p,v(-45,63,0),v(-14,57.5f,0),1.5f,1.4f)); // breastbone
 // fore limb
 if(!OFF(SHOULDER)||!S.muscle){
 {float bl=cone(m,v(-31,95,8.2f),v(-45,71,10.5f),4.6f,1.5f);bl=fmaxf(bl,fabsf(m.z-(8.2f+(95-m.y)*.096f))-.55f);d=fminf(d,bl);d=fminf(d,cone(m,v(-37,86,9.4f),v(-44.5f,72,11.3f),.5f,.9f));}
 d=smin(d,cone(m,v(-46,69,10.5f),v(-34,57,9.4f),2.1f,1.9f),1.2f);d=smin(d,cone(m,v(-34,57,9),v(-36,34,8),1.7f,1.5f),1);d=fminf(d,cone(m,v(-31,61,9),v(-34,53,9),1.1f,.8f));
 d=smin(d,cone(m,v(-36,32,8),v(-36,9,8),1.5f,1.3f),1);}
 // pelvis
 d=smin(d,cone(m,v(30,98,9),v(45,87,8),1.8f,2.2f),1.5f);d=smin(d,cone(m,v(45,87,8),v(57,85,5),2,1.6f),1.5f);d=smin(d,cone(m,v(45,86,7),v(43,77,0),1.4f,1.3f),1.2f);
 // hind limb
 d=fminf(d,len(sub(m,v(45,86,9.6f)))-2.4f);d=smin(d,cone(m,v(45,85,10.4f),v(33,62,10),1.8f,2.3f),1.2f);d=fminf(d,ell(m,v(29.5f,61,10),v(1.4f,2.2f,1.4f)));
 d=smin(d,cone(m,v(33,59,9.6f),v(52,44,8),1.9f,1.4f),1);d=fminf(d,cone(m,v(52,44,8),v(56.5f,49,8),1.5f,1.4f));d=smin(d,cone(m,v(52,42,8),v(48,9,8),1.7f,1.3f),1);
 if(!S.muscle&&!S.skin&&!inner){d=smin(d,cone(p,v(-68,120,0),v(-91,108,0),5.2f,2.2f),2);d=fmaxf(d,-(len(sub(m,v(-74,120,4.6f)))-1.7f));d=fminf(d,cone(m,v(-69,112,3),v(-89,104.5f,1),1.5f,.9f));}
 return d;}
static float antler(V m){V a=v(-65,125,3.2f),b=v(-57,139,11),c=v(-59,153,16),e=v(-68,162,14);float d=cone(m,a,b,1.6f,1.4f);d=smin(d,cone(m,b,c,1.4f,1.2f),1);d=smin(d,cone(m,c,e,1.2f,.4f),1);
 d=smin(d,cone(m,add(a,v(0,2,.6f)),v(-82,136,8),1.2f,.35f),1);d=smin(d,cone(m,v(-61,135,7),v(-76,146,13),1.1f,.35f),1);d=smin(d,cone(m,b,v(-70,150,15),1.1f,.35f),1);d=smin(d,cone(m,c,v(-52,162,19),1.f,.35f),1);return d;}
static void hide(V p,R*r){V m=p;m.z=fabsf(p.z);float d=torso(p)-1.6f;
 d=smin(d,cone(m,v(-34,91,7.4f),v(-44,68,10.5f),11,9.6f),7);d=smin(d,cone(m,v(-44,66,9.5f),v(-34,57,9),8.4f,6),5);d=smin(d,cone(m,v(-34,57,9),v(-36,34,8),5.6f,3),4);d=smin(d,cone(m,v(-36,34,8),v(-36,9,8),2.9f,2.2f),2);
 d=smin(d,cone(m,v(40,87,6.5f),v(36,64,9),14,9.8f),7);d=smin(d,cone(m,v(50,82,6),v(44,60,8),9,6),6);d=smin(d,cone(m,v(36,62,9),v(51.5f,45,8),8,3.6f),5);d=smin(d,cone(m,v(52,45,8),v(48,9,8),3.2f,2.2f),2);d=smin(d,cone(m,v(52,45,8),v(55.5f,48.5f,8),2.4f,1.7f),2);
 V n=p;n.z*=1.25f;d=smin(d,cone(n,v(-42,87,0),v(-66,115,0),16,8.4f),9);
 float hd=cone(p,v(-69,119,0),v(-90,108,0),7,3.5f);hd=smin(hd,cone(p,v(-67,114,0),v(-84,105,0),5,2.6f),3);d=smin(d,hd,5);
 {V e=sub(m,v(-61,124,7));V ax=norm(v(.35f,.45f,.82f));float t=cl(dot(e,ax),0,16);float w=3.6f*sinf(cl(t/16,0.05f,1)*2.7f+.35f);V q=sub(e,mul(ax,t));float ed=sqrtf(q.x*q.x*2.6f+q.y*q.y*.55f+q.z*q.z)-fmaxf(w,.3f);d=smin(d,ed*.6f,1.5f);}
 d=smin(d,cone(p,v(57,96,0),v(62,82,0),2.7f,1.7f),2.5f);
 float open=1e9;if(S.open){V q=p;q.z*=1;open=ell(q,v(2,58,0),v(40,16,8.5f));float hollow=torso(p)+1.2f;d=fmaxf(d,-smin(open,fmaxf(hollow,p.y-93),.01f));}
 if(S.skinx<900){float e=S.skinx+2.2f*sinf(p.y*.23f)+1.5f*sinf(p.z*.4f+1);d=fmaxf(d,p.x-e);}
 if(!MESH&&(!S.open||p.y>60))d-=.12f*(noise(v(p.x*.8f,p.y*2.6f,p.z*2.6f))-.5f);
 int id=HIDE;if(p.y<67&&p.x>-30&&p.x<30&&m.z<11)id=BELLYFUR;if(p.x>50&&p.y>70&&p.z*p.z<90)id=BELLYFUR;
 if(S.open&&open<1.6f)id=FAT;if(S.open&&torso(p)<-.2f)id=CAVITY;if(S.skinx<900&&p.x>S.skinx-1.6f)id=FAT;
 if(p.x<-89&&p.y>103)id=NOSE;
 u(r,d,id,0);
 u(r,len(sub(m,v(-75.5f,118.4f,5.6f)))-1.35f,EYE,0);u(r,antler(m),ANTLER,0);
 if(S.skinx<900&&p.x>S.skinx+3)return;
 u(r,cone(m,v(-36,8,7),v(-39,2,6.6f),2.3f,2.1f),HOOF,.6f);u(r,cone(m,v(-36,8,9),v(-39,2,9.6f),2.3f,2.1f),HOOF,.6f);u(r,cone(m,v(48,8,7),v(45,2,6.6f),2.3f,2.1f),HOOF,.6f);u(r,cone(m,v(48,8,9),v(45,2,9.6f),2.3f,2.1f),HOOF,.6f);}
static void muscles(V p,R*r){V m=p;m.z=fabsf(p.z);float K=3.4f;p=add(p,v(.5f*(noise(mul(p,.23f))-.5f),.9f*(noise(mul(add(p,v(9,3,4)),.2f))-.5f),.9f*(noise(mul(add(p,v(2,8,1)),.21f))-.5f)));m=p;m.z=fabsf(p.z);
 // rib wall and flank: one shell split by the last rib
 if(!OFF(RIBS)||!OFF(FLANK)){float t=torso(p);float sh=fmaxf(t,-(t+3.4f));sh=fmaxf(sh,p.y-95);float last=p.x-(8-(p.y-80)*.28f);
  float rb=(p.x+(p.y-80)*.28f+42)*2*M_PI/4.1f;float bump=.22f*cosf(rb)*ss(100,92,p.y)*ss(56,62,p.y);
  if(!OFF(RIBS))u(r,fmaxf(fmaxf(sh-bump,last),-(p.x+49)),RIBS,0);if(!OFF(FLANK))u(r,fmaxf(fmaxf(sh+.5f,-last),p.x-37),FLANK,.8f);}
 if(!OFF(BACKSTRAP)){float d=cone(m,v(-28,99,4.1f),v(6,99.5f,4.7f),2.6f,4.3f);d=smin(d,cone(m,v(6,99.5f,4.7f),v(34,99,5),4.3f,4.2f),2);u(r,d,BACKSTRAP,K);}
 if(!OFF(TENDER)){u(r,cone(m,v(10,92.2f,3.2f),v(40,91,4.4f),1.1f,2.3f),TENDER,.4f);}
 if(!OFF(NECK)){V n=p;n.z*=1.3f;float d=cone(n,v(-45,86,0),v(-62,108,0),12.5f,8.2f);V w=m;d=smin(d,cone(w,v(-33,100,2),v(-60,115,1.6f),3.8f,4),3);d=smin(d,cone(w,v(-48,72,3),v(-65,104,4),4.2f,3),2);d=fmaxf(d,dot(sub(p,v(-63,111,0)),norm(v(-22,24,0))));u(r,d,NECK,K);}
 if(!OFF(SHOULDER)){float a=cone(m,v(-33,96,9),v(-45,73,13),4.2f,4.6f),b=cone(m,v(-25,92,10.6f),v(-41,72,14),4.4f,4.4f),c=cone(m,v(-22,85,11),v(-31,60,12),5.6f,4.2f),e=cone(m,v(-46.5f,72,12.6f),v(-36,58,11),5.2f,4),f=cone(m,v(-30,77,13.4f),v(-33.5f,60,12.4f),5,3.2f);
  float d=smin(a,b,2.6f);d=smin(d,c,3);d=smin(d,e,3);d=smin(d,f,2.6f);d=smin(d,cone(m,v(-40,76,12),v(-35,60,11.5f),4.4f,4),1.2f);u(r,d,SHOULDER,2.6f);}
 if(!OFF(FSHANK)){float d=cone(m,v(-35.5f,57,10.6f),v(-36.6f,38,8.3f),4.2f,1.8f);d=smin(d,cone(m,v(-31.8f,57,10),v(-34.6f,37,8),3.6f,1.6f),.7f);d=fmaxf(d,33-p.y);u(r,d,FSHANK,2);}
 if(!OFF(RUMP)){float d=ell(m,v(37,94,8),v(13.5f,8.5f,6.6f));d=smin(d,cone(m,v(28,95,8.6f),v(45,86,10.5f),4,5),1.5f);u(r,d,RUMP,1.8f);}
 if(!OFF(SILVER)){float d=cone(m,v(52,89,6.4f),v(47,66,9.6f),7,5.6f);d=smin(d,cone(m,v(47,81,10.4f),v(38.5f,61,11.8f),6.8f,4.2f),1.4f);d=smin(d,cone(m,v(56,84,5),v(48,58,7.6f),3.8f,2.4f),.7f);u(r,d,SILVER,1.8f);}
 if(!OFF(KNUCKLE)){float d=cone(m,v(36,85,9.6f),v(31.5f,65,10.4f),8,5.2f);d=smin(d,cone(m,v(40,84,11),v(34,64,12),5,3.4f),1);u(r,d,KNUCKLE,1.3f);}
 if(!OFF(TOPSIDE)){float d=cone(m,v(47,80,5),v(39,64,6),8.6f,5.6f);d=smin(d,cone(m,v(39,82,4),v(35,64,6),4.2f,3),.8f);d=fmaxf(d,-(m.z-.25f));u(r,d,TOPSIDE,K*.6f);}
 if(!OFF(HSHANK)){float d=cone(m,v(40.5f,59.5f,9),v(51,48,8),4.6f,1.8f);d=smin(d,cone(m,v(35.5f,58,10),v(49,45,8.6f),3.4f,1.7f),.7f);u(r,d,HSHANK,2);}}
static void organs(V p,R*r){V m=p;m.z=fabsf(p.z);
 {float d=ell(p,v(6,74,-2),v(20,14.5f,10));d=smin(d,ell(p,v(13,69,3),v(12,9,8)),3);d+=.5f*noise(mul(p,.5f));u(r,d,RUMEN,0);}
 {float c=1e9;for(int i=0;i<7;i++){float a=i*1.15f;c=fminf(c,cone(p,v(26+4.5f*cosf(a),77+7*sinf(a),-6+i*2),v(26+4.5f*cosf(a+1.15f),77+7*sinf(a+1.15f),-4+i*2),2,2));}u(r,c,GUT,.5f);}
 {float d=ell(p,v(-15,80,1),v(3.6f,12,10.5f));u(r,d,LIVER,.4f);}
 {float d=ell(m,v(-29,85,5.6f),v(12,11,5.6f));u(r,d,LUNG,.4f);} u(r,ell(p,v(-31,69,0),v(6,7.4f,5.4f)),HEART,.3f);
 u(r,ell(m,v(17,91,4.2f),v(4,2.4f,2)),KIDNEY,.2f);}
static R map(V p){R r={1e9f,NONE,1e9f,1e9f};
 if(S.muscle){muscles(p,&r);if(S.skinx<900)r.d=fmaxf(r.d,S.skinx-4-p.x);}
 if(S.bones){float b=bonesF(p,S.skin);if(S.muscle){b=fmaxf(b,dot(sub(p,v(-63,111,0)),norm(v(-22,24,0))));b=fmaxf(b,33-p.y);if(p.x>40)b=fmaxf(b,42-p.y);
   if(OFF(NECK))b=fmaxf(b,-(p.x+46));
   if(OFF(RIBS)&&p.x<30)b=fmaxf(b,29-p.x);if(OFF(SILVER)&&p.x>28&&(fabsf(p.z)>6||p.y<76)&&p.y<91)b=1e9;}
  u(&r,b,BONE,S.muscle?.3f:0);}
 if(S.organs)organs(p,&r);
 if(S.skin)hide(p,&r);
 if(S.half){r.d=fmaxf(r.d,.4f-p.z);r.d=fmaxf(r.d,20-p.x);}
 return r;}
static V grad(V p){float e=.12f;return norm(v(map(v(p.x+e,p.y,p.z)).d-map(v(p.x-e,p.y,p.z)).d,map(v(p.x,p.y+e,p.z)).d-map(v(p.x,p.y-e,p.z)).d,map(v(p.x,p.y,p.z+e)).d-map(v(p.x,p.y,p.z-e)).d));}
static V fibre(int id,V p){switch(id){case NECK:return norm(v(-22,26,0));case SHOULDER:return norm(v(-10,-22,2));case FSHANK:return v(0,1,0);case BACKSTRAP:case TENDER:return norm(v(1,.02f,.05f));case RIBS:return norm(v(.8f,-.6f,0));case FLANK:return norm(v(.75f,.66f,0));case RUMP:return norm(v(.8f,-.6f,.1f));case SILVER:return norm(v(-.38f,-.92f,.1f));case KNUCKLE:return norm(v(-.22f,-.97f,0));case TOPSIDE:return norm(v(-.5f,-.86f,.1f));case HSHANK:return norm(v(.68f,-.73f,0));}return v(1,0,0);}
static V blood(V p,V c,float amt){float b=ss(.52f,.68f,fbm(v(p.x*.22f+5,p.y*.10f,p.z*.22f)));return mx(c,v(.20f,.012f,.014f),b*amt);}
static V colour(int id,V p,V n){V c;float b=fbm(mul(p,.9f)),a=fbm(mul(p,.17f)),z=fabsf(p.z);
 switch(id){
 case HIDE:case BELLYFUR:{c=v(.235f,.112f,.052f);V tan=v(.33f,.19f,.10f),pale=v(.60f,.50f,.37f),dark=v(.105f,.06f,.038f);
  #define BL(k,q) c=mx(c,q,k);
  BL(ss(98,64,p.y)*.75f,tan) BL(ss(96,106,p.y)*ss(-54,-36,p.x)*.55f,dark) BL(ss(56,38,p.y)*.7f,dark)
  BL(ss(72,60,p.y)*ss(-34,-20,p.x)*ss(36,24,p.x)*ss(14,8,z),pale) BL(ss(47,57,p.x)*ss(66,78,p.y)*ss(10.5f,6,z)*.9f,pale) BL(ss(113,105,p.y)*ss(-60,-69,p.x)*ss(-90,-82,p.x)*.65f,pale)
  BL(ss(4.2f,2.2f,len(sub(v(p.x,p.y,z),v(-75.5f,118.4f,5.6f))))*.28f,pale)
  V f=p.y<52?v(0,-1,0):p.x<-52?norm(v(.75f,-.66f,0)):norm(v(.93f,-.36f,0));V q=sub(p,mul(f,dot(p,f)*.90f));float h=noise(mul(q,4.2f))*.5f+noise(mul(q,8.5f))*.5f,g=fbm(mul(p,.3f));if(MESH)h=.5f;c=mul(c,(MESH?1.f:.80f+.35f*h)*(.80f+.40f*g));break;}
 case HOOF:c=mul(v(.045f,.036f,.033f),.7f+.6f*b);break;case EYE:c=v(.012f,.007f,.006f);break;case NOSE:c=v(.022f,.018f,.018f);break;case ANTLER:{float h=noise(v(p.x*2.2f,p.y*.5f,p.z*2.2f));c=mx(v(.17f,.105f,.06f),v(.55f,.45f,.32f),ss(150,162,p.y)*.7f+.3f*h);break;}
 case BONE:c=mul(v(.70f,.59f,.43f),.74f+.42f*b);if(S.muscle){c=mx(c,v(.42f,.13f,.10f),.30f+.45f*ss(.42f,.62f,a));c=blood(p,c,.6f);}break;
 case RUMEN:{c=mul(v(.30f,.265f,.20f),.72f+.5f*b);float ve=fabsf(fbm(mul(p,.42f))-.5f);c=mx(c,v(.33f,.05f,.05f),ss(.022f,.003f,ve)*.45f*ss(.42f,.6f,b));c=mx(c,v(.72f,.62f,.42f),ss(.58f,.7f,a)*.6f);break;}
 case GUT:{c=mul(v(.50f,.30f,.25f),.75f+.45f*b);float ve=fabsf(fbm(mul(p,.7f))-.5f);c=mx(c,v(.36f,.03f,.04f),ss(.022f,.004f,ve)*.5f);break;}
 case LIVER:c=mul(v(.135f,.022f,.022f),.85f+.3f*b);break;case LUNG:c=mx(v(.62f,.27f,.24f),v(.40f,.09f,.09f),ss(.4f,.65f,b));break;case HEART:c=mx(v(.25f,.022f,.026f),v(.78f,.62f,.38f),ss(.54f,.66f,a)*.7f);break;case KIDNEY:c=v(.17f,.03f,.028f);break;
 case CAVITY:{float rb=(p.x+(p.y-80)*.28f+42)*2*M_PI/4.1f;c=mul(v(.33f,.045f,.045f),.7f+.6f*b);if(p.x<10)c=mx(c,v(.58f,.36f,.30f),.55f*ss(.1f,.9f,cosf(rb)));c=mx(c,v(.74f,.60f,.42f),ss(.55f,.68f,a)*.5f);c=blood(p,c,.85f);break;}
 case FAT:c=mx(v(.70f,.52f,.36f),v(.50f,.14f,.11f),ss(.45f,.62f,b)*.7f);break;
 default:{V f=fibre(id,p);V q=sub(p,mul(f,dot(p,f)*.965f));float s1=noise(mul(q,2.6f)),s2=noise(mul(q,6.4f)),s3=noise(mul(q,13));c=v(.265f,.030f,.034f);
  if(id==RIBS)c=v(.30f,.055f,.05f);if(id==FLANK)c=v(.33f,.075f,.065f);if(id==NECK)c=v(.235f,.026f,.03f);if(id==BACKSTRAP)c=v(.29f,.034f,.037f);if(id==KNUCKLE)c=v(.285f,.036f,.038f);if(id==TENDER)c=v(.32f,.045f,.047f);
  c=mul(c,.40f);c.y*=.80f;c.z*=.66f;float lo=fbm(add(mul(q,.13f),v(3,17,5)));c=mul(c,.70f+.62f*lo);c=mul(c,.80f+.16f*s1+.14f*s2+.12f*s3);
  c=mx(c,v(.105f,.020f,.016f),ss(.50f,.72f,fbm(add(mul(p,.11f),v(50,2,8))))*.45f); // air-dried, browner areas
  c=mx(c,v(.34f,.16f,.14f),ss(.66f,.80f,noise(mul(q,3.4f)))*.20f); // pale threads between muscle bundles
  // silverskin: a thin sheet you can see the meat through, in long soft sweeps
  V wf=v(.30f,.175f,.155f);float sk=ss(.34f,.70f,fbm(add(mul(q,.20f),v(11,4,7)))+.10f*(s2-.5f));float k=id==BACKSTRAP?.50f:id==FLANK?.40f:id==RIBS?.32f:id==SILVER?.24f:id==RUMP?.22f:.17f;
  c=mx(c,mul(wf,.80f+.35f*s1),sk*k);
  // fat only where deer carry it: over the rump and loin, down the flank, along the brisket
  V pf=add(mul(p,.26f),v(31,7,3));float ft=noise(pf)*.60f+noise(mul(pf,2.1f))*.28f+noise(mul(pf,4.7f))*.12f;float top=ss(82,99,p.y)*ss(8,34,p.x);float fa=id==RUMP?top:id==SILVER?.55f*top:id==FLANK?.40f:id==RIBS?.30f*ss(74,60,p.y)+.15f:id==BACKSTRAP?.75f*ss(14,34,p.x):0;
  float lob=noise(mul(p,1.9f));float fatk=ss(.74f-.42f*fa,.86f-.34f*fa,ft+.05f*(lob-.5f)+.05f*(s2-.5f)+.18f*fa);c=mx(c,mul(v(.66f,.52f,.37f),.78f+.30f*lob+.12f*s2),fatk*.86f*ss(0,.12f,fa));
  // white connective tissue where one muscle meets the next
  {float g=GAP+.35f*(s1-.5f)+.5f*(a-.5f);c=mx(c,v(.50f,.37f,.33f),ss(.95f,.10f,g)*.62f);c=mx(c,v(.05f,.006f,.008f),ss(.16f,0,g)*.6f);}
  if((id==FSHANK&&p.y<44)||(id==HSHANK&&p.y<54))c=mx(c,mul(v(.66f,.55f,.45f),.8f+.35f*s2),.8f*ss(id==FSHANK?44:54,id==FSHANK?34:45,p.y));
  if(id==RIBS){float rb=(p.x+(p.y-80)*.28f+42)*2*M_PI/4.1f;c=mx(c,v(.60f,.42f,.34f),.58f*ss(.55f,1,cosf(rb))*(.6f+.6f*b));}
  float ve=fabsf(fbm(mul(add(p,v(4,1,9)),.21f))-.5f);c=mx(c,v(.10f,.008f,.018f),ss(.010f,.002f,ve)*.45f*ss(.48f,.56f,b));
  c=blood(p,c,.38f);}}
 return c;}
typedef struct{char*name;Scene s;V dir,up,c;float w;}Shot;// w = width in cm
// Two studio softboxes seen in wet surfaces; e is how blurred they are.
static float softbox(V r,V L,V L2,V up,float e){float o=0;V Z[2]={L,L2};float hx[2]={.42f,.10f},hy[2]={.20f,.55f},pw[2]={9,4.5f};for(int i=0;i<2;i++){V z=Z[i],x=norm(v(up.y*z.z-up.z*z.y,up.z*z.x-up.x*z.z,up.x*z.y-up.y*z.x)),y=v(z.y*x.z-z.z*x.y,z.z*x.x-z.x*x.z,z.x*x.y-z.y*x.x);if(dot(r,z)<.05f)continue;float a=fabsf(dot(r,x)/dot(r,z)),b=fabsf(dot(r,y)/dot(r,z));o+=pw[i]*ss(hx[i]+e,hx[i]-e,a)*ss(hy[i]+e,hy[i]-e,b)*(hx[i]*hy[i])/((hx[i]+e)*(hy[i]+e));}return o+.25f+.35f*fmaxf(0,dot(r,up));}
static unsigned RS=7;static float rnd(){RS^=RS<<13;RS^=RS>>17;RS^=RS<<5;return (RS>>8)/16777216.f;}
typedef struct{int q;float k;}Str;static int cmp(const void*a,const void*b){float x=((Str*)a)->k,y=((Str*)b)->k;return x<y?1:x>y?-1:0;}
static V hair(V p){float z=p.z;if(p.y<50)return norm(v(.12f,-1,0));if(p.x<-68)return norm(v(.80f,.35f,.0f));if(p.x<-44&&p.y>92)return norm(v(.62f,-.78f,0));if(p.x>50&&p.y>74)return norm(v(.25f,-.95f,0));return norm(v(.88f,-.42f-.25f*ss(80,60,p.y),(z>0?1:-1)*.10f));}
// Draws individual hairs and muscle fibres over the shaded picture, following the lie of each.
static void strands(float*rgb,float*dep,unsigned char*ids,V*pos,V*nor,int w,int h,float px,V c0,V f,V rt,V up){int N=w*h,n=0;Str*L=malloc(sizeof(Str)*N);float*src=malloc(N*12);unsigned char*id0=malloc(N);memcpy(src,rgb,N*12);memcpy(id0,ids,N);RS=12345;
 for(int q=0;q<N;q++){int id=id0[q];float u=rnd();int fur=id==HIDE||id==BELLYFUR,fl=id>=NECK&&id<=TENDER;if(!(fur&&u<.34f)&&!(fl&&u<.05f))continue;V p=pos[q];L[n].q=q;L[n++].k=(fur?dot(p,hair(p)):0)+rnd()*1.6f;}
 qsort(L,n,sizeof(Str),cmp);
 for(int i=0;i<n;i++){int q=L[i].q,id=id0[q],fur=id==HIDE||id==BELLYFUR;V p=pos[q],nn=nor[q],d=fur?hair(p):fibre(id,p);d=sub(d,mul(nn,dot(d,nn)));if(len(d)<.12f)continue;d=norm(d);float ln;
  if(fur){ln=p.y<50?.62f:p.x<-66?.7f:id==BELLYFUR?2.8f:p.x<-44?2.9f:2.0f;ln*=.6f+.8f*rnd();d=norm(add(d,add(mul(nn,.16f+.14f*rnd()),mul(v(rnd()-.5f,rnd()-.5f,rnd()-.5f),.42f))));}else{ln=1.5f+3.5f*rnd();d=norm(add(d,mul(v(rnd()-.5f,rnd()-.5f,rnd()-.5f),.10f)));if(rnd()<.5f)d=mul(d,-1);}
  float dx=dot(d,rt)/px,dy=-dot(d,up)/px,m=hypotf(dx,dy)*ln;if(m<2)continue;int st=m+1;float sx=q%w,sy=q/w,br=rnd(),tone=fur?.62f+.85f*br*br+.12f:br<.5f?.80f:1.22f,warm=rnd();float curve=(rnd()-.5f)*.25f;
  float*c=src+q*3;for(int k=0;k<=st;k++){float t=k/(float)st;float X=sx+dx*ln*t-dy*ln*t*t*curve,Y=sy+dy*ln*t+dx*ln*t*t*curve;int x=X,y=Y;if(x<0||y<0||x>=w||y>=h)break;int o=y*w+x;float al=fur?.80f*(1-t*t*.75f):.17f*sinf(M_PI*(.06f+.88f*t)),sh=fur?tone*(.62f+.62f*t):tone;
    if(id0[o]!=id){if(!fur)break;if(id0[o]&&id0[o]!=HIDE&&id0[o]!=BELLYFUR&&dep[o]<dep[q]-.4f)break;}else if(fabsf(dep[o]-dep[q])>4)break;
    float g[3]={c[0]*sh,c[1]*sh*(fur?.94f+.10f*warm:1),c[2]*sh*(fur?.86f+.22f*warm:1)};if(!ids[o]){if(!fur)break;ids[o]=id;for(int z=0;z<3;z++)rgb[o*3+z]=g[z];}else for(int z=0;z<3;z++)rgb[o*3+z]+=(g[z]-rgb[o*3+z])*al;}}
 free(L);free(src);free(id0);(void)c0;(void)f;}
static void render(const char*out,Shot sh,int W,int H){S=sh.s;V f=norm(sh.dir),rt,up;V ur=sh.up;rt=norm(v(f.y*ur.z-f.z*ur.y,f.z*ur.x-f.x*ur.z,f.x*ur.y-f.y*ur.x));up=v(rt.y*f.z-rt.z*f.y,rt.z*f.x-rt.x*f.z,rt.x*f.y-rt.y*f.x);
 int SS=2,w=W*SS,h=H*SS;float*rgb=calloc(w*h*3,4),*dep=calloc(w*h,4);unsigned char*ids=calloc(w*h,1);V*pos=calloc(w*h,sizeof(V)),*nor=calloc(w*h,sizeof(V));float px=sh.w/w;
 V L=norm(add(add(mul(f,-.75f),mul(up,.8f)),mul(rt,-.55f)));
 #pragma omp parallel for schedule(dynamic,4)
 for(int j=0;j<h;j++)for(int i=0;i<w;i++){V o=add(add(add(sh.c,mul(rt,(i-w*.5f)*px)),mul(up,(h*.5f-j)*px)),mul(f,-140));float t=0;R r={9,0,9,9};int hit=0;for(int k=0;k<260&&t<280;k++){r=map(add(o,mul(f,t)));if(r.d<.03f){hit=1;break;}t+=fmaxf(r.d*.62f,.02f);}
  int q=j*w+i;dep[q]=1e4;if(!hit||!r.id)continue;V p=add(o,mul(f,t)),n=grad(p),n0=n;GAP=r.r2-r.r1;V c=colour(r.id,p,n);
  int fl=r.id>=NECK&&r.id<=TENDER,wet=fl||(r.id>=RUMEN&&r.id<=CAVITY)||r.id==FAT||(r.id==BONE&&S.muscle),fur=r.id==HIDE||r.id==BELLYFUR;
  {V fb=fl?fibre(r.id,p):fur?(p.y<52?v(0,-1,0):norm(v(.93f,-.36f,0))):v(1,0,0);float st=fl||fur?(fur?.90f:.965f):0;float fq=fl?3.1f:fur?5.f:1.3f,am=fl?.34f:fur?.30f:r.id==EYE?0:.28f;float e=.12f;V gn=v(0,0,0);for(int oc=0;oc<2;oc++){V qq=sub(p,mul(fb,dot(p,fb)*st));float g0=noise(mul(qq,fq));gn=add(gn,mul(v(noise(mul(add(qq,v(e,0,0)),fq))-g0,noise(mul(add(qq,v(0,e,0)),fq))-g0,noise(mul(add(qq,v(0,0,e)),fq))-g0),am/(e*fq*2.2f)*(oc?.6f:1)));fq*=2.3f;}n=norm(sub(n,mul(gn,.55f)));if(dot(n,f)>-.03f)n=norm(sub(n,mul(f,dot(n,f)+.03f)));}
  float ao=1;for(int k=1;k<=6;k++){float hh=k*k*.32f;ao-=fmaxf(0,hh-map(add(p,mul(n,hh))).d)/hh*.27f/(1+k*.25f);}ao=cl(ao,.06f,1);
  float dif=dot(n,L),wr=fmaxf(0,(dif+.22f)/1.22f),fr=cl(-dot(n,f),0,1);V hv=norm(sub(L,f));float nh=cl(dot(n,hv),0,1);float rough=ss(.25f,.75f,fbm(mul(p,.55f)));
  float sp=wet?0:r.id==EYE?powf(nh,90)*1.5f:r.id==NOSE?powf(nh,30)*.25f:r.id==HOOF?powf(nh,25)*.10f:fur?powf(nh,9)*.035f:powf(nh,16)*.05f;
  V L2=norm(add(add(mul(f,-.25f),mul(up,.45f)),mul(rt,.85f)));float rim=fmaxf(0,dot(n,L2));V h2=norm(sub(L2,f));(void)h2;float wetk=0;if(wet){V nw=norm(add(mul(n,.55f),mul(n0,.45f)));V rf=sub(f,mul(nw,2*dot(f,nw)));float F=.045f+.95f*powf(1-cl(-dot(nw,f),0,1),5);wetk=softbox(rf,L,L2,up,.04f+.16f*(1-rough))*F*(.55f+1.5f*rough);}
  float sha=1;{float tt=.8f;for(int k=0;k<34&&tt<70;k++){float d=map(add(p,mul(L,tt+.3f))).d;if(d<.02f){sha=0;break;}sha=fminf(sha,9*d/tt);tt+=fmaxf(d*.8f,.5f);}sha=cl(sha,0,1);}
  sp+=wetk*(.25f+.75f*sha)*ao;float fres=powf(1-fr,4)*(wet?.07f:fur?.06f:.04f);float sky=.5f+.5f*dot(n,up);
  V key=v(2.75f*wr*sha,2.62f*wr*sha,2.42f*wr*sha),amb=v((.30f+.34f*sky)*ao,(.31f+.36f*sky)*ao,(.34f+.42f*sky)*ao);V fill=v(.42f*rim*ao,.45f*rim*ao,.52f*rim*ao);
  float sss=fl?.10f*(1-sha)*ao+.05f+.55f*fmaxf(0,.5f-fabsf(dif-.05f))*(.3f+.7f*sha):0;
  rgb[q*3]=c.x*(key.x+amb.x+fill.x+sss*2)+sp*(sha+.12f)+fres*ao;rgb[q*3+1]=c.y*(key.y+amb.y+fill.y)+sp*(sha+.12f)*.97f+fres*ao;rgb[q*3+2]=c.z*(key.z+amb.z+fill.z)+sp*(sha+.12f)*.93f+fres*ao*1.05f;dep[q]=t;ids[q]=r.id;pos[q]=p;nor[q]=n0;}
 strands(rgb,dep,ids,pos,nor,w,h,px,sh.c,f,rt,up);
 unsigned char*o=calloc(W*H*4,1),*idm=calloc(W*H,1);
 for(int j=0;j<H;j++)for(int i=0;i<W;i++){float a=0,c[3]={0,0,0};int cnt[NID]={0};for(int sj=0;sj<SS;sj++)for(int si=0;si<SS;si++){int q=(j*SS+sj)*w+i*SS+si;cnt[ids[q]]++;if(!ids[q])continue;a++;for(int m=0;m<3;m++){float x=fmaxf(rgb[q*3+m],0)*.46f;c[m]+=(x*(2.51f*x+.03f))/(x*(2.43f*x+.59f)+.14f);}}
  int q=j*W+i;if(a>0){for(int m=0;m<3;m++)o[q*4+m]=255*powf(cl(c[m]/a,0,1),1/2.2f);o[q*4+3]=255*cl(a/(SS*SS),0,1);}int b=0;for(int m=1;m<NID;m++)if(cnt[m]>cnt[b])b=m;idm[q]=b;}
 char fn[300];sprintf(fn,"%s/%s.rgba",out,sh.name);FILE*F=fopen(fn,"wb");fwrite(o,1,W*H*4,F);fclose(F);sprintf(fn,"%s/%s.id",out,sh.name);F=fopen(fn,"wb");fwrite(idm,1,W*H,F);fclose(F);
 printf("%s %d %d | %g %g %g | rt %g %g %g | up %g %g %g | w %g\n",sh.name,W,H,sh.c.x,sh.c.y,sh.c.z,rt.x,rt.y,rt.z,up.x,up.y,up.z,sh.w);fflush(stdout);free(rgb);free(dep);free(ids);free(pos);free(nor);free(o);free(idm);}
// surface nets mesher: int16 positions, int8 normals, rgb, id
static void mesh(const char*out,const char*name,Scene s,float st){S=s;V lo=v(-96,-1,-24),hi=v(66,s.skin?166:128,24);int nx=(hi.x-lo.x)/st+1,ny=(hi.y-lo.y)/st+1,nz=(hi.z-lo.z)/st+1;float*g=malloc(sizeof(float)*nx*ny*nz);
 #define G(i,j,k) g[((k)*ny+(j))*nx+(i)]
 #pragma omp parallel for
 for(int k=0;k<nz;k++)for(int j=0;j<ny;j++)for(int i=0;i<nx;i++)G(i,j,k)=map(v(lo.x+i*st,lo.y+j*st,lo.z+k*st)).d;
 int*ix=malloc(sizeof(int)*nx*ny*nz);memset(ix,-1,sizeof(int)*nx*ny*nz);int nv=0,ni=0;V*P=malloc(sizeof(V)*2000000);unsigned*I=malloc(4*12000000);
 for(int k=0;k<nz-1;k++)for(int j=0;j<ny-1;j++)for(int i=0;i<nx-1;i++){float c[8];int m=0;for(int q=0;q<8;q++){c[q]=G(i+(q&1),j+(q>>1&1),k+(q>>2&1));if(c[q]<0)m|=1<<q;}if(m==0||m==255)continue;V a=v(0,0,0);int n=0;for(int e=0;e<8;e++)for(int b=1;b<8;b<<=1)if(!(e&b)){int f2=e|b;if((c[e]<0)!=(c[f2]<0)){float t=c[e]/(c[e]-c[f2]);a.x+=(e&1)+(b==1?t:0);a.y+=(e>>1&1)+(b==2?t:0);a.z+=(e>>2&1)+(b==4?t:0);n++;}}
  P[nv]=v(lo.x+(i+a.x/n)*st,lo.y+(j+a.y/n)*st,lo.z+(k+a.z/n)*st);ix[(k*ny+j)*nx+i]=nv++;}
 #define X(i,j,k) ix[((k)*ny+(j))*nx+(i)]
 #define Q(a,b,c,d,f) {int A=a,B=b,C=c,D=d;if(A>=0&&B>=0&&C>=0&&D>=0){if(f){int T=B;B=D;D=T;}I[ni++]=A;I[ni++]=B;I[ni++]=C;I[ni++]=A;I[ni++]=C;I[ni++]=D;}}
 for(int k=1;k<nz-1;k++)for(int j=1;j<ny-1;j++)for(int i=1;i<nx-1;i++){float a=G(i,j,k);if((a<0)!=(G(i+1,j,k)<0))Q(X(i,j-1,k-1),X(i,j,k-1),X(i,j,k),X(i,j-1,k),a>=0);if((a<0)!=(G(i,j+1,k)<0))Q(X(i-1,j,k-1),X(i-1,j,k),X(i,j,k),X(i,j,k-1),a>=0);if((a<0)!=(G(i,j,k+1)<0))Q(X(i-1,j-1,k),X(i,j-1,k),X(i,j,k),X(i-1,j,k),a>=0);}
 char fn[300];sprintf(fn,"%s/%s.mesh",out,name);FILE*F=fopen(fn,"wb");int hd[2]={nv,ni};fwrite(hd,4,2,F);short*ps=malloc(nv*6);signed char*nn=malloc(nv*3);unsigned char*cc=malloc(nv*4);
 #pragma omp parallel for
 for(int i=0;i<nv;i++){V p=P[i];for(int k=0;k<3;k++){V n=grad(p);p=sub(p,mul(n,map(p).d*.7f));}V n=grad(p);R r=map(p);GAP=r.r2-r.r1;V c=colour(r.id,p,n);float ao=1;for(int k=1;k<=4;k++){float hh=k*k*.6f;ao-=fmaxf(0,hh-map(add(p,mul(n,hh))).d)*.24f/hh;}c=mul(c,cl(ao,.3f,1));ps[i*3]=p.x*100;ps[i*3+1]=p.y*100;ps[i*3+2]=p.z*100;nn[i*3]=n.x*127;nn[i*3+1]=n.y*127;nn[i*3+2]=n.z*127;cc[i*4]=255*powf(cl(c.x,0,1),1/2.2f);cc[i*4+1]=255*powf(cl(c.y,0,1),1/2.2f);cc[i*4+2]=255*powf(cl(c.z,0,1),1/2.2f);cc[i*4+3]=r.id;}
 fwrite(I,4,ni,F);fwrite(ps,2,nv*3,F);fwrite(nn,1,nv*3,F);fwrite(cc,1,nv*4,F);fclose(F);printf("mesh %s v %d t %d\n",name,nv,ni/3);}
#define B(i) (1u<<(i))
int main(int c,char**a){const char*o=a[1];const char*only=c>2?a[2]:0;float q=c>3?atof(a[3]):1;
 Scene skin={1,0,0,0,0,0,999},mus={0,1,1,0,0,0,999},bone={0,0,1,0,0,0,999},org={0,0,1,1,0,0,999};
 Scene opn={1,0,0,1,1,0,999},gutted={1,0,0,0,1,0,999},half={1,1,1,0,0,0,-6};
 V side=v(0,0,1),up=v(0,1,0),C=v(-8,78,0);
 #define M(x) ({Scene s=mus;s.off=x;s;})
 unsigned hind=B(SILVER)|B(KNUCKLE)|B(TOPSIDE)|B(HSHANK)|B(RUMP);(void)hind;
 // seen from the deer's left side the head points left: look along +z from -z
 Shot sh[]={{"skin",skin,side,up,v(-14,81.5f,0),221},{"meat",mus,side,up,v(-5,74,0),132},{"bones",bone,side,up,v(-16,66,0),158},{"organs",org,side,up,v(-16,66,0),158},
 {"belly",skin,v(0,1,0),v(0,0,1),v(-14,60,0),158},{"opened",opn,v(0,1,0),v(0,0,1),v(-14,60,0),158},{"gutted",gutted,v(0,1,0),v(0,0,1),v(-14,60,0),158},
 {"skinning",half,side,up,v(-14,81.5f,0),221},
 {"noshoulder",M(B(SHOULDER)|B(FSHANK)),side,up,v(-5,74,0),132},{"noloin",M(B(SHOULDER)|B(FSHANK)|B(BACKSTRAP)),side,up,v(-5,74,0),132},{"noneck",M(B(SHOULDER)|B(FSHANK)|B(BACKSTRAP)|B(NECK)),side,up,v(-5,74,0),132},{"hind",M(B(SHOULDER)|B(FSHANK)|B(BACKSTRAP)|B(NECK)|B(RIBS)|B(FLANK)|B(TENDER)),side,up,v(-5,74,0),132},
 {"back",mus,v(0,-1,0),v(0,0,-1),v(-5,74,0),132},{"haunch",mus,side,up,v(41,73,0),74},{"haunchin",(Scene){0,1,1,0,0,B(RIBS)|B(FLANK)|B(BACKSTRAP)|B(NECK)|B(SHOULDER)|B(FSHANK)|B(TENDER),999,1},side,up,v(41,73,0),74},{"shouldercu",mus,side,up,v(-37,70,0),80}};
 for(int i=0;i<(int)(sizeof sh/sizeof*sh);i++){if(only&&strcmp(only,"all")&&!strstr(only,sh[i].name))continue;Shot t=sh[i];int W=1280*q,H=960*q;render(o,t,W,H);}
 if(!only||!strcmp(only,"all")||!strcmp(only,"mesh")){MESH=1;mesh(o,"skin",skin,1.3f);mesh(o,"meat",mus,.85f);mesh(o,"bones",bone,1.05f);mesh(o,"organs",(Scene){0,0,0,1,0,0,999},1.4f);}
}
