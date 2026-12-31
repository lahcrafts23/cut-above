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
typedef struct{int skin,muscle,bones,organs,open;unsigned off;float skinx;int half;
 // limb: which bones to leave out or show alone. near: keep only the side facing the camera. mv: muscles lifted away, with their bones, by t and turned by rot round piv.
 int limb,near;unsigned mv;int mvlimb;V t,piv;float rot,rx;
 // bend: the piece curls by bd, more the further it is from piv along ba (bl = how far to the end). org: how far the insides have slid.
 float bend;V bd,ba;float bl;V org;}Scene;
enum{NOFORE=1,NOHIND=2,FORE=4,HIND=8,NECKB=16,NOBONE=32,TAILUP=64,KEEP=128,LOWER=256,UPPER=512};
static int SPLAY=0,POSED=0,COARSE=0,FILMING=0;static __thread V SRC,UNS;static __thread Scene S;static int MESH=0; // meshes skip fur detail; the shader adds it
#define OFF(i) (S.off>>(i)&1)
typedef struct{float d;int id;float r1,r2;}R; // r1,r2: two nearest parts, for the seams between them
static __thread float GAP=9;
static void u(R*r,float d,int id,float k){if(d<r->r1){r->r2=r->r1;r->r1=d;}else if(d<r->r2)r->r2=d;if(d<r->d)r->id=id;r->d=k>0?smin(r->d,d,k):fminf(r->d,d);}
// Other four-legged animals are this deer reshaped: warp() takes a point on the animal back to the matching point on the deer.
enum{DEER,SHEEP,GOAT,PIG,CATTLE,TAHR,CHAMOIS,NSP};static int SP=0;
#define GOATY (SP==GOAT||SP==TAHR||SP==CHAMOIS)
// neckdown: how far the neck is lowered. shift: cm of neck taken out. head: size of the head. pitch: how far the nose is lifted again.
typedef struct{const char*n;float wide,deep,leg,neckdown,shift,head,pitch;float hw,hh,hl;float fat;}Sp;
static const Sp SPS[NSP]={{"deer",1,1,1,0,0,1,0,1,1,1,0},{"sheep",1.20f,1.02f,.70f,.30f,10,1.02f,.22f,1.12f,1.10f,.92f,.34f},{"goat",1.06f,1.04f,.80f,.10f,4,1.0f,.06f,1.02f,1.04f,1,.10f},{"pig",1.34f,1.08f,.46f,.62f,19,1.34f,.42f,1.18f,1.16f,1.02f,.95f},{"cattle",1.24f,1.16f,.70f,.52f,9,1.26f,.28f,1.26f,1.16f,1.06f,.42f},{"tahr",1.16f,1.07f,.74f,.14f,5,.98f,.10f,1.04f,1.02f,.94f,.14f},{"chamois",1.0f,.98f,.90f,.05f,3,.92f,.05f,.98f,.98f,.94f,.05f}};
// Variations: animals built on one of the seven, with their own proportions, horns and coat. SPECIES=moose and so on.
enum{NOVR,ELK,MOOSE,BISON,BUFFALO,WILDE,ZEBRA,BBEAR,PBEAR,GIRAFFE,ELEPHANT,DUCK,GOOSE,SWAN,EMU,ROO,CROC,RABBIT,HARE_,POSSUM,FALLOW,SIKA,NVR};static int VR=0;
#define BIRD (VR>=DUCK&&VR<=EMU)
#define LOW (VR>=RABBIT&&VR<=POSSUM)
#define OWN (VR>=ELEPHANT&&VR<=POSSUM) // a body of its own, not a reshaped deer
#define BEAR (VR==BBEAR||VR==PBEAR)
static const int VB[NVR]={DEER,DEER,DEER,CATTLE,CATTLE,CATTLE,DEER,PIG,PIG,DEER,DEER,DEER,DEER,DEER,DEER,DEER,DEER,DEER,DEER,DEER,DEER,DEER};
static const Sp VSP[NVR]={{0},{"elk",1.08f,1.06f,.98f,.04f,2,1.02f,.02f,1.04f,1.02f,1.04f,0},{"moose",1.10f,1.10f,1.16f,.34f,8,1.20f,.30f,1.10f,1.12f,1.26f,0},
 {"bison",1.22f,1.16f,.62f,.62f,12,1.42f,.26f,1.42f,1.26f,.92f,.42f},{"buffalo",1.34f,1.20f,.66f,.46f,10,1.30f,.20f,1.24f,1.18f,1.08f,.30f},{"wildebeest",1.02f,1.10f,.82f,.40f,8,1.22f,.02f,1.02f,1.10f,1.28f,.10f},
 {"zebra",1.20f,1.05f,.86f,.10f,2,1.14f,.16f,1.14f,1.22f,1.16f,.20f},{"blackbear",1.36f,1.0f,.60f,.62f,15,1.30f,.44f,1.46f,1.18f,.88f,.80f},{"polarbear",1.34f,1.02f,.68f,.60f,5,1.16f,.40f,1.36f,1.10f,.98f,.80f},{"giraffe",.98f,1.0f,1.62f,-.10f,2,1.0f,.10f,.96f,.94f,1.12f,0},{"elephant",1,1,1,0,0,1,0,1,1,1,0},
 {"mallard",1,1,1,0,0,1,0,1,1,1,0},{"goose",1,1,1,0,0,1,0,1,1,1,0},{"swan",1,1,1,0,0,1,0,1,1,1,0},{"emu",1,1,1,0,0,1,0,1,1,1,0},{"kangaroo",1,1,1,0,0,1,0,1,1,1,0},{"crocodile",1,1,1,0,0,1,0,1,1,1,0},{"rabbit",1,1,1,0,0,1,0,1,1,1,0},{"hare",1,1,1,0,0,1,0,1,1,1,0},{"possum",1,1,1,0,0,1,0,1,1,1,0},
 {"fallow",.98f,1.02f,.94f,.02f,1,.98f,.02f,1.0f,1.0f,1.0f,0},{"sika",1.04f,1.0f,.92f,.06f,1,.97f,.04f,1.04f,1.02f,1.0f,0}};
static const Sp*SX=SPS;
static float palm(V m);static __thread V RAW; // the point on the real animal, before warping
static float ss_(float a,float b,float x){x=cl((x-a)/(b-a),0,1);return x*x*(3-2*x);}
static float GRZ=0; // feeding: the neck is lowered this much further, in two bends so it does not kink
static V graze(V q){float A=GRZ*.55f,B=GRZ*.45f;V P1=v(-40,84,0);float t=ss_(-32,-56,q.x+(80-q.y)*.35f*(q.y<80))*ss_(28,50,q.y+(-q.x-44)*2.2f);if(t<=0)return q;float c=cosf(-A*t),n=sinf(-A*t);V e=sub(q,P1),p=q;p.x=P1.x+e.x*c-e.y*n;p.y=P1.y+e.x*n+e.y*c;V P2=v(-53,100,0);t=ss_(-46,-62,p.x-(p.y-100)*.5f)*t;c=cosf(-B*t);n=sinf(-B*t);e=sub(p,P2);p.x=P2.x+e.x*c-e.y*n;p.y=P2.y+e.x*n+e.y*c;return p;}
// Real animals are not boxes: the withers and croup stand up, the back dips, the chest is deep and the belly tucks up in front of the back legs.
// Heights in cm at BX, how far the top line and the belly line move; W: how much wider or narrower the barrel is there.
static int BODY=1,FEM=0,MAL=0; // SEX=f or m: hinds, nannies and cows, or horned rams, bulls and boars. Left out: as in the pictures.
enum{NB=8};static const float BX[NB]={-52,-36,-18,0,16,29,43,58};
typedef struct{float t[NB],b[NB],w[NB];}Bd;
static const Bd BDS[NSP]={
 {{1.5f,3.6f,.4f,-1.6f,-.8f,1.6f,1.2f,-4.5f},{0,-3.0f,-4.0f,-.6f,4.4f,5.6f,1.5f,0},{1,.97f,1.02f,1.07f,.98f,.88f,1.0f,.95f}},
 {{0,1.2f,.2f,-.8f,0,1.4f,.6f,-5},{0,-2,-3,-2.2f,1.0f,3.0f,1,0},{1,.96f,1.06f,1.12f,1.08f,.97f,1.02f,.92f}},
 {{0,2.0f,-.2f,-2.0f,-1.2f,1.4f,1.0f,-5},{0,-2.2f,-3.4f,-3.4f,1.4f,4.6f,1,0},{1,.93f,1.03f,1.13f,1.06f,.90f,1.0f,.93f}},
 {{-1.5f,.6f,3.0f,4.2f,3.4f,1.6f,-1.2f,-9},{0,-1.0f,-2.4f,-3.0f,-1.0f,2.0f,1,0},{1,1.0f,1.03f,1.08f,1.04f,.97f,1.03f,.90f}},
 {{1.0f,2.8f,-.2f,-1.4f,-.6f,2.6f,1.6f,-3.5f},{0,-3.4f,-3.6f,-3.4f,.6f,4.2f,1,0},{1,.94f,1.03f,1.14f,1.10f,.96f,1.04f,.90f}},
 {{2.0f,4.2f,1.6f,-1.2f,-1.4f,.6f,.2f,-5},{0,-3.0f,-3.4f,-.4f,3.8f,5.4f,1,0},{1,1.0f,1.04f,1.09f,1.02f,.90f,.98f,.93f}},
 {{1.0f,3.0f,.4f,-1.6f,-.8f,1.8f,1.4f,-4.5f},{0,-2.6f,-3.8f,-.8f,3.8f,5.2f,1.5f,0},{1,.95f,1.02f,1.06f,.98f,.88f,1.0f,.95f}}};
static const Bd VBD[NVR]={{{0}},
 {{1.5f,4.0f,1.0f,-1.6f,-.8f,1.4f,1.0f,-4.5f},{0,-3.4f,-4.4f,-1.0f,3.6f,5.0f,1.5f,0},{1,.97f,1.03f,1.08f,1.0f,.90f,1.0f,.95f}},
 {{4.0f,11.0f,6.5f,1.5f,-1.0f,-1.6f,-3.0f,-8.0f},{0,-3.4f,-4.4f,-.6f,4.6f,6.0f,1.5f,0},{1,.94f,1.0f,1.05f,.96f,.88f,.94f,.90f}},
 {{6.0f,11.5f,10.5f,5.0f,0,-2.0f,-4.0f,-9.0f},{0,-6.0f,-5.0f,-1.0f,4.4f,6.0f,1,0},{1,1.06f,1.08f,1.04f,.94f,.84f,.92f,.86f}},
 {{2.0f,5.0f,2.0f,-.8f,-.6f,1.6f,.6f,-4.5f},{0,-4.0f,-4.4f,-3.0f,1.0f,4.0f,1,0},{1,1.0f,1.06f,1.14f,1.08f,.95f,1.02f,.90f}},
 {{4.5f,9.0f,5.5f,1.0f,-1.4f,-1.8f,-3.0f,-8.0f},{0,-3.4f,-4.0f,-.4f,4.4f,6.0f,1.5f,0},{1,.94f,1.0f,1.04f,.94f,.86f,.94f,.90f}},
 {{1.0f,2.0f,-.6f,-1.6f,0,2.4f,2.6f,-3.0f},{0,-2.4f,-3.2f,-2.4f,1.0f,3.4f,1,0},{1,.92f,1.02f,1.12f,1.06f,.98f,1.06f,.96f}},
 {{1.0f,3.0f,1.4f,.6f,2.2f,3.6f,1.4f,-7.0f},{0,-1.6f,-2.6f,-2.6f,-.4f,1.6f,1,0},{1,1.0f,1.02f,1.08f,1.06f,1.0f,1.04f,.92f}},
 {{0,1.0f,1.0f,2.0f,4.0f,5.6f,3.0f,-6.0f},{0,-1.6f,-2.6f,-2.6f,-.4f,1.6f,1,0},{1,.98f,1.02f,1.08f,1.06f,1.0f,1.04f,.92f}},
 {{8.0f,11.0f,8.0f,2.0f,-3.0f,-6.0f,-9.0f,-13.0f},{0,-3.0f,-3.4f,-.6f,3.8f,6.0f,1.5f,0},{1,.95f,1.0f,1.04f,.94f,.86f,.92f,.88f}},
 {{0},{0},{1,1,1,1,1,1,1,1}},[FALLOW]={{1.5f,3.6f,.4f,-1.6f,-.8f,1.6f,1.2f,-4.5f},{0,-3.0f,-4.0f,-.6f,4.4f,5.6f,1.5f,0},{1,.97f,1.02f,1.07f,.98f,.88f,1.0f,.95f}},
 [SIKA]={{1.5f,3.2f,.2f,-1.2f,-.4f,1.8f,1.2f,-4.5f},{0,-3.2f,-4.2f,-1.0f,3.8f,5.0f,1.5f,0},{1,.98f,1.03f,1.08f,1.0f,.90f,1.0f,.95f}}};
static const Bd*BP=BDS;
static float along(const float*a,float x){if(x<=BX[0])return a[0];for(int i=1;i<NB;i++)if(x<BX[i]){float h=BX[i]-BX[i-1],u=(x-BX[i-1])/h,m0=i>1?(a[i]-a[i-2])/(BX[i]-BX[i-2]):0,m1=i<NB-1?(a[i+1]-a[i-1])/(BX[i+1]-BX[i-1]):0,u2=u*u,u3=u2*u;return a[i-1]*(2*u3-3*u2+1)+m0*h*(u3-2*u2+u)+a[i]*(3*u2-2*u3)+m1*h*(u3-u2);}return a[NB-1];}
static V body(V q){const Bd*k=BP;float in=ss_(-70,-48,q.x-fmaxf(0,q.y-90)*.6f),t=along(k->t,q.x)*in,b=along(k->b,q.x)*in,w=1+(along(k->w,q.x)-1)*in;
 float yb=SP||VR?88-33*SX->deep*.92f:58;V p=q;p.y=q.y-t*ss_(70,92,q.y)-b*ss_(86,yb+4,q.y)*ss_(yb-22,yb-8,q.y);p.z=q.z/(1+(w-1)*ss_(yb-10,yb+6,q.y));return p;}
static float SZ(void){return VR==GIRAFFE?.62f:1;} // drawn smaller, to fit the picture
static V longneck(V q){V a=v(-.56f,.8285f,0),o=v(-46,95,0),e=sub(q,o);float t=dot(e,a);if(t<=0)return q;float L=104,k=24,n=t<L?t*(k/L)+(1-k/L)*8*(1-expf(-t/8))*expf(-t/14):t-L+k;return add(q,mul(a,n-t));}
static V warp(V q){if(OWN)return q;if(VR==GIRAFFE)q=longneck(q);if(GRZ)q=graze(q);if(BODY)q=body(q);if(!SP&&!VR)return q;const Sp*k=SX;V p=q;
 p.z=q.z/(1+(k->wide-1)*ss_(38,66,q.y));
 {float t=ss_(-42,-60,q.x-(q.y-94)*.22f)*ss_(46,74,q.y+(-q.x-44)*1.1f);if(t>0){float a=-k->neckdown*t,c=cosf(a),n=sinf(a);V e=sub(q,v(-43,90,0));float x=e.x*c-e.y*n,y=e.x*n+e.y*c;x+=-.69f*k->shift*t;y+=.72f*k->shift*t;p.x=-43+x;p.y=90+y;
   float h=ss_(-56,-68,p.x-(p.y-112)*.4f)*t;if(h>0){float g=1+(1/k->head-1)*h;a=k->pitch*h;c=cosf(a);n=sinf(a);V H=v(-66,113,0);e=sub(p,H);p.x=H.x+(e.x*c-e.y*n)*g;p.y=H.y+(e.x*n+e.y*c)*g;p.z*=g;}if(t>.5f)return p;}}
 {float y=p.y;if(y<88){float yb=88-33*k->deep;y=y>yb?88-(88-y)/k->deep:55-(yb-y)/k->leg;}p.y=y;}
 return p;}
static float torso(V p){ // smooth trunk volume, used by hide, ribs and cavity
 float d=ell(p,v(-22,80,0),v(33,24.5f,13.6f));d=smin(d,ell(p,v(12,82,0),v(33,20.5f,16)),14);d=smin(d,ell(p,v(38,88,0),v(18,15,12)),10);return d;}
// A bent branch, thinning to the tip. Red stag antlers are all curves.
static float branch(V p,V a,V b,V c,float r1,float r2){float d=1e9f;V q=a;float k=r1;for(int i=1;i<=7;i++){float t=i/7.f;V n=add(add(mul(a,(1-t)*(1-t)),mul(b,2*t*(1-t))),mul(c,t*t));float e=mixf(r1,r2,powf(t,1.25f));d=smin(d,cone(p,q,n,k,e),.25f);q=n;k=e;}return d;}
static float smax(float a,float b,float k);
// Fallow: a beam that spreads into a flat hand with points along the back. Sika: four plain points, close to upright.
static float deerhorn(V m){if(FEM)return 1e9f;if(m.y<121||len(sub(m,v(-62,146,13)))>40)return fmaxf(2,len(sub(m,v(-62,146,13)))-34);V b=v(-65.6f,125.6f,3.9f);float d;
 if(VR==FALLOW){d=branch(m,b,v(-55,134,13),v(-57,149,17),1.7f,1.5f);d=smin(d,branch(m,v(-64.5f,127.5f,5),v(-74,128,8),v(-79,136,8),1.2f,.35f),.8f);d=smin(d,branch(m,v(-58,139,14),v(-66,141,17),v(-70,148,17),1.1f,.35f),.8f);
  V o=v(-55,157,18.5f),ax=norm(v(.14f,.96f,.12f)),nn=norm(v(-.34f,-.08f,1)),sd=norm(v(ax.y*nn.z-ax.z*nn.y,ax.z*nn.x-ax.x*nn.z,ax.x*nn.y-ax.y*nn.x)),q=sub(m,o);float t=dot(q,ax),a=dot(q,sd),n=dot(q,nn);float w=mixf(2.2f,6.6f,ss_(-10,5,t)),e=smax(hypotf(a/w,t/11.5f)*w-w,fabsf(n+.02f*a*a)-.62f,.5f);d=smin(d,e*.75f,1.2f);
  for(int i=0;i<5;i++){float u=-5+i*4.2f;V r0=add(o,add(mul(ax,u),mul(sd,-4.6f*(u<6?1:.5f)))),r1=add(r0,add(mul(sd,-6.0f+.7f*i),mul(ax,2.6f+i*.9f)));V r2=add(o,add(mul(ax,u),mul(sd,4.6f*(u<6?1:.5f)))),r3=add(r2,add(mul(sd,6.0f-.7f*i),mul(ax,2.6f+i*.9f)));d=smin(d,fminf(cone(m,r0,r1,.95f,.3f),m.x>o.x-40?1e9f:cone(m,r2,r3,.95f,.3f)),.7f);}
  return d;}
 d=branch(m,b,v(-53,138,13),v(-61,164,13.5f),1.6f,.5f);d=smin(d,branch(m,v(-64.2f,128.5f,5.2f),v(-74,130,8),v(-78,139,8.5f),1.15f,.3f),.7f);d=smin(d,branch(m,v(-58.0f,143,11.2f),v(-66,146,14),v(-70,154,14.5f),1.05f,.3f),.7f);d=smin(d,branch(m,v(-57.6f,152,12.7f),v(-52,156,14),v(-50,163,12),.9f,.3f),.6f);return d;}
static float antler(V m){if(VR==MOOSE)return palm(m);if(VR==FALLOW||VR==SIKA)return deerhorn(m);if(VR>ELK)return 1e9f;if(VR==ELK){V b=v(-65.6f,125.6f,3.9f);m=add(b,mul(sub(m,b),1/1.12f));}if(FEM)return 1e9f;if(m.y<121||len(sub(m,v(-65,143,13)))>38)return fmaxf(2,len(sub(m,v(-65,143,13)))-30);
 float d=branch(m,v(-65.6f,125.6f,3.9f),v(-54,134,13),v(-55,147,17.5f),1.75f,1.25f);d=smin(d,branch(m,v(-55,147,17.5f),v(-55.5f,154,18.5f),v(-61,161,16.5f),1.25f,.32f),.4f);
 d=smin(d,len(v((m.x+65.5f)*.9f,(m.y-126.2f)*1.7f,m.z-3.9f))-2.15f,.5f); // burr
 d=smin(d,branch(m,v(-66,127.4f,4.4f),v(-78,125.5f,8),v(-83,135.5f,8.5f),1.25f,.22f),.9f);d=smin(d,branch(m,v(-62.2f,130.6f,7),v(-74,130.5f,12.5f),v(-78.5f,141,13),1.1f,.22f),.9f);
 d=smin(d,branch(m,v(-56.4f,142.5f,15.8f),v(-65,142,20.5f),v(-70.5f,151.5f,21),1.1f,.2f),.8f);d=smin(d,branch(m,v(-55.6f,152,18.2f),v(-50,157,20),v(-49,162.5f,21),1.05f,.22f),.7f);
 V q=v(m.x*2.1f,m.y*.42f,m.z*2.1f);return d+.16f*(noise(q)-.5f)+.12f*(noise(mul(m,2.6f))-.5f);}
// Horns and beards.
static float palm(V m){if(FEM||m.y<118||len(sub(m,v(-60,140,30)))>48)return 1e9f; // moose: a short beam, then a wide flat palm with points round its edge
 float d=cone(m,v(-66,123.4f,4),v(-63,126.5f,20),2.1f,2.0f);V c=v(-58,136,33),ex=norm(v(.72f,.42f,.55f)),ez=norm(v(-.72f,.10f,.68f));V q=sub(m,c);ez=norm(sub(ez,mul(ex,dot(ez,ex))));V n=v(ex.y*ez.z-ex.z*ez.y,ex.z*ez.x-ex.x*ez.z,ex.x*ez.y-ex.y*ez.x);
 float a=dot(q,ex),b=dot(q,ez),h=dot(q,n)-.012f*(a*a+b*b)+1.2f;float pl=(hypotf(a/14.5f,b/9.5f)-1)*9.f;float slab=hypotf(fmaxf(pl+.7f,0),fmaxf(fabsf(h)-.55f,0))+fminf(fmaxf(pl+.7f,fabsf(h)-.55f),0)-.7f;d=smin(d,slab*.8f,3.0f);
 for(int i=0;i<8;i++){float t=-1.9f+i*.55f;V e=add(mul(ex,cosf(t)*13.5f),mul(ez,sinf(t)*8.8f)),o=add(mul(ex,cosf(t)*(20+2.5f*(i&1))),mul(ez,sinf(t)*(17+2*(i&1))));o=sub(o,mul(n,-3.2f));d=smin(d,cone(m,add(c,e),add(c,o),1.15f,.28f),1.2f);}
 d=smin(d,cone(m,v(-65,125.4f,12),v(-82,133,15),1.4f,.3f),1);return d+.10f*(noise(mul(m,1.4f))-.5f);}
static float hornsV(V m){float g=FEM?.78f:1;
 if(VR==BISON){float d=branch(m,v(-66,121,7),v(-66,122,15*g+1),v(-68,133*g+27*(1-g)*1.0f+0,15.5f),2.7f*g,.35f);return d;}
 if(VR==BUFFALO){float d=branch(m,v(-68.5f,123.6f,1.2f),v(-66,120,20*g),v(-66.5f,119,24*g),FEM?2.2f:4.2f,2.3f*g);d=smin(d,branch(m,v(-66.5f,119,24*g),v(-66.6f,119.4f,33*g),v(-69,133,25*g),2.3f*g,.35f),.8f);return d+.18f*sinf(m.z*1.7f)*ss(16,5,m.z);}
 if(VR==WILDE){float d=branch(m,v(-68.4f,122.6f,1.6f),v(-68.6f,119,13*g),v(-69,121,17*g),2.7f*g,1.6f);d=smin(d,branch(m,v(-69,121,17*g),v(-69,127,19.5f*g),v(-70,135,12.5f*g),1.6f*g,.3f),.5f);return d;}
 if(VR==GIRAFFE){float d=cone(m,v(-67,121,3),v(-63.5f,131,3.8f),1.5f,1.25f);return smin(d,len(sub(m,v(-63.3f,131.6f,3.8f)))-1.7f,.6f);}
 return 1e9f;}
static float horns(V m){if(VR)return hornsV(m);
 if(MAL&&SP==SHEEP){V P[7]={v(-68,122,3),v(-60,130,7),v(-52.5f,124,11),v(-52,114,13),v(-59,106.5f,14.5f),v(-69,107,16),v(-73,114,18)};float d=branch(m,P[0],v(-64.5f,130,5),v(-56.5f,128,9),3.3f,2.9f);d=smin(d,branch(m,v(-56.5f,128,9),v(-50,122,12),v(-54,111,13.6f),2.9f,2.1f),.3f);d=smin(d,branch(m,v(-54,111,13.6f),v(-60,103,15.5f),v(-70,108.5f,17),2.1f,1.1f),.3f);d=smin(d,branch(m,v(-70,108.5f,17),v(-74.5f,112,18),v(-73.5f,118,20),1.1f,.25f),.3f);return d+.16f*sinf((m.x*.9f+m.y*.8f)*2.6f);}
 if(MAL&&SP==CATTLE){float d=branch(m,v(-66,123,4.5f),v(-66.5f,125.5f,13),v(-71,132,17.5f),1.9f,.35f);return d;}
 if(!GOATY)return 1e9f;if(FEM){float k=SP==TAHR?.52f:SP==CHAMOIS?.80f:.55f;V b=SP==CHAMOIS?v(-69.4f,122.4f,2.0f):v(-68.4f,122,2.8f);m=add(b,mul(sub(m,b),1/k));}
 if(SP==CHAMOIS){float d=branch(m,v(-69.4f,122.4f,2.0f),v(-70.6f,132,2.7f),v(-68.6f,140.5f,4.0f),1.25f,.85f);d=smin(d,branch(m,v(-68.6f,140.5f,4.0f),v(-66.6f,146.6f,4.8f),v(-62.8f,139.6f,5.3f),.85f,.18f),.3f);return d+.05f*sinf(m.y*3.2f)*ss(138,130,m.y);}
 if(SP==TAHR){V q=m;q.z=2.9f+(m.z-2.9f)*1.35f;float d=branch(q,v(-68.4f,121.6f,2.9f),v(-64.5f,136.5f,5.6f),v(-52.5f,131.5f,10.5f),3.0f,.35f)*.8f;return d+.12f*sinf((m.x*.8f+m.y*.7f)*3.0f)*ss(-50,-62,m.x);}
float d=branch(m,v(-68.4f,122.6f,2.7f),v(-62,137,4.2f),v(-47,137.5f,8.4f),2.1f,.35f);return d+.16f*sinf((m.x*.8f+m.y*.7f)*3.4f)*ss(-46,-60,m.x);}
static float smax(float a,float b,float k){return -smin(-a,-b,k);}
// A flat plate of bone between two points: w wide along s, th thick.
static float blade(V p,V a,V b,V s,float wa,float wb,float th){V e=sub(b,a),q=sub(p,a);float l=len(e);e=mul(e,1/l);float t=dot(q,e);s=norm(sub(s,mul(e,dot(s,e))));V n=v(e.y*s.z-e.z*s.y,e.z*s.x-e.x*s.z,e.x*s.y-e.y*s.x);float x=fabsf(dot(q,s))-mixf(wa,wb,cl(t/l,0,1)),y=fabsf(dot(q,n))-th,z=fabsf(t-l*.5f)-l*.5f;return hypotf(hypotf(fmaxf(x,0),fmaxf(y,0)),fmaxf(z,0))+fminf(fmaxf(x,fmaxf(y,z)),0)-.22f;}
static float bonesF(V p,int inner){V m=p;m.z=fabsf(p.z);float d=1e9;int only=S.limb&(FORE|HIND|NECKB);if(S.limb&NOBONE)return d;V X=v(1,0,0);
 if(!only){ // spine: a drum for each bone, a blade on top, wings to the side
  float per=4.2f,i=cl(roundf(p.x/per),-10,10),cx=i*per,sy=96+2.2f*sinf((cx+10)*.045f),q=p.x-cx;
  d=fmaxf(hypotf(p.y-sy,p.z*.95f)-1.45f-.13f*q*q,fabsf(q)-1.93f)-.12f;
  d=smin(d,len(sub(m,v(cx,sy+1.7f,.9f)))-.85f,.8f); // arch
  for(int k=-1;k<=1;k++){float c2=(i+k)*per;if(c2<-43||c2>43)continue;float s2=96+2.2f*sinf((c2+10)*.045f),h=c2<-14?6.4f+2.9f*expf(-powf((c2+32)/9,2)):4.3f,ln=c2<-6?2.6f:-.9f;if(c2>30)h=2.8f;
   d=smin(d,blade(p,v(c2+.2f,s2+1.4f,0),v(c2+ln,s2+h,0),X,1.15f,c2<-6?.62f:1.15f,.14f),.7f);
   d=smin(d,len(sub(m,v(c2+2,s2+2.1f,1.0f)))-.62f,.6f);
   if(c2>8&&c2<32)d=smin(d,blade(m,v(c2,s2-.2f,1),v(c2-1.6f,s2-1.0f,6.4f),X,.95f,.60f,.10f),.6f);else if(c2<8)d=smin(d,len(sub(m,v(c2-.6f,s2+1.0f,2.3f)))-.72f,.8f);}}
 if(!only||(only&NECKB)){V a=v(-44,94,0),b=v(-65,115,0),e=sub(b,a),q=sub(p,a);float l=len(e);e=mul(e,1/l);V up=v(e.y,-e.x,0);if(up.y<0)up=mul(up,-1);float t=dot(q,e),per=l/6,i=cl(floorf(t/per),0,5),c=(i+.5f)*per,h=dot(q,up),u2=t-c;
  float k=fmaxf(hypotf(h,p.z*.85f)-1.75f-.09f*u2*u2,fabsf(u2)-per*.47f)-.15f;V o=add(a,mul(e,c));k=smin(k,blade(m,add(o,v(0,0,.8f)),add(add(o,mul(up,-1.1f)),v(1.2f,-.8f,3.3f)),e,1.5f,1.0f,.25f),.8f);k=smin(k,blade(p,add(o,mul(up,1.2f)),add(o,mul(up,2.9f)),e,1.5f,.9f,.2f),.7f);k=smin(k,len(sub(m,add(add(o,mul(up,1.1f)),v(-.9f,.9f,1.7f))))-.85f,.7f);d=fminf(d,k);}
 if(!only){ // ribs are flat straps; gristle carries them to the breastbone
 {float tr=torso(p),lean=(p.y-80)*.28f,rx=p.x+lean,i=cl(roundf((rx+42)/4.1f),0,12),off=rx+42-i*4.1f,low=58+fmaxf(0,i-7)*4.2f;float w=.62f+.38f*ss(88,66,p.y),dd=hypotf(off/w,(tr+1.3f)/.42f);dd=(dd-1)*.42f;dd=fmaxf(dd,low-p.y);dd=fmaxf(dd,p.y-96.5f);d=smin(d,dd,.5f);}
 {float x=cl(p.x,-45,-14),t=(x+45)/31;d=smin(d,len(v(p.x-x,(p.y-(62.5f-5*t)),p.z*.62f))-1.15f-.22f*cosf(p.x*1.55f),.6f);}}
 if(only?only&FORE:!(S.limb&NOFORE)&&(!OFF(SHOULDER)||!S.muscle)){
 if(!(S.limb&LOWER)){ // shoulder blade with its ridge, then the upper arm
  V t=v(-31,95,8.2f),g=v(-45,71.4f,10.5f),e=norm(sub(g,t)),s=norm(v(e.y,-e.x,0));V q=sub(m,t);float L=len(sub(g,t)),a=dot(q,e),b=dot(q,s),w=mixf(6.1f,1.4f,powf(cl(a/L,0,1),.72f)),n=m.z-(8.2f+a/L*2.3f)-.02f*b*b*.5f;
  float bl=smax(smax(fabsf(b+.6f)-w,-a-.3f,1.6f),a-L,1.2f);bl=smax(bl,fabsf(n)-.30f-.22f*ss(L-9,L,a),.25f);bl=smin(bl,ell(m,v(-45,71.6f,10.5f),v(1.9f,1.7f,1.7f)),1);float rd=fmaxf(fabsf(b+1.4f-.02f*a)-.2f,fmaxf(fabsf(n-.9f*ss(1,L*.7f,a))-1.0f*ss(0,L*.6f,a),fmaxf(-a+2,a-L+2.5f)));bl=smin(bl,rd-.12f,.5f);d=fminf(d,bl);
  float h=cone(m,v(-45.2f,68.6f,10.5f),v(-35,58,9.5f),1.45f,1.35f);h=smin(h,ell(m,v(-44.8f,69,10.2f),v(2.4f,2.3f,2.2f)),1);h=smin(h,ell(m,v(-46.8f,69.8f,12),v(1.3f,1.6f,1)),.7f);h=smin(h,cone(m,v(-35,57.6f,8.3f),v(-35,57.6f,10.7f),1.55f,1.45f),1);d=fminf(d,h);}
 if(!(S.limb&UPPER)){float f=cone(m,v(-34.6f,55.6f,9),v(-35.8f,35,8),1.25f,1.2f);f=smin(f,cone(m,v(-34.6f,55.4f,8),v(-34.6f,55.4f,10),1.35f,1.3f),1);f=smin(f,cone(m,v(-36,34.6f,7.1f),v(-36,34.6f,8.9f),1.35f,1.35f),1);
  f=smin(f,cone(m,v(-29.8f,61.6f,9),v(-32.6f,53,9),.95f,.8f),.6f);f=smin(f,cone(m,v(-32.6f,53,9),v(-34.4f,40,8.4f),.75f,.45f),.4f); // elbow point
  for(int k=0;k<4;k++)f=fminf(f,ell(m,v(-36.3f+(k&1)*.3f,(k&2)?31.3f:32.9f,(k&1)?7.1f:8.9f),v(1.25f,.85f,.95f)));
  f=fminf(f,smin(cone(m,v(-36,29.4f,8),v(-36,13,8),1.35f,1.15f),fminf(cone(m,v(-36,11.8f,7.1f),v(-36,11.8f,7.3f),1.15f,1.15f),cone(m,v(-36,11.8f,8.7f),v(-36,11.8f,8.9f),1.15f,1.15f)),.7f));
  if(!S.skin&&!S.muscle)for(int k=0;k<2;k++){float z=k?9.1f:6.9f;f=fminf(f,smin(cone(m,v(-36.6f,9.6f,z),v(-37.8f,6.6f,z),.95f,.75f),fminf(cone(m,v(-38.2f,5.6f,z),v(-38.7f,4.4f,z),.8f,.8f),cone(m,v(-38.4f,2.6f,z),v(-40.8f,1.5f,z),1.05f,.5f)),.2f));}d=fminf(d,f);}}
 if(!only){ // pelvis: flared wing, socket, seat bone, floor
 float w=blade(m,v(29.5f,98.6f,7.2f),v(41,89.6f,8),v(.5f,.65f,.35f),3.3f,1.0f,.28f);w=smin(w,cone(m,v(27.6f,97,10),v(29,97.4f,8.6f),.9f,1.0f),1.2f);w=smin(w,cone(m,v(39,91,8),v(45,87,7.9f),1.35f,2.1f),1.5f);w=smin(w,cone(m,v(46,87,7.4f),v(56.5f,85.4f,5.4f),1.4f,1.35f),1.2f);w=smin(w,cone(m,v(56,86.5f,5.8f),v(58,83.4f,5),1.2f,.9f),.8f);w=smin(w,cone(m,v(45,86,6.8f),v(42.5f,78.6f,.6f),1.15f,.95f),1);w=smin(w,cone(m,v(42.5f,78.4f,.6f),v(54,79.6f,.6f),1.0f,.8f),1);w=smin(w,cone(m,v(54,79.8f,.8f),v(56.4f,84,4.6f),.9f,1.0f),1);d=smin(d,w,.8f);}
 if(only?only&HIND:!(S.limb&NOHIND)){
 if(!(S.limb&LOWER)){float f=len(sub(m,v(45,86,9.4f)))-1.95f;f=smin(f,cone(m,v(45,85.6f,9.6f),v(43.4f,83.6f,11.6f),1.15f,1.4f),.8f);f=smin(f,ell(m,v(45.6f,86.6f,12.6f),v(1.6f,2.4f,1.15f)),1.2f);f=smin(f,cone(m,v(43.4f,82.6f,11.4f),v(34.6f,65,10),1.45f,1.45f),1.2f);f=smin(f,cone(m,v(34.6f,62.4f,8.6f),v(35.4f,61.6f,8.7f),1.65f,1.6f),1);f=smin(f,cone(m,v(34.6f,62.4f,11.3f),v(35.4f,61.6f,11.2f),1.65f,1.6f),1);d=fminf(d,f);if(!S.muscle||!OFF(KNUCKLE))d=fminf(d,ell(m,v(31.5f,62.6f,10),v(1.05f,1.9f,1.35f)));}
 if(!(S.limb&UPPER)){float f=cone(m,v(34.4f,58.6f,8.8f),v(34.6f,58.6f,11),1.6f,1.6f);f=smin(f,cone(m,v(35,58,9.8f),v(50.6f,45.4f,8),1.45f,1.15f),1.4f);f=smin(f,cone(m,v(32.6f,58.6f,10),v(38.6f,53.4f,9.4f),.95f,.6f),.9f);f=smin(f,cone(m,v(51,45,7.1f),v(51,45,9),1.3f,1.3f),.9f);
  f=fminf(f,smin(cone(m,v(52.4f,42.6f,8.5f),v(55.6f,48.2f,8.6f),1.05f,.95f),ell(m,v(56.1f,49.2f,8.6f),v(1.15f,1.3f,1.1f)),.6f));f=smin(f,ell(m,v(51.6f,42,8),v(1.75f,1.6f,1.55f)),.4f);f=fminf(f,ell(m,v(51.3f,39.6f,8),v(1.7f,.8f,1.6f)));
  f=fminf(f,smin(cone(m,v(51,38,8),v(48.8f,13,8),1.4f,1.15f),fminf(cone(m,v(48.6f,11.8f,7.1f),v(48.6f,11.8f,7.3f),1.15f,1.15f),cone(m,v(48.6f,11.8f,8.7f),v(48.6f,11.8f,8.9f),1.15f,1.15f)),.7f));
  if(!S.skin&&!S.muscle)for(int k=0;k<2;k++){float z=k?9.1f:6.9f;f=fminf(f,smin(cone(m,v(48,9.6f,z),v(46.8f,6.6f,z),.95f,.75f),fminf(cone(m,v(46.4f,5.6f,z),v(45.9f,4.4f,z),.8f,.8f),cone(m,v(46.2f,2.6f,z),v(43.8f,1.5f,z),1.05f,.5f)),.2f));}d=fminf(d,f);}}
 if(!only&&!S.muscle&&!S.skin&&!inner){ // skull
  float k=ell(p,v(-69.5f,118,0),v(6.3f,4.5f,4.1f));k=smin(k,cone(p,v(-75,117,0),v(-88,109.4f,0),3.7f,1.7f),2);k=smin(k,blade(p,v(-84,110.6f,0),v(-92,106.6f,0),v(0,0,1),1.5f,1.1f,.35f),1);k=smin(k,cone(m,v(-79,112.6f,2.6f),v(-86,109,1.6f),1.35f,.8f),1.4f);
  {V q=sub(m,v(-76.6f,117.6f,3.7f));float rg=hypotf(q.x*.88f,q.y);float ring=hypotf(rg-2.35f,(q.z-.3f)*.8f)-.55f;k=smin(k,ring,.8f);k=smax(k,-(hypotf(rg,fmaxf(-q.z-1.2f,0))-1.95f),.35f);} // eye socket
  k=smin(k,blade(m,v(-79,114,4.3f),v(-69.4f,115,4.7f),v(0,1,0),.65f,.4f,.18f),.5f);k=smax(k,-ell(p,v(-90,109.4f,0),v(3.4f,1.1f,1.05f)),.3f); // cheek arch, nose opening
  if(!SP)k=smin(k,cone(m,v(-66.5f,121.4f,3),v(-65.6f,125.6f,3.9f),1.6f,1.45f),1.1f);k=smin(k,ell(m,v(-63.6f,115,1.4f),v(1.3f,1.5f,1.1f)),.7f);
  float j=blade(m,v(-69.6f,115,4.1f),v(-70.6f,107.4f,3.5f),X,1.0f,1.9f,.22f);j=smin(j,cone(m,v(-71.6f,107.8f,3.4f),v(-84,105,1.5f),1.25f,.75f),1);j=smin(j,cone(m,v(-84,105,1.5f),v(-91.2f,104,.55f),.7f,.5f),.6f);
  for(int i=0;i<6;i++){float x=-74.2f-i*1.65f;V q=sub(m,v(x,111.2f+i*-.42f,2.75f-i*.20f));j=fminf(j,fmaxf(fmaxf(fabsf(q.x)-.70f,fabsf(q.z)-.45f),fabsf(q.y+.1f)-1.5f+.35f*fabsf(q.x))-.06f);} // cheek teeth
  if(p.x<-89)j=fminf(j,blade(p,v(-91,104.3f,0),v(-92.4f,105.6f,0),v(0,0,1),.95f,1.15f,.10f));
  if(!FILMING&&!SP)k=fminf(k,antler(m));if(GOATY||(MAL&&SP&&SP!=PIG))k=fminf(k,horns(m));d=fminf(d,fminf(k,j));}
 return d-.10f*(noise(mul(p,.9f))-.5f);}
// The body with its hide off: one smooth surface that all the muscles share.
// The heavy neck of pigs and cattle, laid straight on the real animal so the shortened neck does not pinch.
static float neckmass(void){V q=RAW;if(SP==PIG){q.z*=1.10f;return fminf(ell(q,v(-49,88,0),v(17,17.5f,14)),cone(q,v(-46,86,0),v(-60,90,0),15,11.5f));}if(SP==CATTLE){q.z*=1.35f;return cone(q,v(-42,88,0),v(-63,97,0),17.5f,9.5f);}if(SP==SHEEP){q.z*=1.15f;return cone(q,v(-42,88,0),v(-60,101,0),14.5f,8);}return 1e9f;}
static float flesh(V p){V m=p;m.z=fabsf(p.z);float d=torso(p)-.5f;if(SP&&!GOATY)d=smin(d,neckmass()+1.4f,5);
 d=smin(d,cone(m,v(-31,92,6.2f),v(-43,70,9.6f),9.6f,8.2f),8);d=smin(d,cone(m,v(-44,67,9.6f),v(-34,58,9),6.8f,4.7f),6);d=smin(d,cone(m,v(-34,58,9.2f),v(-35.6f,44,8.3f),4.6f,2.5f),4);d=smin(d,cone(m,v(-35.6f,44,8.3f),v(-36,30,8),2.3f,1.5f),2);d=smin(d,cone(m,v(-32.6f,50,8.6f),v(-33.6f,30,8),.9f,.55f),.8f);d=smin(d,ell(m,v(-36.2f,35,8),v(2.5f,2.4f,2.5f)),1.2f);
 d=smin(d,cone(m,v(39,88,6.4f),v(37,66,8.8f),12.4f,8.6f),8);d=smin(d,cone(m,v(51,83,5.6f),v(45,62,8),7.6f,5.2f),7);d=smin(d,cone(m,v(37,63,9),v(47,51,8.2f),6.8f,3.4f),6);d=smin(d,cone(m,v(47,51,8.2f),v(52,43,8),3,1.6f),3);d=smin(d,cone(m,v(46,62,8),v(54.6f,49.5f,8),3.2f,1.7f),4);d=smin(d,cone(m,v(52,43,8),v(50,34,8),2.2f,1.5f),1.6f);d=smin(d,ell(m,v(51.6f,43.5f,8),v(2.9f,2.6f,2.7f)),1.2f);d=smin(d,cone(m,v(54.2f,48.4f,8),v(51.4f,38,8),1.6f,1.3f),2);d=smin(d,ell(m,v(33.5f,61,11.2f),v(2.8f,3.4f,2.6f)),2);
 V n=p;n.z*=1.25f;d=smin(d,cone(n,v(-40,88,0),v(-66,115,0),14.4f,7.2f),11);
 // back line: flat over the loin, a slight dip behind the withers
 d=smin(d,cone(m,v(-20,100,2.2f),v(36,99.5f,3.6f),3.6f,4.2f),6);
 return d;}
// Head and lower legs, shaped from red deer proportions.
// Head proportions: width, depth and length along the nose, measured from the brow.
static V headW(V p){if(!SP&&!VR)return p;const Sp*k=SX;V a=v(-.866f,-.5f,0),b=v(-.5f,.866f,0),q=sub(p,v(-74,116.6f,0));float t=dot(q,a),h=dot(q,b);if(t>0)t/=k->hl;h/=k->hh;return v(-74+a.x*t+b.x*h,116.6f+a.y*t+b.y*h,p.z/k->hw);}
static float ownhead(V p);static float ownear(V p);static float headF(V p){if((SP==PIG||SP==CATTLE)&&!VR)return ownhead(p);p=headW(p);V m=p;m.z=sqrtf(p.z*p.z+.05f);
 float d=ell(p,v(-71,118.0f,0),v(7.4f,5.5f,5.2f)); // braincase
 d=smin(d,cone(p,v(-74,116.6f,0),v(-89.4f,107.9f,0),4.9f,2.75f),3); // long nose, nearly straight
 d=smin(d,cone(m,v(-88.6f,107.6f,1.0f),v(-91.2f,105.9f,1.35f),2.35f,2.05f),2.2f); // blunt, square muzzle
 d=smin(d,cone(m,v(-69.6f,113.0f,3.0f),v(-86.8f,103.7f,1.0f),2.9f,1.25f),3); // lower jaw
 d=smin(d,ell(p,v(-88.2f,103.3f,0),v(2.1f,1.15f,1.7f)),1.3f); // chin, set back from the top lip
 d=smin(d,ell(m,v(-73,113.2f,3.5f),v(6,4.8f,2.2f)),2.4f); // cheek muscle
 d=smin(d,ell(m,v(-76,119.6f,3.8f),v(4.0f,1.4f,1.7f)),2.6f); // bone over the eye
 d=smin(d,cone(m,v(-78.5f,115.4f,3.7f),v(-85,111,2.4f),1.15f,.8f),2.2f); // cheekbone
 if(!SP&&(VR<=MOOSE||VR>=FALLOW)&&!FEM)d=smin(d,cone(m,v(-66.4f,122.6f,3.4f),v(-65.6f,125.6f,3.9f),2.1f,1.8f),2); // antler stalks
 if(SP==SHEEP)d=smin(d,cone(p,v(-76,118.4f,0),v(-86,112.2f,0),3.1f,2.5f),2.5f); // Roman nose
 if(SP==CATTLE){d=smin(d,cone(m,v(-88.6f,107.4f,1.4f),v(-91.6f,105.6f,2.0f),2.7f,2.4f),2);d=smin(d,ell(p,v(-67.5f,122.5f,0),v(3.2f,2.6f,3.4f)),2);d=smin(d,cone(p,v(-74.5f,117.6f,0),v(-88.0f,109.6f,0),4.6f,3.7f),4);d=smin(d,cone(m,v(-71,111,2.6f),v(-88,104.8f,1.8f),3.6f,2.5f),3.5f);}
 if(VR==MOOSE){d=smin(d,ell(p,v(-89.6f,107.6f,0),v(5.2f,4.4f,3.6f)),2.5f);d=smin(d,ell(p,v(-92,104.6f,0),v(2.8f,3.0f,2.9f)),1.5f);}
 if(VR==ZEBRA){d=smin(d,ell(m,v(-72,110.5f,2.6f),v(6.5f,6.2f,2.5f)),3);d=smin(d,ell(p,v(-89.5f,106.2f,0),v(3.4f,3.4f,3.2f)),2);}
 if(BEAR){d=smin(d,ell(p,v(-69,118.6f,0),v(7.6f,6.2f,5.6f)),3);d=smin(d,ell(m,v(-70,112,3.4f),v(7,5.6f,3.2f)),3);}
 if(SP==PIG&&!VR){d=smin(d,ell(m,v(-66,109,3),v(8,7,3.8f)),4);d=smin(d,cone(p,v(-84,111,0),v(-92.2f,106.8f,0),3.1f,2.75f),2);{V a=v(-.866f,-.5f,0),q=sub(p,v(-93,106.4f,0));float t=dot(q,a),h=len(sub(q,mul(a,t)));d=smin(d,fmaxf(h-3.0f,fabsf(t)-.55f)-.25f,.5f);}}
 {V q=sub(m,v(-81.3f,115.3f,3.9f));float t=q.x*.80f+q.y*.60f,c=-q.x*.60f+q.y*.80f;d+=.42f*expf(-t*t*.55f-c*c*5);} // slit of the tear gland
 {V q=sub(p,v(-91,104.9f,0));float ln=fabsf(q.y-.40f*q.x+.035f*q.x*q.x*(q.x>0?-.55f:0));if(p.x<-83.5f&&p.x>-94)d+=.20f*expf(-ln*ln*34)*ss(-83.6f,-86.5f,p.x);} // closed mouth
 {V q=sub(m,v(-92.7f,107.7f,1.95f));float t=q.y*.9f+q.x*.35f,c=q.x*.6f+q.z*.5f;d+=1.0f*expf(-t*t*1.5f-c*c*2.6f);d-=.16f*expf(-powf((hypotf(t*.8f,c*1.3f)-1.15f)/.35f,2));} // nostril with a soft rim
 d+=.18f*expf(-p.z*p.z*7)*ss(-91.5f,-92.8f,p.x); // groove between the nostrils
 {V q=v((m.x+77.1f)*.66f+(m.y-118.05f)*.24f,(m.y-118.05f)*1.10f,(m.z-5.4f)*.35f);float l=len(q);d+=1.5f*expf(-powf(l/1.14f,4))-.20f*expf(-powf((l-1.62f)/.33f,2));d-=.10f*expf(-powf((l-2.2f)/.22f,2))*(m.y>118?1:.6f);} // eye with lids and a fold above
 return d;}
static V earAx(void){return norm(SP==SHEEP?v(.22f,-.16f,.96f):SP==TAHR?v(.40f,.10f,.90f):SP==CHAMOIS?v(.46f,.60f,.62f):GOATY?v(.30f,-.30f,.90f):SP==CATTLE?v(.62f,-.14f,.80f):SP==PIG?v(-.30f,.72f,.62f):v(.42f,.46f,.80f));}
static float ear(V m){if(BEAR){V b=v(-65.0f,125.0f,5.4f),q=sub(m,b);float e=hypotf(hypotf(q.y*.95f,q.z-.6f),q.x*2.2f)-3.1f;V k=sub(m,v(-66.7f,125.6f,6.2f));return fmaxf(e,-(hypotf(hypotf(k.y,k.z),k.x*1.6f)-1.7f))*.7f;}V b=SP==PIG?v(-65.6f,123.4f,5.2f):SP==CATTLE?v(-64.6f,120.6f,6.2f):v(-64.8f,121.6f,4.3f+(SP?.6f:0)),ax=earAx(),up=SP==PIG?norm(v(-.80f,-.52f,.22f)):norm(v(-.66f,.72f,-.07f));up=norm(sub(up,mul(ax,dot(up,ax))));V e=sub(m,b);float t=dot(e,ax),L=SP==SHEEP?14.f:SP==TAHR?11.5f:SP==CHAMOIS?15.f:GOATY?17.f:SP==PIG?15.5f:16.5f;V sd=norm(v(ax.y*up.z-ax.z*up.y,ax.z*up.x-ax.x*up.z,ax.x*up.y-ax.y*up.x));float a=dot(e,up),c=dot(e,sd),k=cl(t/L,0,1);
 float w=(SP==CATTLE?5.0f:SP==PIG?6.2f:SP==SHEEP?3.4f:3.5f)*powf(sinf(M_PI*powf(.04f+.93f*k,.72f)),.8f)+.25f;float cup=(.34f-.16f*k)*(a*a)/fmaxf(w,.6f)*1.1f; // rolled at the base, open at the tip
 float th=.36f-.16f*k+(COARSE?.45f:SP==PIG?.22f:0);float dd=hypotf(fmaxf(fabsf(a)-w,0),fmaxf(fabsf(c+cup-1.1f*(1-k))-th,0))+fminf(fmaxf(fabsf(a)-w,fabsf(c+cup-1.1f*(1-k))-th),0);dd=fmaxf(dd-.10f,fmaxf(-t-1,t-L));float base=cone(m,b,add(b,mul(ax,4)),1.9f,1.3f);return smin(dd*.6f,base,1.2f);}
// The pig and the cow have heads of their own, not a stretched deer's. Head space: x runs forward along the face, y up from it, z out to the side.
#define OWNHEAD ((SP==PIG||SP==CATTLE)&&!VR)
static V hsp(V p){V q=sub(p,v(-74,116.6f,0));return v(q.x*-.866f+q.y*-.5f,q.x*-.5f+q.y*.866f,p.z);}
static V eyeAt(void){return SP==PIG?v(7.4f,1.3f,5.25f):v(6.6f,1.7f,6.35f);}
static float leaf(V m,V b,V ax,V nr,float L,float W,float tip,float cup,float th){ax=norm(ax);nr=norm(sub(nr,mul(ax,dot(nr,ax))));V sd=v(ax.y*nr.z-ax.z*nr.y,ax.z*nr.x-ax.x*nr.z,ax.x*nr.y-ax.y*nr.x),e=sub(m,b);float t=dot(e,ax),a=dot(e,sd),k=cl(t/L,0,1);
 float w=W*powf(sinf(M_PI*powf(.10f+.89f*k,tip)),.85f)+.2f,c=dot(e,nr)-cup*(a*a)/W*(1-.45f*k)+.9f*k*k,x=fabsf(a)-w,y=fabsf(c)-(th+(COARSE?.34f:0))*(1-.5f*k);float d=hypotf(fmaxf(x,0),fmaxf(y,0))+fminf(fmaxf(x,y),0)-.12f;d=fmaxf(d,fmaxf(-t-1,t-L));return smin(d*.7f,cone(m,b,add(b,mul(ax,3.2f)),2.0f,1.2f),1.6f);}
static float ownhead(V p){V h=hsp(p),m=h;m.z=sqrtf(h.z*h.z+.05f);float d;
 if(SP==CATTLE){
  d=cone(m,v(-2.5f,.2f,2.6f),v(8,.4f,2.4f),4.4f,3.8f);            // broad, flat forehead
  d=smin(d,cone(m,v(-6.0f,2.6f,3.4f),v(-5.6f,2.6f,0),3.0f,3.2f),2.5f);         // poll, the bump between the ears
  d=smin(d,cone(m,v(7,.4f,1.7f),v(21,-1.0f,1.5f),3.9f,3.1f),2.5f);  // straight nose
  d=smin(d,ell(m,v(23.4f,-2.0f,1.7f),v(3.7f,3.7f,3.7f)),2);         // wide, square muzzle
  d=smin(d,cone(m,v(-1,-6.6f,2.7f),v(19,-5.4f,1.3f),3.9f,2.2f),4);  // lower jaw
  d=smin(d,ell(h,v(21.4f,-5.7f,0),v(3.4f,1.9f,2.9f)),1.4f);        // chin
  d=smin(d,ell(m,v(1.5f,-3.6f,3.2f),v(8.5f,5.4f,3.0f)),4);          // cheek
  d=smin(d,cone(m,v(-3,-3.6f,2.4f),v(18.5f,-3.4f,1.9f),5.2f,3.3f),4);   // the deep jaw tapers evenly to the chin
  d=smin(d,cone(m,v(3.4f,2.9f,5.0f),v(9.0f,2.6f,4.6f),1.3f,1.0f),2.4f); // brow
  d=smin(d,cone(m,v(8,-1.4f,4.2f),v(15,-2.0f,2.7f),1.4f,.8f),2.4f);     // cheekbone
  {V q=sub(m,v(25.6f,-.9f,3.0f));float t=q.y*.75f+q.x*.35f,c=q.z*.75f-q.y*.45f;d+=1.3f*expf(-t*t*.95f-c*c*2.6f);d-=.18f*expf(-powf((hypotf(t*.75f,c*1.3f)-1.35f)/.4f,2));}
  {float ln=fabsf(h.y+4.35f-.010f*(h.x-20)*(h.x-20)*(h.x<20)+.25f*ss(24,27,h.x));d+=.34f*expf(-ln*ln*16)*ss(13.5f,16.5f,h.x);}
  d+=.22f*expf(-h.z*h.z*5)*ss(25,26.5f,h.x);
 }else{
  d=ell(m,v(-2,.4f,1.5f),v(8.6f,6.4f,5.0f));                        // high, wide skull
  d=smin(d,cone(m,v(4,-1.4f,.9f),v(13,-3.3f,.3f),5.0f,3.9f),3.5f);   // the face dips below the eyes
  d=smin(d,cone(h,v(12,-3.3f,0),v(20.6f,-3.9f,0),3.95f,3.45f),2);    // snout, a short tube
  d=smin(d,cone(m,v(1,-6.6f,2.5f),v(14.5f,-7.0f,.9f),4.4f,2.1f),3.5f); // lower jaw
  d=smin(d,cone(m,v(14,-4.2f,.5f),v(1,-3.8f,2.3f),3.7f,5.3f),3);         // the face widens evenly from the snout
  d=smin(d,cone(m,v(1,-3.8f,2.3f),v(-13,-3.5f,3.2f),5.3f,7.4f),4);          // and carries on back into the neck
    d=smin(d,ell(m,v(4.4f,2.6f,4.7f),v(2.6f,1.0f,1.0f)),2.4f);   // soft fold at the back of the lid, so it does not frown
  {float t=(h.x-21.2f)*.98f+(h.y+3.9f)*.16f,rr=hypotf(h.y+3.9f,h.z*.93f);d=smin(d,smax(rr-3.95f,fabsf(t)-.62f,.5f),.7f);} // flat disc at the end
  if(h.x>19){float o=hypotf((h.y+3.8f)*.86f,m.z-1.45f);d+=1.5f*expf(-powf(o/.86f,4));}
  d+=.13f*sinf(h.x*2.7f)*ss(9,12,h.x)*ss(19.5f,17.5f,h.x)*ss(-4.5f,-2.5f,h.y);  // wrinkles over the snout
  {float ln=fabsf(h.y+6.9f-.018f*(h.x-17)*(h.x-17)*(h.x<17));d+=.36f*expf(-ln*ln*14)*ss(8.0f,10.5f,h.x)*ss(21.4f,20,h.x);}
 }
 // eye: a shallow socket, two lids and a fold above
 {V e=eyeAt(),q=sub(m,e);float s=SP==PIG?.98f:1.36f;float l=hypotf(hypotf(q.x/(s*1.45f),(q.y+.10f*q.x)/s),q.z/(s*2.2f));d+=(MESH&&!FILMING?0:1.0f)*s*expf(-powf(l/.86f,4))-(MESH&&!FILMING?.12f:.30f)*s*expf(-powf((l-1.24f)/.26f,2))-(SP==PIG?.03f:.10f)*s*expf(-powf((l-1.8f)/.22f,2))*(q.y>0);}
 return d;}
static float ownear(V p){V h=hsp(p),m=h;m.z=fabsf(h.z);return SP==PIG?leaf(m,v(-4.2f,5.0f,4.5f),v(.30f,.74f,.60f),v(.92f,-.10f,-.30f),12.5f,5.2f,.62f,.16f,.42f):leaf(m,v(-6.0f,1.0f,5.4f),v(-.16f,-.10f,.98f),v(.90f,.42f,.12f),13.5f,4.4f,.74f,.30f,.42f);}
static float paw(V m,float x){float d=ell(m,v(x+1.6f,2.6f,8),v(6.4f,2.9f,4.1f));for(int k=0;k<4;k++)d=smin(d,ell(m,v(x-3.6f+.45f*fabsf(k-1.5f),2.0f,5.2f+k*1.87f),v(2.3f,1.9f,1.05f)),.45f);return smin(d,cone(m,v(x+2.6f,4,8),v(x+4.4f,13,8),3.4f,3.0f),2.5f);}
static float claws(V m,float x){float d=1e9f;for(int k=0;k<4;k++){float z=5.2f+k*1.87f;d=fminf(d,branch(m,v(x-5.0f+.45f*fabsf(k-1.5f),2.3f,z),v(x-7.4f,2.5f,z),v(x-8.4f,.7f,z),.48f,.12f));}return d;}
static float shins(V m){float d=1e9f;
 // front: forearm, knee, cannon, fetlock, pastern
 d=cone(m,v(-34.4f,50,8.6f),v(-35.7f,34,8),3.1f,2.0f);d=smin(d,ell(m,v(-36.4f,32.4f,8),v(2.35f,3.5f,2.35f)),1.6f);d=smin(d,cone(m,v(-36,30,8),v(-36,13,8),1.55f,1.4f),1.4f);d=smin(d,cone(m,v(-34.4f,30,8),v(-34.2f,13,8),.85f,.9f),.9f);
 d=smin(d,ell(m,v(-35.7f,11.4f,8),v(2.1f,2.3f,2.25f)),1.2f);d=smin(d,cone(m,v(-36,10.6f,7),v(-38.6f,5.4f,6.8f),1.35f,1.35f),.8f);d=smin(d,cone(m,v(-36,10.6f,9),v(-38.6f,5.4f,9.3f),1.35f,1.35f),.8f);
 // back: gaskin, hock, cannon, fetlock, pastern
 float h=cone(m,v(45,55,8.4f),v(50.6f,46,8),4.2f,2.5f);h=smin(h,cone(m,v(49,58,8),v(55.4f,48.8f,8),1.8f,1.5f),2.4f);h=smin(h,ell(m,v(52,43.5f,8),v(2.7f,4,2.2f)),1.6f);h=smin(h,cone(m,v(51.4f,41,8),v(48.6f,13,8),1.75f,1.5f),1.4f);h=smin(h,cone(m,v(54.8f,47.6f,8),v(50.6f,13,8),1.1f,.9f),1.f);
 h=smin(h,ell(m,v(48.9f,11.4f,8),v(2.15f,2.3f,2.25f)),1.2f);h=smin(h,cone(m,v(48.4f,10.6f,7),v(45.6f,5.4f,6.8f),1.35f,1.35f),.8f);h=smin(h,cone(m,v(48.4f,10.6f,9),v(45.6f,5.4f,9.3f),1.35f,1.35f),.8f);
 if(BEAR){d=smin(d,cone(m,v(-35,46,8.4f),v(-36.5f,10,8),4.6f,3.5f),3);d=smin(d,paw(m,-39.6f),2);h=smin(h,cone(m,v(46,52,8.2f),v(48.6f,10,8),5.0f,3.3f),3);h=smin(h,paw(m,44.6f),2);}
 if(VR==ZEBRA){d=smin(d,cone(m,v(-36,10.6f,8),v(-38.4f,5,8.05f),1.9f,2.1f),.8f);h=smin(h,cone(m,v(48.4f,10.6f,8),v(45.8f,5,8.05f),1.9f,2.1f),.8f);}
 return fminf(d,h);}
static float hoof(V m,float x){if(BEAR)return claws(m,x);if(VR==ZEBRA){V q=sub(m,v(x+.4f,0,8.05f));float t=cl(q.y/5.4f,0,1),R0=mixf(3.5f,2.5f,t);float d=hypotf((q.x+.9f-(q.y)*.42f)*.90f,q.z)-R0;return fmaxf(d,fmaxf(q.y-5.4f-.3f*q.x,.3f-q.y))*.8f;}float d=1e9f;for(int k=0;k<2;k++){float z=k?9.35f:6.75f,s=k?1:-1;V q=sub(m,v(x,0,z));q.z-=s*.10f*(q.x<0?-q.x*.2f:0);
  float top=5.6f+(q.x)*.36f,len2=3.3f;float w=1.32f*sqrtf(cl(1-powf((q.x+.4f)/len2,2)*.86f,.04f,1))*(1-.055f*(q.y-1));float h=fmaxf(q.y-top,.35f-q.y);float fr=-(q.x+3.5f-(q.y)*.46f);h=fmaxf(h,fr*.9f);h=fmaxf(h,q.x-2.5f-.15f*q.y);h=fmaxf(h,fabsf(q.z)-w);d=fminf(d,h-.12f);
  d=fminf(d,ell(m,v(x+3.6f,8.9f,k?9.2f:6.9f),v(.75f,1.15f,.65f)));} // dewclaws
 return d*.7f;}
static V pose(V p){
 if(p.z>1.5f&&p.y<66){float k=ss(66,30,p.y)*.55f+.45f*cl((66-p.y)/66,0,1);k*=ss(1.5f,4,p.z);if(p.x>4)p.x+=11.5f*k;else p.x-=9.f*k;} // far hind leg forward, far front leg back
 if(p.x<-38&&p.y>76){float t=ss(-40,-72,p.x-(p.y-100)*.35f);t*=ss(76,96,p.y);float a=-.42f*t,c=cosf(a),n=sinf(a);V q=sub(p,v(-52,100,0));p=add(v(q.x*c-q.z*n,q.y,q.x*n+q.z*c),v(-52,100,0));float b=.07f*t;q=sub(p,v(-62,116,0));c=cosf(b);n=sinf(b);p=add(v(q.x*c+q.y*n,-q.x*n+q.y*c,q.z),v(-62,116,0));}
 return p;}
// On its back the legs fall open to the sides, so they do not stand up between you and the belly.
static V splay(V p){float a=fabsf(p.z),s=p.z<0?-1:1,z0=5.5f,y0=67,q=a-z0,w=y0-p.y,r=hypotf(q,w);if(r<3||p.y>y0+34)return p;float ph=atan2f(q,w),th=(SP==PIG||SP==SHEEP||SP==CATTLE?1.12f:1.05f);
 float k=fmaxf(ss(-60,-46,p.x)*ss(4,-26,p.x),ss(6,34,p.x)*ss(66,58,p.x))*ss(5,21,r)*ss(1.95f,1.60f,ph);float t=ph-th*k,lo=fminf(ph,-.30f);if(t<lo)t=lo;return v(p.x,y0-r*cosf(t),s*fmaxf(z0+r*sinf(t),0));}
static float earbit(V p){return ss(6.2f,7.6f,fabsf(p.z))*ss(112,115,p.y)*ss(-57,-59.5f,p.x);} // ears stay clear of the wool
static float woolly(V p){return SP==SHEEP?ss(48,55,p.y)*ss(-72,-64,p.x+(118-p.y)*.35f)*(1-earbit(p)):0;}
// The elephant has a body of its own.
static float eleEar(V m){V c=v(-39,100,23.5f),u=norm(v(.80f,.10f,.58f)),e=sub(m,c);V n=norm(v(-.58f,0,.80f));float a=dot(e,u),b=e.y-.10f*a,h=dot(e,n)+.010f*a*a+.006f*b*b-1.5f+1.1f*sinf(b*.22f+a*.1f)*ss(4,16,a);float w=b<0?21-.42f*fabsf(b)*.8f:21-.012f*b*b;return smax((hypotf(a/fmaxf(w,4),b/(b<0?30.f:21.f))-1)*17.f,fabsf(h)-.75f,1.2f)*.55f;}
static void elephant(V p,R*r){V m=p;m.z=fabsf(p.z);
 float d=ell(p,v(4,87,0),v(46,30,23));d=smin(d,ell(p,v(-28,95,0),v(26,29,19)),10);d=smin(d,ell(p,v(36,90,0),v(21,27,18)),10);d=smin(d,cone(p,v(-20,117,0),v(20,113,0),4,4),12);
 d=smin(d,cone(m,v(-31,74,11.5f),v(-33,42,11.5f),11.5f,8.6f),8);d=smin(d,cone(m,v(-33,42,11.5f),v(-33,7,11.5f),8.0f,7.4f),4);d=smin(d,ell(m,v(-34,3.5f,11.5f),v(9.2f,5.2f,8.6f)),2.5f);
 d=smin(d,cone(m,v(35,76,11),v(37,46,11.5f),14.5f,9),8);d=smin(d,cone(m,v(37,46,11.5f),v(43,28,11.5f),8.4f,7),4);d=smin(d,cone(m,v(43,28,11.5f),v(41.5f,7,11.5f),6.9f,7),3);d=smin(d,ell(m,v(40.6f,3.5f,11.5f),v(8.8f,5,8.2f)),2.5f);
 d=smin(d,ell(p,v(-46,103,0),v(17,20,15)),8);float hd=ell(p,v(-60,108,0),v(16,17,13));hd=smin(hd,ell(p,v(-63,117,0),v(12.5f,10.5f,10.5f)),5);hd=smin(hd,ell(m,v(-66,101,6),v(9,11,6.6f)),4);hd=smin(hd,cone(p,v(-60,96,0),v(-75,83,0),6.5f,3.2f),4);
 hd=smin(hd,branch(p,v(-73,106,0),v(-93,80,0),v(-88,38,0),9.4f,5.0f),4);hd=smin(hd,branch(p,v(-88,38,0),v(-86,18,0),v(-95,13,0),5.0f,2.9f),2);hd=smin(hd,cone(m,v(-71,99,6),v(-80,88.5f,8.4f),4.6f,3.4f),3);d=smin(d,hd,6);
 d-=.34f*sinf(p.y*1.9f+.8f*noise(mul(p,.4f)))*ss(-72,-80,p.x);d-=.55f*(noise(v(p.x*.32f,p.y*.9f,p.z*.5f))-.5f)+.35f*(noise(mul(p,1.1f))-.5f);
 for(int k=0;k<4;k++)for(int h=0;h<2;h++){float A=-.95f+k*.62f;d=smin(d,ell(m,v((h?40.6f:-34)-8.0f*cosf(A),2.8f,11.5f+7.2f*sinf(A)),v(1.8f,2.2f,2.0f)),.35f);}
 d=smin(d,eleEar(m),1.6f);d=smin(d,branch(p,v(54,104,0),v(63,88,0),v(60,52,0),2.4f,1.0f),2.5f);d=smin(d,ell(p,v(59.6f,46,0),v(1.4f,8,1.4f)),1);
 u(r,d,HIDE,0);u(r,len(sub(m,v(-70.5f,107.5f,11.2f)))-1.55f,EYE,0);{float g=FEM?.62f:1;V b=v(-79,89.5f,8.2f),q=add(b,mul(sub(m,b),1/g));u(r,branch(q,b,v(-91,77,11),v(-104,82,10),2.5f,.7f)*g,ANTLER,0);}}
// ---- birds. One plan, with its own neck, legs and bill for each.
typedef struct{V bc,br;float tilt;V n0,n1,n2;float r0,r1,r2;V hr;float bill,bw,bh;float hip,leg,foot;}Bird;
static const Bird BRD[4]={
 {{4,64,0},{49,25,24},.10f,{-28,76,0},{-47,98,0},{-56,114,0},15,8.5f,8,{12.5f,10.5f,9.2f},22,5.2f,2.6f,48,2.7f,15},
 {{8,70,0},{48,25,23},.12f,{-26,80,0},{-45,108,0},{-47,139,0},14,5.6f,5.0f,{9.4f,7.2f,6.2f},13,3.3f,2.9f,54,2.9f,14},
 {{14,52,0},{46,23,22},.10f,{-20,62,0},{-46,88,0},{-34,130,0},12,4.6f,4.0f,{8.4f,6.2f,5.4f},14,3.0f,2.6f,36,2.7f,14},
 {{6,92,0},{36,20,19},.16f,{-22,102,0},{-32,124,0},{-35,146,0},8,3.6f,2.8f,{6.2f,4.6f,4.0f},8.5f,2.4f,1.6f,82,2.5f,9}};
static V headAt(void){const Bird*b=BRD+VR-DUCK;return add(b->n2,v(-b->hr.x*.42f,b->hr.y*.42f,0));}
static void bird(V p,R*r){const Bird*b=BRD+VR-DUCK;V m=p;m.z=fabsf(p.z);int emu=VR==EMU;
 V q=sub(p,b->bc);{float c=cosf(b->tilt),n=sinf(b->tilt);q=v(q.x*c-q.y*n,q.x*n+q.y*c,q.z);}V mq=q;mq.z=fabsf(q.z);V o=v(0,0,0);
 float d=ell(q,o,b->br);d=smin(d,ell(q,v(-b->br.x*.42f,-b->br.y*.10f,0),v(b->br.x*.52f,b->br.y*.96f,b->br.z*.92f)),6);
 // breast, rump and tail
 if(!emu){d=smin(d,cone(v(q.x,q.y,q.z*.55f),v(b->br.x*.62f,2,0),v(b->br.x*1.34f,b->br.y*.30f,0),12,3.0f),7);d=smin(d,fmaxf(ell(q,v(b->br.x*1.36f,b->br.y*.30f,0),v(15,2.1f,11)),q.x-b->br.x*1.62f),3);}
 else{float hang=ell(q,v(16,-7,0),v(25,20,19));d=smin(d,hang,8);d-=.9f*(noise(v(p.x*.55f+p.y*.2f,p.y*.10f,p.z*.55f))-.4f)+.7f*fabsf(sinf(atan2f(p.z,p.y-96)*17+p.x*.35f+2*noise(mul(p,.12f))));}
 // neck: a bend of short lengths, then the head
 {float nd=1e9f;V a=b->n0;for(int i=1;i<=8;i++){float t=i/8.f,u1=1-t,tp=(i-1)/8.f;V e=add(add(mul(b->n0,u1*u1),mul(b->n1,2*u1*t)),mul(b->n2,t*t));if(VR==SWAN){V c1=v(-44,70,0),c2=v(-56,112,0);e=add(add(mul(b->n0,u1*u1*u1),mul(c1,3*u1*u1*t)),add(mul(c2,3*u1*t*t),mul(b->n2,t*t*t)));}
   #define RR(t) ((t)<.5f?mixf(b->r0,b->r1,(t)*2):mixf(b->r1,b->r2,(t)*2-1))
   nd=smin(nd,cone(p,a,e,RR(tp),RR(t)),1);a=e;}d=smin(d,nd,emu?5:7);}
 V h=headAt(),hq=sub(p,h),hm=hq;hm.z=fabsf(hq.z);d=smin(d,ell(p,h,b->hr),2.5f);d=smin(d,ell(p,add(h,v(-b->hr.x*.45f,-b->hr.y*.16f,0)),v(b->hr.x*.8f,b->hr.y*.72f,b->hr.z*.74f)),2);
 if(emu)d-=.35f*fabsf(sinf(p.y*2.2f+p.z*3))*ss(-2,6,hq.x);
 // folded wing, with the long feathers crossing over the tail
 if(!emu){V w=mq;float wd=ell(w,v(4,b->br.y*.26f,b->br.z*.86f),v(b->br.x*.80f,b->br.y*.60f,5.4f));wd=smin(wd,cone(v(w.x,w.y,w.z*1.5f),v(b->br.x*.5f,b->br.y*.40f,b->br.z*1.02f),v(b->br.x*1.24f,b->br.y*.56f,5),6,1.4f),4);float row=sinf(w.x*.62f+w.y*.42f),ln=sinf((w.y-w.x*.16f)*1.5f);wd-=.32f*(w.x<12?row:ln);d=smin(d,wd,mixf(6,1.3f,ss(-b->br.x*.45f,-b->br.x*.05f,w.x)));}
 // thigh
 {V k=v(b->bc.x+(emu?2:4),b->hip-(emu?22:15),b->br.z*.50f);d=smin(d,cone(m,v(b->bc.x+5,b->hip+(emu?8:4),b->br.z*.52f),k,emu?11.5f:10,emu?5.4f:4.2f),5);
  float kn=b->hip-(emu?22:15);V an=v(b->bc.x+(emu?9:9),kn*.93f,k.z);(void)an;V ft=v(b->bc.x+3,3.2f,k.z);
  float l=emu?branch(m,k,v(b->bc.x+12,40,k.z),ft,4.4f,2.6f):branch(m,k,v(b->bc.x+8,kn*.62f,k.z),ft,b->leg+.8f,b->leg);
  // toes, webbed on the water birds
  V tq=sub(m,ft);float a=-tq.x,toe=1e9f;for(int i=-1;i<2;i++)toe=smin(toe,cone(tq,o,v(-b->foot*(i?.88f:1),-1.6f,i*b->foot*(emu?.34f:.56f)),b->leg*.95f,b->leg*.45f),1);if(!emu){float w=fmaxf(fmaxf(-a,a-b->foot*.80f),fabsf(tq.z)-a*.56f);toe=smin(toe,fmaxf(w,fabsf(tq.y+1.4f)-.55f),1);toe=smin(toe,cone(tq,o,v(6,-1,0),1.6f,.7f),.8f);}
  u(r,fminf(l,toe),HOOF,emu?1.5f:1);}
 if(!MESH&&!emu)d-=.10f*(noise(v(p.x*1.2f,p.y*3,p.z*3))-.5f);
 u(r,d,HIDE,0);
 // bill
 {V a=add(h,v(-b->hr.x*.72f,-b->hr.y*.20f,0)),e=add(a,v(-b->bill,-b->hr.y*.42f,0));float t=cl((a.x-p.x)/b->bill,0,1);float w=VR==DUCK?mixf(b->bw,b->bw*1.12f,ss(.4f,.9f,t)):mixf(b->bw,b->bw*.62f,t),hh=mixf(b->bh+1.5f,b->bh*(VR==DUCK?.62f:.6f),t);V c=add(a,mul(sub(e,a),t));V z=sub(p,c);float bd=(hypotf(hypotf(z.y/hh,z.z/w),(p.x<e.x?(e.x-p.x)/2.2f:0))-1)*fminf(w,hh)*.7f;bd=fmaxf(bd,p.x-a.x-5);u(r,bd,NOSE,.5f);}
 u(r,len(sub(hm,v(-b->hr.x*.34f,b->hr.y*.24f,b->hr.z*.80f)))-(emu?1.4f:VR==DUCK?2.2f:1.6f),EYE,0);}
static void roo(V p,R*r){V m=p;m.z=fabsf(p.z);
 float d=ell(p,v(18,64,0),v(25,25,19));d=smin(d,cone(p,v(12,72,0),v(-18,106,0),19,12.5f),9);d=smin(d,cone(p,v(-18,106,0),v(-33,127,0),9.5f,6.4f),6);
 // big back leg: thigh, shin, and the long foot
 d=smin(d,cone(m,v(22,68,13),v(4,42,17),16.5f,10),6);d=smin(d,cone(m,v(4,42,17),v(33,16,14.5f),8.4f,3.8f),4);d=smin(d,cone(m,v(33,14,14.5f),v(24,6,14.5f),4.2f,4),3);d=smin(d,cone(v(m.x,m.y*1.2f,m.z),v(26,5.4f,14.5f),v(-17,4.0f,14.5f),4.2f,2.5f),2.5f);d=smin(d,cone(m,v(-4,3.2f,16),v(-13,3.0f,19),2.2f,1.4f),1.2f);
 // short arms
 d=smin(d,cone(m,v(-19,101,9),v(-20,85,14),5.4f,3.8f),4);d=smin(d,cone(m,v(-20,85,14),v(-35,74,11),3.6f,2.3f),1.6f);d=smin(d,ell(m,v(-37.6f,72,10.6f),v(3.4f,2.5f,2.4f)),1.2f);
 // tail: a third leg to lean on
 d=smin(d,branch(p,v(36,60,0),v(62,30,0),v(106,6.5f,0),12.5f,3.0f),8);
 if(FEM)d=smin(d,ell(p,v(-3,62,0),v(9,13,10)),5);
 // head
 V h=v(-41,134,0);d=smin(d,ell(p,h,v(11,8.6f,7.4f)),4);d=smin(d,cone(v(p.x,p.y,p.z*1.12f),v(-46,132,0),v(-61,125.5f,0),6.0f,3.7f),3);d=smin(d,ell(p,v(-52,126,0),v(8,3.4f,3.6f)),2);
 {V a=v(-35,140,4.6f),b=v(-31,161,10),e=sub(b,a);float L=len(e);e=mul(e,1/L);V q=sub(m,a);float t=dot(q,e),k=cl(t/L,0,1);V c=sub(q,mul(e,t));V f=norm(v(-.86f,-.1f,.48f));float dp=dot(c,f);V sd=sub(c,mul(f,dp));float w=5.0f*sinf(M_PI*cl(.14f+k*.80f,0,1))+.5f;float er=smax(hypotf(len(sd),fmaxf(fmaxf(-t,t-L),0)*1.5f)-w,fabsf(dp+.09f*dot(sd,sd)-.6f)-.8f,.6f);d=smin(d,er*.75f,1.0f);}
 if(!MESH)d-=.10f*(noise(v(p.x*2.6f,p.y*.9f,p.z*2.6f))-.5f);
 u(r,d,p.x<-62.6f&&p.y>124?NOSE:HIDE,0);u(r,len(sub(m,v(-45.6f,136.4f,6.2f)))-1.75f,EYE,0);
 for(int i=0;i<3;i++)u(r,cone(m,v(-39.5f,71.4f+(i-1),10+(i-1)*1.6f),v(-43,69.4f+(i-1),10+(i-1)*1.8f),.8f,.2f),HOOF,.3f);u(r,cone(m,v(-17,4,14.5f),v(-23,2.0f,14.5f),1.9f,.5f),HOOF,.4f);u(r,cone(m,v(-13,3,19),v(-17,1.8f,20),1.1f,.3f),HOOF,.3f);}
static void croc(V p,R*r){V m=p;m.z=fabsf(p.z);float x=p.x,c=0;
 // the tail curls a little to one side
 {float t=ss_(30,108,x);p.z-=9*t*t;m.z=fabsf(p.z);c=t;}
 float w=x<-38?mixf(12,15,ss(-52,-38,x)):x<28?mixf(15,18.5f,ss(-38,-8,x))-2.6f*ss(6,30,x):mixf(15.6f,1.6f,powf(cl((x-28)/80,0,1),.85f)),h=x<-38?9.5f:x<28?mixf(10,12.5f,ss(-38,-6,x)):mixf(11.6f,4.4f,cl((x-28)/80,0,1)),cy=x<28?16:mixf(16,6.4f,ss(28,104,x));
 V q=v(0,(p.y-cy)/h,p.z/w);float d=(hypotf(q.y,q.z)-1)*fminf(w,h)*.8f;if(q.y<0)d=smax(d,(-(p.y-cy)-h*.80f),3);d=smax(d,fmaxf(-52-x,x-107),4);
 // head: broad behind the eyes, long flat jaws with bumps for the teeth
 {float t=cl((-48-x)/60,0,1),hw=mixf(14.6f,6.8f,powf(ss_(.08f,.80f,t),.9f))+1.5f*expf(-powf((t-.93f)/.09f,2))+.55f*sinf(x*.95f)*ss(.2f,.4f,t),hh=mixf(8.0f,4.0f,ss_(.10f,.75f,t)),hy=mixf(15.5f,12.2f,t);float e=(hypotf((p.y-hy)/hh,p.z/hw)-1)*fminf(hw,hh)*.75f;e=smax(e,-108.5f-x,3);e=fmaxf(e,x+44);d=smin(d,e,5);d=fmaxf(d,-(fabsf(p.y-(hy-1.0f-.5f*sinf(x*.42f)))-.34f+30*(x>-61||p.z*p.z<hw*hw*.45f)));}
 d=smin(d,ell(m,v(-61.5f,22.2f,6.6f),v(5,3.2f,3.2f)),2);d=smin(d,ell(p,v(-105,16.2f,0),v(3.6f,1.9f,3.4f)),1.6f);
 // legs held out to the side
 for(int k=0;k<2;k++){float X=k?24:-30,g=k?1.25f:1;V a=v(X,14,13),b=v(X+(k?-5:4),12,27*(k?1.03f:1)),e=v(X+(k?5:-4),3.4f,30);d=smin(d,cone(m,a,b,6.4f*g,4.4f*g),4);d=smin(d,cone(m,b,e,4.2f*g,2.7f*g),2);for(int i=-1;i<2;i++)d=smin(d,cone(m,e,add(e,v(-6.6f*g,-1.9f,i*3.4f+2)),1.9f*g,.7f),1.2f);}
 // rows of bony plates down the back, a double crest that becomes one on the tail
 if(p.y>cy&&x>-46){float s=2*M_PI/5.2f,row=.5f+.5f*cosf(x*s),lane=.5f+.5f*cosf(p.z*2*M_PI/5.4f);float up=ss(.25f,.75f,q.y);d-=1.0f*row*lane*up*ss(-46,-38,x)*(1-.6f*c);float cr=x<62?fabsf(m.z-mixf(4.6f,1.8f,ss(26,62,x))):fabsf(p.z);float tooth=(x<20?0:mixf(1,5.4f,ss(20,52,x)))*(.5f+.5f*cosf(x*s))*ss(107,92,x);d=smin(d,fmaxf(cr-.75f,p.y-(cy+h+tooth-.6f))*.55f,.8f);}
 else if(p.y<=cy+2&&x>-46){d-=.16f*cosf(x*2*M_PI/4.2f);}
 d-=.22f*(noise(mul(p,.9f))-.5f);
 u(r,d,HIDE,0);u(r,len(sub(m,v(-62.6f,22.6f,8.0f)))-1.9f,EYE,0);}
// ---- the same animals plucked or skinned, for cutting up. OFFM: which cuts are gone. ONLYK: show just that cut.
static int BARE=0,OFFM=0,ONLYK=-1;static __thread int OFFMT=0; // OFFMT: ask for the whole surface, before any cut
static float strip(V m,V a,V b,float r0,float r1){return cone(m,a,b,r0,r1);}
static void bare(V p,R*r){V m=p;m.z=fabsf(p.z);float d,g[4]={1e9f,1e9f,1e9f,1e9f},bo=1e9f,fat=0;float w=.5f*(noise(mul(p,.35f))-.5f);
 if(BIRD&&VR!=EMU){ // on its back, breast towards you (-y), neck to the left
  float L=VR==DUCK?1:VR==GOOSE?1.10f:1.06f;V q=v(p.x/L,p.y,p.z),k=v(m.x/L,m.y,m.z);
  d=ell(q,v(2,0,0),v(38,19,20));d=smin(d,ell(k,v(-12,-9,8.5f),v(26,13.5f,11.5f)),3);
  d=smin(d,cone(q,v(-32,1,0),v(-47,3,0),6.5f,4.6f),4);d=smin(d,cone(q,v(34,-2,0),v(46,-3,0),7,2.6f),4);
  float th=cone(k,v(20,-4,14),v(9,-9,21.5f),8.6f,7),dr=cone(k,v(9,-9,21.5f),v(33,-12,19),6.8f,2.7f),lg=smin(th,dr,3);
  float wg=smin(cone(k,v(-25,-1,18),v(-7,2,26),5.4f,3.6f),cone(k,v(-7,2,26),v(-27,4,27.5f),3.4f,2.2f),1.5f);
  d=smin(d,lg,2.2f);d=smin(d,wg,2);
  float in=ell(q,v(-2,2,0),v(35,14.5f,15.5f));float br=ell(k,v(-12,-11,9.6f),v(28,17,13.2f));g[0]=smax(smax(br,-in,1),.9f-m.z,.6f);g[0]=smax(g[0],-(fminf(lg,wg)-.7f),.6f);g[1]=smax(lg-1.6f,-ell(q,v(2,2,0),v(36,16,15.5f)),1);
  bo=fmaxf(fmaxf(m.z-.55f,ell(v(q.x,q.y,0),v(-12,-9,0),v(25,14.5f,9))),-(-9-q.y)-8);if(!(OFFM&2))bo=fminf(bo,cone(k,v(33,-12,19),v(39,-12.6f,18.6f),1.9f,2.5f));
  if(OFFM&1){float a=q.x*.30f+q.y*.10f;bo=fminf(bo,fmaxf(in-.25f+.9f*fabsf(sinf(a*2.6f)),fmaxf(fabsf(q.x+6)-22,2.5f-m.z)));}
  if(OFFM&2)bo=fminf(bo,len(sub(k,v(20,-5,14.2f)))-2.1f);
  d-=.10f*(noise(mul(p,2.4f))-.5f);fat=1;
  if(ONLYK==1)bo=fminf(bo,len(sub(k,v(19,-4,12.4f)))-2.2f);if(ONLYK==0)bo=1e9f;
 }else if(VR==EMU){
  d=ell(p,v(8,92,0),v(33,15,13.5f));d=smin(d,cone(p,v(-18,98,0),v(-31,116,0),8,4.4f),6);d=smin(d,cone(p,v(34,94,0),v(45,90,0),8,3),4);
  float th=smin(ell(m,v(5,83,12.5f),v(19,17,9)),cone(m,v(14,86,11),v(-6,69,14),10,8),4),dr=cone(m,v(-7,68,14),v(13,43,12.5f),9.6f,3.0f);dr=smin(dr,ell(m,v(1,60,16),v(7,11,5)),3);
  float ft=ell(p,v(12,104,0),v(25,7.2f,11.5f));d=smin(d,th,2.2f);d=smin(d,dr,1.6f);d=smin(d,ft,1.2f);
  g[0]=smax(ft-1.4f,-ell(p,v(8,91,0),v(31,13.2f,12.4f)),.8f);float pl=dot(sub(m,v(-6,70.5f,14)),norm(v(.30f,.95f,0)));g[1]=fmaxf(dr-1.8f,pl);g[2]=smax(smax(th-1.8f,-ell(p,v(8,91,0),v(31,12.6f,8.6f)),1),-pl-.7f,.4f);
  bo=smin(cone(m,v(13,44,12.5f),v(15.5f,36,12.4f),2.0f,2.9f),cone(m,v(-7,68,13),v(12,44,12.4f),1.9f,1.9f),.5f);if(OFFM&2)bo=len(sub(m,v(-6,69.5f,13)))-3.0f;if(OFFM&4)bo=len(sub(m,v(8,88,9.4f)))-2.6f;
  bo=fminf(bo,fmaxf(cone(p,v(-18,98,0),v(-32.4f,118,0),1.7f,1.7f),-1e9f));fat=.35f;if(ft<.2f)fat=2;
 }else if(VR==ROO){
  d=ell(p,v(16,66,0),v(23,23,16));d=smin(d,cone(p,v(11,73,0),v(-17,105,0),16.5f,11.2f),8);d=smin(d,cone(p,v(-17,105,0),v(-28,120,0),8.4f,5.8f),5);
  float lg=smin(cone(m,v(21,69,12),v(4,43,16),15.2f,9),cone(m,v(4,43,16),v(29,20,14),7.6f,2.8f),3);float ar=smin(cone(m,v(-18,101,8.4f),v(-20,85,13),5.2f,3.6f),cone(m,v(-20,85,13),v(-31,77,11),3.2f,1.8f),1.5f);
  float tl=branch(p,v(36,60,0),v(62,30,0),v(102,8,0),11.4f,2.6f);d=smin(d,lg,3);d=smin(d,ar,2.4f);d=smin(d,tl,6);
  float tp=dot(sub(p,v(39,57,0)),norm(v(.70f,-.72f,0)));g[0]=fmaxf(tl-4,-tp);g[1]=strip(m,v(14,89.5f,4.6f),v(-13,114.6f,4),5.0f,4.0f);g[2]=smax(lg-2.2f,-ell(p,v(16,68,0),v(24,24,8)),1);g[2]=smax(g[2],-(tl-.6f),.6f);
  bo=cone(m,v(29,20,14),v(33,15,14),2.2f,3.0f);bo=fminf(bo,cone(p,v(30,66,0),v(43,53,0),2.3f,2.3f));bo=fminf(bo,cone(p,v(-17,105,0),v(-30,123,0),2,2));if(OFFM&4)bo=fminf(cone(p,v(30,66,0),v(43,53,0),2.3f,2.3f),len(sub(m,v(18,72,7.6f)))-3.1f);if(ONLYK==1)bo=1e9f;fat=.18f;
 }else{
  float x=p.x;float W=x<28?mixf(12.5f,16,ss(-46,-8,x))-2.4f*ss(8,30,x):mixf(13.6f,1.4f,powf(cl((x-28)/80,0,1),.85f)),H=x<28?mixf(9,11,ss(-40,-6,x)):mixf(10.4f,3.6f,cl((x-28)/80,0,1)),cy=x<28?16:mixf(16,6.4f,ss(28,104,x));
  d=(hypotf((p.y-cy)/H,p.z/W)-1)*fminf(W,H)*.8f;d=smax(d,fmaxf(-50-x,x-106),3);d-=.55f*expf(-m.z*m.z*.6f)*-1.6f*(p.y>cy);
  {float s=.28f*cosf(x*2*M_PI/6.5f)*(x>28);d-=s*.5f;}
  float lg=1e9f;for(int k=0;k<2;k++){float X=k?24:-30,G=k?1.2f:1;V a=v(X,14,11),b=v(X+(k?-5:4),12,25),e=v(X+(k?5:-4),5,29.5f);lg=fminf(lg,smin(cone(m,a,b,6*G,4.6f*G),cone(m,b,e,4*G,2.0f*G),1.5f));}
  d=smin(d,lg,3);g[0]=32-x;g[1]=smax(strip(m,v(28,24.2f,5.4f),v(-42,22.4f,5),4.8f,4.4f),x-31.5f,.4f);g[2]=smax(lg-1.6f,12.6f-m.z,.6f);
  bo=fmaxf(cone(p,v(-56,16,0),v(60,14,0),2.0f,1.8f),x-32.4f);if(OFFM&4)for(int k=0;k<2;k++)bo=fminf(bo,len(sub(m,v(k?24:-30,14,12.4f)))-2.0f);if(ONLYK==0)bo=fminf(bo,cone(p,v(30,14,0),v(96,7,0),2.0f,.7f));if(ONLYK==1)bo=1e9f;fat=.30f;}
 // the fresh face of a cut is red meat, with a rim of fat or skin
 if(OFFMT){r->d=d;return;}
 float full=d,cut=-1e9f;if(ONLYK>=0){cut=g[ONLYK]+w*.3f;d=fmaxf(d,cut);}else for(int i=0;i<4;i++)if(OFFM>>i&1){float c=-g[i]+w*.3f;if(c>cut)cut=c;d=fmaxf(d,c);}
 int id=TOPSIDE;if(fat>=1&&full>-.55f)id=FAT;if(fat==2&&full>-6)id=FAT;
 u(r,d+(id==TOPSIDE?.07f*(noise(v(p.x*.5f,p.y*2.2f,p.z*2.2f))-.5f):0),id,0);if(ONLYK>=0)bo=fmaxf(bo,g[ONLYK]-2.4f);u(r,bo,BONE,.25f);}
// A cow is a box, not a barrel on a deer: flat back, square hips, level belly. Set on the real animal, so only the hide changes and the meat under it stays put.
static float cowhide(float d){V q=RAW;q.z=sqrtf(q.z*q.z+.3f);
 d=smin(d,cone(q,v(-40,101.6f,2.6f),v(34,103.0f,5.4f),6.8f,7.6f),8); // level from the shoulder to the hips
 d=smin(d,cone(q,v(30,103.0f,5.6f),v(52,102.4f,3.6f),7.2f,5.6f),7); // rump, level to the tail
 d=smin(d,ell(q,v(29,102.0f,13.4f),v(6.0f,3.2f,3.6f)),6); // hip bones
 d=smin(d,cone(q,v(50,99,0),v(55,95,0),8.0f,6.0f),7); // the tail lies in a broad, flat rump
 d=smin(d,ell(q,v(6,82,8),v(34,19,13.5f)),9); // ribs and flank filled out, so the thigh does not stand off like a ball
 d=smin(d,ell(q,v(6,60.5f,0),v(42,9.5f,12)),9); // level belly
 d=smin(d,cone(q,v(22,72,10),v(34,63,8.6f),8.0f,6.4f),8); // skin fold in front of the thigh
 return d;}
// Rabbit, hare and possum, drawn about a metre long. Nose towards -x, feet on y=0.
static float flap(V m,V e0,V e1,V nn,float w,float th){V ax=norm(sub(e1,e0)),q=sub(m,e0);float t=dot(q,ax),L=len(sub(e1,e0)),k=cl(t/L,0,1);V o=sub(q,mul(ax,t)),sd=norm(v(ax.y*nn.z-ax.z*nn.y,ax.z*nn.x-ax.x*nn.z,ax.x*nn.y-ax.y*nn.x));nn=v(sd.y*ax.z-sd.z*ax.y,sd.z*ax.x-sd.x*ax.z,sd.x*ax.y-sd.y*ax.x);float wd=w*(.40f+.60f*sinf(M_PI*powf(k,.80f)*.90f+.12f));float e=(hypotf(dot(o,sd)/wd,dot(o,nn)/th)-1)*th;e=smax(e,fmaxf(-t-1.5f,t-L),1.2f);return smax(e,-(hypotf(dot(o,sd)/(wd*.70f),(dot(o,nn)-th*1.05f)/(th*.95f))-1)*th*.95f,.4f);}
static V lowp(V p){if(VR==HARE_){p.y=p.y>24?p.y-10:p.y*14/24.f;p.z/=.88f;}return p;}
static void low(V p,R*r){p=lowp(p);V m=p;m.z=fabsf(p.z);float d;
 if(VR!=POSSUM){int H=VR==HARE_;
  d=ell(p,v(15,29,0),v(30,23.5f,17));d=smin(d,ell(p,v(-13,29,0),v(22,16.5f,12.5f)),9);
  d=smin(d,ell(m,v(20,19,12.5f),v(17,16,8.5f)),3.5f);d=smin(d,cone(m,v(33,5.0f,13.5f),v(4,3.6f,14.6f),4.6f,3.5f),3);
  d=smin(d,cone(m,v(-20,20,6.4f),v(-27,4,7),5.4f,3.1f),4);d=smin(d,ell(m,v(-30,3.0f,7),v(5,2.8f,3.2f)),2);
  d=smin(d,cone(p,v(-18,35,0),v(-35,49,0),12.5f,8.4f),7);
  d=smin(d,ell(p,v(-41,54,0),v(12.5f,10.2f,8.8f)),4);d=smin(d,ell(p,v(-52,50.4f,0),v(7.2f,6.4f,5.6f)),4);d=smin(d,ell(m,v(-45,49.5f,4.4f),v(6.5f,5.2f,3.8f)),3);
  d=smin(d,H?flap(m,v(-35,61,3.8f),v(-19,101,10),norm(v(-.62f,.18f,.70f)),6.0f,2.1f):flap(m,v(-35,61,3.8f),v(-22,90,9),norm(v(-.62f,.18f,.70f)),6.4f,2.1f),1.6f);
  d=smin(d,ell(p,v(46,31,0),v(6.5f,7.5f,5.4f)),2);d+=.45f*expf(-powf(hypotf(m.x+46.4f,(m.y-56.6f)*1.2f)/3.4f,4))*(m.z>5);
  d-=.55f*(noise(mul(p,.45f))-.5f);u(r,d,HIDE,0);u(r,len(sub(m,v(-46.2f,56.4f,6.6f)))-2.65f,EYE,0);u(r,ell(p,v(-58.6f,52.0f,0),v(1.6f,1.5f,2.0f)),NOSE,.4f);return;}
 d=ell(p,v(10,35,0),v(30,18,15.5f));d=smin(d,ell(p,v(-15,33,0),v(17,14.5f,12.6f)),8);
 d=smin(d,ell(m,v(23,27,10.5f),v(13.5f,14,7.5f)),4);d=smin(d,cone(m,v(27,19,12.5f),v(27,5.5f,13.5f),5.6f,3.4f),3);d=smin(d,cone(m,v(28,3.4f,13.5f),v(17,2.8f,14.5f),3.2f,2.6f),2);
 d=smin(d,cone(m,v(-20,26,8.5f),v(-23,5,10.5f),5.8f,3.3f),4);d=smin(d,cone(m,v(-22,3.2f,10.5f),v(-31,2.6f,11.4f),3.1f,2.3f),2);
 d=smin(d,cone(p,v(-20,37,0),v(-35,43,0),12,9),6);d=smin(d,ell(p,v(-41,44,0),v(12,9.6f,9.4f)),4);d=smin(d,cone(p,v(-46,42.4f,0),v(-57.4f,38.6f,0),6.4f,3.0f),4);
 d=smin(d,flap(m,v(-35,50.5f,5.6f),v(-31,68,12),norm(v(-.72f,.10f,.60f)),6.0f,1.9f),1.4f);
 {float tl=branch(p,v(36,38,0),v(66,44,2),v(94,10,6),7.4f,5.6f);d=smin(d,tl,4);}
 d-=.8f*(noise(mul(p,.40f))-.5f)+.35f*(noise(mul(p,1.1f))-.5f);u(r,d,HIDE,0);u(r,len(sub(m,v(-47.0f,45.6f,6.6f)))-2.35f,EYE,0);u(r,ell(p,v(-59.8f,38.6f,0),v(1.8f,1.7f,2.3f)),NOSE,.4f);}
static void hide(V p,R*r){if(LOW){low(p,r);return;}if(BARE){bare(p,r);return;}if(VR==ELEPHANT){elephant(p,r);return;}if(BIRD){bird(p,r);return;}if(VR==ROO){roo(p,r);return;}if(VR==CROC){croc(p,r);return;}V m=p;m.z=fabsf(p.z);float d=torso(p)-1.6f;
 {float f=flesh(p)-1.0f+4*ss(50,41,p.y);d=smin(d,f,2);}
 if(SP&&!GOATY)d=smin(d,neckmass(),5);
 if(SP==TAHR&&!FEM){d=smin(d,ell(p,v(-39,77,0),v(18,25,17)),12);d=smin(d,ell(p,v(-52,94,0),v(12,17,10.5f)),7);} // the mane hangs over the chest
 if(VR==MOOSE){d=smin(d,ell(p,v(-34,97,0),v(17,9,6)),8);d=smin(d,cone(p,v(-72,103,0),v(-71,91,0),2.0f,1.0f),2.5f);}
 if(VR==BISON){d=smin(d,ell(p,v(-29,101,0),v(22,13,9)),9);d=smin(d,ell(p,v(-52,92,0),v(15,17,12)),7);d=smin(d,cone(p,v(-80,103,0),v(-78,88,0),4.4f,1.2f),3);d=smin(d,ell(p,v(-68,124,0),v(6,5,6.5f)),3);d=smin(d,cone(m,v(-37,50,8.4f),v(-37,34,8),5.6f,3.6f),3);}
 if(VR==WILDE){d=smin(d,ell(p,v(-33,98,0),v(15,8,5.5f)),8);float w=.7f*sinf(p.x*2.1f+p.y*1.3f);for(int i=0;i<4;i++)d=smin(d,cone(p,v(-74+i*5.5f,103-i*3.5f,0),v(-72+i*5.5f,93-i*4+w,0),1.6f,.5f),2.2f);}
 if(VR==ZEBRA||VR==WILDE||VR==GIRAFFE){V a=v(-38,103.5f,0),b=v(-66,126.5f,0),e=sub(b,a),q=sub(p,a);float L=len(e);e=mul(e,1/L);float t=cl(dot(q,e),0,L),k=t/L;V up=v(e.y,-e.x,0);if(up.y<0)up=mul(up,-1);float h=dot(q,up);float top=(VR==ZEBRA?3.6f:2.4f)*sinf(M_PI*cl(.08f+k*.86f,0,1))+.35f*noise(v(dot(q,e)*1.6f,3,3));float w=fmaxf(fabsf(h+4)-4-top,fmaxf(fabsf(p.z)-.75f,fabsf(dot(q,e)-L*.5f)-L*.5f));d=smin(d,w*.7f,.8f);}
 if(BEAR){d=smin(d,ell(p,v(8,80,0),v(46,19,15)),8);d=smin(d,cone(m,v(36,82,7),v(42,58,8.4f),13,8),8);d=smin(d,cone(m,v(-36,80,8),v(-35,54,8.6f),10.5f,6.4f),7);d=smin(d,cone(p,v(-40,90,0),v(-62,104,0),14.5f,9),8);}
 if(SP==CATTLE&&VR==0){d=smin(d,ell(p,v(-54,84,0),v(12,16,2.6f)),6);d=cowhide(d);}
 if(SP==PIG&&!VR){d=smin(d,ell(p,v(4,72,0),v(40,18,13)),8);d=smin(d,ell(m,v(-50,97,1.6f),v(17,14,8.6f)),10);}
 if(MAL&&SP==CATTLE&&!VR)d=smin(d,ell(p,v(-46,101,0),v(19,8,8.5f)),12);if(MAL&&SP==PIG&&!VR)d=smin(d,ell(p,v(-34,96,0),v(17,8,9)),9);
 if(FEM&&!VR&&(SP==CATTLE||SP==GOAT)){V a=m;d=smin(d,ell(p,v(33,56,0),v(8,7,7)),3);d=smin(d,cone(a,v(30,51,3),v(30,46.5f,3.6f),1.1f,.7f),1);d=smin(d,cone(a,v(36,51,3),v(36,46.5f,3.6f),1.1f,.7f),1);}
 {V n=p;n.z*=1.2f;d=smin(d,cone(n,v(-42,87,0),v(-66.5f,113.6f,0),FEM?14.f:16.4f,FEM?7.f:9.2f),9);d=smin(d,cone(m,v(-50,79,1),v(-68.5f,107,1),7.4f,5.0f),5);}
 // brisket, flank fold and the dip in front of the thigh
 d=smin(d,ell(p,v(-46,71,0),v(9,8,7.5f)),6);d=smin(d,cone(m,v(27,70,9.5f),v(33,60,9),2.2f,3),6);
 d=smin(d,shins(m),2.6f);
 d=smin(d,headF(p),OWNHEAD?(SP==PIG?10:7):SP==PIG?5:3.2f);
 {float wo=woolly(p);if(wo>0)d-=wo*(1.7f+.9f*(noise(mul(p,.55f))-.3f)+.55f*(noise(mul(p,1.5f))-.5f));}
 if(VR==BISON||BEAR){float w=BEAR?1:ss(-6,-20,p.x)*ss(34,44,p.y);d-=w*(.6f+(BEAR?.45f:2.0f)*(noise(v(p.x*.55f,p.y*.30f,p.z*.55f))-.35f)+(BEAR?.3f:.7f)*(noise(v(p.x*1.5f,p.y*.7f,p.z*1.5f))-.5f))*(BEAR?ss(-74,-60,p.x-(p.y-110)*.2f):ss(-90,-84,p.x))*ss(BEAR?8:34,BEAR?16:44,p.y);}
 d=smin(d,OWNHEAD?ownear(p):ear(m),.9f);if(SP==GOAT&&!FEM)d=smin(d,cone(p,v(-84.6f,102.6f,0),v(-83.4f,90,0),1.5f,.25f),1);
 if(S.org.x>0&&S.limb&TAILUP){float g=cone(p,v(54,88,0),v(57+S.org.x,88+S.org.y,0),1.7f,2.1f+.25f*sinf(p.x*2));u(r,g,GUT,0);}
 {float tl;V p2=p;if(SPLAY)p=UNS;if(S.limb&TAILUP)tl=SP==CATTLE?branch(p,v(57,97,0),v(63,112,0),v(66,130,2),2.4f,1.1f):SP==PIG?cone(p,v(57,96,0),v(63,106,1),1.5f,.7f):cone(p,v(57,96,0),v(66,109,0),2.7f,1.7f);
  else if(BEAR)tl=cone(p,v(55,92,0),v(60,88,0),3.0f,1.8f);
  else if(VR==ZEBRA||VR==WILDE||VR==GIRAFFE){tl=branch(p,v(56,98,0),v(62.5f,93,0),v(60.8f,72,0),2.0f,1.0f);tl=smin(tl,cone(p,v(61,74,0),v(60.4f,48,0),VR==WILDE?3.0f:1.7f,1.2f+.4f*sinf(p.z*4)),1.6f);}
  else if(SP==CATTLE){tl=branch(p,v(56,98,0),v(62,92,0),v(60.6f,62,0),2.3f,.95f);tl=smin(tl,ell(p,v(60.6f,55,0),v(1.8f,8.5f,1.8f)),1.5f);}
  else if(SP==PIG){float a=(p.x-57)*1.9f;tl=(len(v(0,p.y-(93+1.6f*sinf(a)),p.z-1.6f*cosf(a)))-.75f)*.5f;tl=fmaxf(tl,fmaxf(55-p.x,p.x-62.5f));}
  else tl=GOATY?cone(p,v(56,97,0),v(62,101,0),2.0f,.8f):cone(p,v(56,95,0),v(61.5f,84,0),2.5f,SP==SHEEP?1.6f:.7f);
  p=p2;d=smin(d,tl,SP==PIG?.8f:2.5f);}
 if(SP){V q=RAW;if(SP==CATTLE&&(!VR||VR==BUFFALO)){float L=((q.x+58)*12+(q.y-74)*18)/21.6f,R0=fmaxf(fmaxf(L,-(q.x+73)),q.x+56);d=-smin(-d,R0,3.5f);V jm=q;jm.z=fabsf(q.z);if(VR)d=smin(d,cone(jm,v(-67,92,3.2f),v(-85.5f,79.5f,1.4f),4.6f,3.3f),4);}
  
  d-=(SP==CATTLE?1.5f:SP==PIG?1.6f:SP==SHEEP?.55f:.25f)*ss_(60,46,q.y)*ss_(4,11,q.y);}
 float open=1e9;if(S.open){V q=SPLAY?UNS:p;open=ell(q,v(12,58,0),v(30,16,8.5f));float hollow=torso(p)+1.2f;d=fmaxf(d,-smin(open,fmaxf(hollow,p.y-93),.01f));}
 if(S.skinx<900){float e=S.skinx+2.2f*sinf(p.y*.23f)+1.5f*sinf(p.z*.4f+1);if(S.skinx>-45&&p.x<-12)e=fmaxf(e,-46+22*ss(63,54,p.y));float q0=d;d=fmaxf(d,p.x-e);if(p.x>30&&p.y<36&&S.skinx>20)d=S.skinx>54?q0:fmaxf(q0,3);}
 if(!MESH&&(!S.open||p.y>60))d-=.12f*(noise(v(p.x*.8f,p.y*2.6f,p.z*2.6f))-.5f);
 V hq=headW(p);int id=HIDE;if(p.y<67&&p.x>-30&&p.x<30&&m.z<11)id=BELLYFUR;if(p.x>50&&p.y>70&&p.z*p.z<90)id=BELLYFUR;
 if(S.open&&open<1.6f)id=FAT;if(S.open&&torso(p)<-.2f)id=CAVITY;if(S.skinx<900&&p.x>S.skinx-1.6f&&!(p.y<60&&p.x<-22))id=FAT;
 if(OWNHEAD){V h=hsp(p);if(SP==PIG?h.x>20.6f&&hypotf(h.y+3.9f,h.z*.93f)<4.3f:h.x>24.0f+.5f*noise(mul(p,2))+.35f*fmaxf(0,h.y+.5f)&&h.y>-4.1f)id=NOSE;}
 else if(SP==PIG&&!VR?dot(sub(hq,v(-93,106.4f,0)),v(-.866f,-.5f,0))>-.35f&&hypotf((hq.x+93)*-.5f+(hq.y-106.4f)*.866f,hq.z)<3.4f:hq.x<(BEAR?-91.0f:VR==MOOSE?-94.5f:VR==ZEBRA?-99:SP==CATTLE?-89.8f:SP==SHEEP||GOATY?-92.1f:-91.2f)+.35f*noise(mul(p,3))-.12f*hq.z*hq.z*.35f&&hq.y>104.4f&&hq.y<109.2f)id=NOSE;
 u(r,d,id,0);
 if(OWNHEAD){V h=hsp(p);h.z=fabsf(h.z);V e=eyeAt();float R0=SP==PIG?1.34f:1.9f;float out=MESH&&!FILMING?(SP==PIG?.62f:.45f):0; // 3D version: a smooth ball standing just proud of the skin
  u(r,len(sub(h,v(e.x+R0*.10f,e.y,e.z-R0*.45f+out)))-R0,EYE,0);}
 else{V e=hq;e.z=fabsf(e.z);u(r,len(v((e.x+77.1f)*.93f,(e.y-118.05f)*1.05f,(e.z-3.95f)*(SP||VR?SX->hw:1)))-1.62f,EYE,0);}if(!SP)u(r,antler(m),ANTLER,0);else if(GOATY||(VR&&!BEAR)||(MAL&&SP!=PIG))u(r,horns(m),ANTLER,0);if(MAL&&SP==PIG&&!VR){V e=hq;e.z=fabsf(e.z);u(r,branch(e,v(-86,107.2f,2.6f),v(-88.6f,107.6f,4.6f),v(-86.4f,112.4f,4.9f),1.0f,.15f),ANTLER,0);}
 if(S.skinx<900&&p.x>S.skinx+3&&!(S.skinx>54&&p.y<12))return;
 u(r,hoof(m,-39.6f),HOOF,.3f);if(!(S.skinx>20&&S.skinx<=54))u(r,hoof(m,44.6f),HOOF,.3f);}
// How strongly each muscle claims a point. The nearest claim wins, so neighbours always touch.
static void claims(V p,float*c){V m=p;m.z=fabsf(p.z);for(int i=0;i<13;i++)c[i]=1e9f;
 float last=p.x-(8-(p.y-80)*.28f),t=torso(p);
 {float sh=fmaxf(t,-(t+3.4f));sh=fmaxf(sh-1.5f,-1.5f);c[RIBS]=fmaxf(fmaxf(sh,last),-(p.x+49))+1.2f;c[FLANK]=fmaxf(fmaxf(sh,-last),p.x-37)+1.2f;float hi=9*ss(91,96.5f,p.y);c[RIBS]+=hi;c[FLANK]+=hi;}
 {float d=cone(m,v(-30,99,4.1f),v(6,99.5f,4.7f),3.6f,4.3f);c[BACKSTRAP]=smin(d,cone(m,v(6,99.5f,4.7f),v(34,99,5),4.3f,4.2f),2);}
 {V n=p;n.z*=1.3f;float d=cone(n,v(-45,86,0),v(-62,108,0),12.5f,8.2f);d=smin(d,cone(m,v(-33,100,2),v(-60,115,1.6f),3.8f,4),3);d=smin(d,cone(m,v(-48,72,3),v(-65,104,4),4.2f,3),2);c[NECK]=d+3.2f*cl(-.2f-t,0,4)*ss(-50,-46,p.x)*ss(97,93,p.y);}
 {float a=cone(m,v(-33,96,9),v(-45,73,13),4.2f,4.6f),b=cone(m,v(-25,92,10.6f),v(-41,72,14),4.4f,4.4f),q=cone(m,v(-22,85,11),v(-31,60,12),5.6f,4.2f),e=cone(m,v(-46.5f,72,12.6f),v(-36,58,11),5.2f,4),f=cone(m,v(-30,77,13.4f),v(-33.5f,60,12.4f),5,3.2f);
  float d=smin(a,b,2.6f);d=smin(d,q,3);d=smin(d,e,3);d=smin(d,f,2.6f);c[SHOULDER]=d+3.2f*cl(.9f-t,0,4);}
 {float d=cone(m,v(-35.5f,56,10),v(-36.6f,38,8.3f),4.2f,2);c[FSHANK]=smin(d,cone(m,v(-31.8f,56,10),v(-34.6f,37,8),3.6f,1.8f),.7f);}
 {float d=ell(m,v(37,94,8),v(13.5f,8.5f,6.6f));c[RUMP]=smin(d,cone(m,v(28,95,8.6f),v(45,86,10.5f),4,5),1.5f)+9*ss(33,23,p.x+(p.y-94)*.25f);}
 {float d=cone(m,v(52,89,6.4f),v(47,66,9.6f),7,5.6f);d=smin(d,cone(m,v(47,81,10.4f),v(38.5f,61,11.8f),6.8f,4.2f),1.4f);c[SILVER]=smin(d,cone(m,v(56,84,5),v(48,58,7.6f),3.8f,2.4f),.7f);}
 {float d=cone(m,v(36,85,9.6f),v(31.5f,65,10.4f),8,5.2f);c[KNUCKLE]=smin(d,cone(m,v(40,84,11),v(34,64,12),5,3.4f),1);}
 {float d=cone(m,v(47,80,5),v(39,64,6),8.6f,5.6f);c[TOPSIDE]=smin(d,cone(m,v(39,82,4),v(35,64,6),4.2f,3),.8f);}
 {float d=cone(m,v(40.5f,59.5f,9),v(51,48,8),4.6f,1.8f);c[HSHANK]=smin(d,cone(m,v(35.5f,58,10),v(49,45,8.6f),3.4f,1.7f),.7f);}}
static __thread int BUND;static __thread float BGAP; // which bundle inside the muscle, and how far to the next
// Bundles: each muscle is really several long bellies. These lines are the shallow grooves between them.
static float bundles(int id,V p){V m=p;m.z=fabsf(p.z);float a=1e9f,b=1e9f;int w=0;
 #define BB(k,A,B) {float d=cone(m,A,B,0,0);if(d<a){b=a;a=d;w=k;}else if(d<b)b=d;}
 switch(id){
 case SHOULDER:BB(0,v(-31,97,8),v(-45,72,13)) BB(1,v(-25,95,9),v(-40,72,14)) BB(2,v(-18,88,11),v(-32,62,12)) BB(3,v(-26,78,14),v(-31,60,13)) BB(4,v(-50,76,11),v(-40,60,12)) BB(5,v(-44,68,14),v(-36,60,13)) break;
 case NECK:BB(0,v(-30,103,3),v(-62,117,4)) BB(1,v(-36,96,8),v(-63,111,7)) BB(2,v(-44,86,10),v(-65,106,6)) BB(3,v(-50,74,5),v(-66,101,3)) break;
 case SILVER:BB(0,v(47,88,11),v(37,61,12)) BB(1,v(54,88,8),v(46,60,10)) BB(2,v(58,84,3),v(49,57,7)) break;
 case KNUCKLE:BB(0,v(34,90,13),v(31,63,13)) BB(1,v(27,86,9),v(29,64,9)) break;
 case TOPSIDE:BB(0,v(54,84,2),v(42,60,4)) BB(1,v(44,82,0),v(36,62,4)) BB(2,v(36,82,3),v(32,64,6)) break;
 case RUMP:BB(0,v(27,98,9),v(42,88,12)) BB(1,v(40,100,5),v(52,92,8)) break;
 case FSHANK:BB(0,v(-38.5f,56,11),v(-37.5f,34,8.6f)) BB(1,v(-35,56,13.4f),v(-36,34,9.8f)) BB(2,v(-31.5f,56,10),v(-34.4f,34,8)) break;
 case HSHANK:BB(0,v(35,57,11),v(49,43,8.4f)) BB(1,v(40,60,13),v(51,45,9.6f)) BB(2,v(45,60,9),v(55,49,8)) break;
 default:return 9;}
 BUND=w;return b-a;}
// Position on the cut end of the neck: x = towards the back of the neck, y = depth into the neck, z = side.
static V neckend(V p){V q=sub(p,v(-63,111,0));V a=norm(v(-22,24,0)),e=norm(v(24,22,0));return v(dot(q,e),-dot(q,a),p.z);}
static void muscles(V p,R*r){V m=p;m.z=fabsf(p.z);V p0=p;p=add(p,v(.5f*(noise(mul(p,.23f))-.5f),.9f*(noise(mul(add(p,v(9,3,4)),.2f))-.5f),.9f*(noise(mul(add(p,v(2,8,1)),.21f))-.5f)));m=p;m.z=fabsf(p.z);
 float E=flesh(p);if(!OFF(TENDER))u(r,cone(m,v(10,92.2f,3.2f),v(40,91,4.4f),1.1f,2.3f),TENDER,.4f);
 if(E>4&&r->d>4){u(r,E,NECK,0);r->r2=r->r1+9;return;} // far away: the shared surface is near enough
 float c[13];claims(p,c);int a=NECK;for(int i=2;i<13;i++)if(c[i]<c[a])a=i;float t=torso(p),near=99;
 for(int i=1;i<13;i++){if(i==TENDER||OFF(i)||c[i]>1e8f)continue;float o=1e9f,on=1e9f,of=1e9f;for(int k=1;k<13;k++)if(k!=i){if(c[k]<o)o=c[k];if(OFF(k)){if(c[k]<of)of=c[k];}else if(c[k]<on)on=c[k];}int trunk=i==RIBS||i==FLANK;float rn=trunk?.5f:2.4f;
  float cell=(c[i]-o)*.5f,gap=fabsf(c[i]-o);float dent=0;if(E>-2&&E<2){dent=.50f*expf(-gap*gap*.45f);float bg=bundles(i,p);dent+=.30f*expf(-bg*bg*.35f)-.12f;if(i==BACKSTRAP)dent+=.75f*expf(-m.z*m.z*3.5f)*(.8f+.2f*cosf(p.x*1.5f));}float d=fmaxf(smax(E+dent,(c[i]-of)*.5f,rn),(c[i]-on)*.5f-.06f);(void)cell;if(!trunk)d=smax(d,c[i]-(i==TOPSIDE?6.5f:7.5f),2);
  if(trunk){d=fmaxf(d,-(t+3.4f));d=fmaxf(d,p.y-(i==RIBS?100:99));if(i==RIBS&&E>-2){float rb=(p.x+(p.y-80)*.28f+42)*2*M_PI/4.1f;d=fmaxf(d,E+dent+.16f-.16f*cosf(rb)*ss(98,88,p.y)*ss(56,64,p.y));}}
  else d=smax(d,i==TOPSIDE||i==KNUCKLE||i==SILVER||i==HSHANK?-(t+.6f)-16*ss(31,41,p.x):-(t+(i==SHOULDER?.7f:2.2f)),i==SHOULDER?.6f:1.4f);
  if(i==NECK){V k=neckend(p0);float w=.22f*(noise(v(k.x*.9f,3,k.z*.9f))-.5f);d=fmaxf(d,-k.y+w);if(k.y<6){d=fmaxf(d,fminf(1.25f-hypotf(k.x+5.6f,k.z),5-k.y));d=fmaxf(d,fminf(.28f-hypotf(k.x+3.4f,(k.z-1.4f)*.45f),2-k.y));}}
  if(i==FSHANK)d=fmaxf(d,33-p.y);if(i==HSHANK)d=fmaxf(d,38.f-p.y);if(i==TOPSIDE)d=smax(d,-(m.z-.5f),1.2f);
  // shallow dents where two muscles meet, and shallower ones between the bundles of one muscle
  u(r,d*.85f,i,0);if(r->id==i)near=gap;}
 if(near<90)r->r2=r->r1+near;
 (void)p0;}
static void organs(V p,R*r){V m=p;m.z=fabsf(p.z);
 if(S.bones){float t=branch(p,v(-32,81,0),v(-48,84,0),v(-67.5f,106.5f,0),2.0f,1.8f);t+=.16f*sinf((p.x*.72f-p.y*.72f)*3.1f);u(r,t*.8f,FAT,.3f);u(r,branch(p,v(-14,86,0),v(-47,88.5f,0),v(-65,110,0),1.0f,1.0f),HEART,.2f);}
 if(SP==PIG){ // one small stomach and a great heap of coils
  {float d=ell(p,v(-7,79,-2),v(9,7.5f,8));d=smin(d,ell(p,v(0,75,4),v(7,5,5)),3);u(r,d+.3f*noise(mul(p,.5f)),RUMEN,.3f);}
  {float d=ell(p,v(16,73,0),v(21,14.5f,11.5f));V q=add(p,v(3*noise(mul(p,.16f)),3*noise(add(mul(p,.16f),v(5,2,8))),3*noise(add(mul(p,.16f),v(9,1,3)))));float a=sinf(q.x*.75f+2.2f*sinf(q.z*.42f)+1.4f*sinf(q.y*.35f)),b=sinf(q.y*.85f+1.8f*sinf(q.x*.31f));d-=1.1f*sqrtf(fabsf(a))*(.6f+.4f*fabsf(b))-.5f;u(r,d*.6f,GUT,.4f);}
  u(r,ell(p,v(-17,81,1),v(4,11,10.5f)),LIVER,.4f);u(r,ell(m,v(-30,85,5.6f),v(11,10,5.4f)),LUNG,.4f);u(r,ell(p,v(-31,69,0),v(5.4f,6.6f,5)),HEART,.3f);u(r,ell(m,v(17,91,4.2f),v(5,2.2f,2.2f)),KIDNEY,.2f);return;}
 {float d=ell(p,v(6,74,-2),v(20,14.5f,10));d=smin(d,ell(p,v(13,69,3),v(12,9,8)),3);d+=.5f*noise(mul(p,.5f));u(r,d,RUMEN,0);}
 {float c=1e9;for(int i=0;i<7;i++){float a=i*1.15f;c=fminf(c,cone(p,v(26+4.5f*cosf(a),77+7*sinf(a),-6+i*2),v(26+4.5f*cosf(a+1.15f),77+7*sinf(a+1.15f),-4+i*2),2,2));}u(r,c,GUT,.5f);}
 {float d=ell(p,v(-15,80,1),v(3.6f,12,10.5f));u(r,d,LIVER,.4f);}
 {float d=ell(m,v(-29,85,5.6f),v(12,11,5.6f));u(r,d,LUNG,.4f);} u(r,ell(p,v(-31,69,0),v(6,7.4f,5.4f)),HEART,.3f);
 u(r,ell(m,v(17,91,4.2f),v(4,2.4f,2)),KIDNEY,.2f);}
// small.c includes this file and draws its own animals: OWNF is the shape, OWNC the colour.
static void(*OWNF)(V,R*)=0;
static R map1(V p){if(OWNF){R r={1e9f,NONE,1e9f,1e9f};SRC=p;OWNF(p,&r);r.d*=.7f;return r;}if(VR)p=mul(p,1/SZ());if(SP||GRZ||BODY){RAW=p;p=warp(p);SRC=p;}if(POSED){p=pose(p);SRC=p;}UNS=p;if(SPLAY){p=splay(p);SRC=p;}R r={1e9f,NONE,1e9f,1e9f};
 if(S.muscle){muscles(p,&r);if(S.skinx<900)r.d=fmaxf(r.d,S.skinx-4-p.x);}
 if(S.bones){float b=bonesF(p,S.skin);if(S.muscle){b=fmaxf(b,dot(sub(p,v(-63,111,0)),norm(v(-22,24,0))));b=fmaxf(b,33-p.y);if(p.x>40)b=fmaxf(b,37.4f-p.y);
   int solo=S.limb&(FORE|HIND|NECKB);if(OFF(NECK)&&!solo)b=fmaxf(b,-(p.x+46));
   if(OFF(RIBS)&&p.x<30&&!solo&&!(S.limb&KEEP))b=fmaxf(b,29-p.x);if(!S.limb&&OFF(SILVER)&&OFF(KNUCKLE)&&p.x>28&&(fabsf(p.z)>6||p.y<76)&&p.y<91)b=1e9;}
  u(&r,b,BONE,S.muscle?.3f:0);}
 if(S.organs)organs(sub(SPLAY&&len(S.org)>0?UNS:p,S.org),&r); // lifted-out organs keep their own shape, whatever the legs do
 if(S.skin)hide(p,&r);
 if(S.near)r.d=fmaxf(r.d,p.z+.1f);
 if(S.half){r.d=fmaxf(r.d,.4f-p.z);r.d=fmaxf(r.d,20-p.x);}
 if(SP||VR)r.d*=SP==PIG?.50f:.70f;if(VR)r.d*=SZ();
 return r;}
// where the lifted piece came from: lets colour and fibres stay with the meat
static R map(V p){SRC=p;if(!S.mv)return map1(p);Scene k=S;S.off|=k.mv;S.mv=0;if(k.mvlimb&LOWER)S.limb|=UPPER;else{if(k.mvlimb&FORE)S.limb|=NOFORE;if(k.mvlimb&HIND)S.limb|=NOHIND;}R a=map1(p);S=k;V sa=SRC;
 V q=sub(sub(p,k.t),k.piv);float c=cosf(k.rot),n=sinf(k.rot);q=v(q.x*c+q.y*n,-q.x*n+q.y*c,q.z);c=cosf(k.rx);n=sinf(k.rx);q=add(v(q.x,q.y*c+q.z*n,-q.y*n+q.z*c),k.piv);
 float slope=1;if(k.bend!=0){float e=cl(dot(sub(q,k.piv),k.ba)/k.bl,0,1.1f);q=sub(q,mul(k.bd,k.bend*e*e));float g=1.5f*len(k.bd)*k.bend/k.bl;slope=1/sqrtf(1+g*g);}
 S.mv=0;S.off=~k.mv;S.limb=k.mvlimb;S.near=1;S.half=0;S.organs=0;SRC=q;R b=map1(q);S=k;b.d*=slope;if(b.d<a.d)return b;SRC=sa;return a;}
static V grad(V p){float e=.12f;return norm(v(map(v(p.x+e,p.y,p.z)).d-map(v(p.x-e,p.y,p.z)).d,map(v(p.x,p.y+e,p.z)).d-map(v(p.x,p.y-e,p.z)).d,map(v(p.x,p.y,p.z+e)).d-map(v(p.x,p.y,p.z-e)).d));}
static V fibre(int id,V p){switch(id){case NECK:return norm(v(-22,26,0));case SHOULDER:return norm(v(-10,-22,2));case FSHANK:return v(0,1,0);case BACKSTRAP:case TENDER:return norm(v(1,.02f,.05f));case RIBS:return norm(v(.8f,-.6f,0));case FLANK:return norm(v(.75f,.66f,0));case RUMP:return norm(v(.8f,-.6f,.1f));case SILVER:return norm(v(-.38f,-.92f,.1f));case KNUCKLE:return norm(v(-.22f,-.97f,0));case TOPSIDE:return norm(v(-.5f,-.86f,.1f));case HSHANK:return norm(v(.68f,-.73f,0));}return v(1,0,0);}
static V blood(V p,V c,float amt){float b=ss(.52f,.68f,fbm(v(p.x*.22f+5,p.y*.10f,p.z*.22f)));return mx(c,v(.20f,.012f,.014f),b*amt);}
static V coatV(V p,V h,float d1,float d2,float face,float leg){V k;float z=fabsf(p.z),low=ss(74,58,p.y);
 float neck=ss(-36,-50,p.x+(96-p.y)*.35f);
 if(VR==ELK){k=mx(v(.225f,.135f,.070f),v(.31f,.205f,.115f),ss(.38f,.68f,d1));k=mx(k,v(.085f,.050f,.031f),fmaxf(neck*.92f,fmaxf(.85f*leg,low*.45f)));k=mx(k,v(.62f,.52f,.36f),ss(44,50,p.x)*ss(74,82,p.y)*ss(11,8,z));k=mx(k,v(.17f,.105f,.065f),face*.6f);k=mx(k,v(.03f,.022f,.018f),ss(-88,-91,h.x)*.8f);}
 else if(VR==MOOSE){k=mx(v(.060f,.038f,.027f),v(.115f,.072f,.046f),ss(.38f,.70f,d1));k=mx(k,v(.17f,.115f,.075f),ss(88,100,p.y)*ss(-46,-30,p.x)*.55f);k=mx(k,v(.33f,.27f,.21f),ss(48,40,p.y));k=mx(k,v(.15f,.095f,.062f),ss(-82,-92,h.x)*.6f);}
 else if(VR==BISON){float f=ss(-2,-16,p.x+4*(d2-.5f));k=mx(v(.125f,.072f,.040f),v(.19f,.115f,.066f),ss(.38f,.68f,d1));k=mx(k,mx(v(.21f,.125f,.066f),v(.12f,.066f,.036f),ss(.4f,.66f,d2)),f);k=mx(k,v(.028f,.017f,.012f),fmaxf(face,ss(74,56,p.y)*f));k=mx(k,v(.045f,.028f,.02f),leg*.8f);}
 else if(VR==BUFFALO){k=mx(v(.028f,.024f,.022f),v(.060f,.050f,.043f),ss(.36f,.70f,d1));k=mx(k,v(.12f,.095f,.075f),ss(.56f,.75f,d2)*.35f*ss(90,60,p.y));}
 else if(VR==WILDE){k=mx(v(.17f,.15f,.135f),v(.24f,.215f,.19f),ss(.38f,.68f,d1));float st=ss(.35f,.75f,sinf(p.x*.62f+1.1f*sinf(p.y*.11f)+1.6f*(d1-.5f)))*ss(2,-10,p.x)*ss(62,74,p.y);k=mx(k,v(.045f,.038f,.034f),st*.75f);k=mx(k,v(.022f,.018f,.016f),fmaxf(face,ss(105,109,p.y-(-38-p.x)*.8f)*ss(-34,-40,p.x)));if(p.x>58)k=v(.02f,.016f,.014f);if(p.x<-50&&z<2.2f)k=mx(k,v(.02f,.016f,.014f),.9f);k=mx(k,v(.17f,.12f,.08f),leg*.6f);}
 else if(VR==ZEBRA){float a;V n=v(-.66f,.75f,0);float nk=ss(-34,-46,p.x+(100-p.y)*.25f),rp=ss(14,36,p.x+(92-p.y)*.10f),lg=ss(62,52,p.y);
  float wob=2.2f*(d1-.5f)+.5f*(d2-.5f);float body=p.x*.92f+(p.y-80)*.10f,nec=dot(sub(p,v(-40,90,0)),n)*.98f-36.8f,rmp=(p.y*.86f-(p.x)*.50f)*.80f,lgs=p.y*1.45f;
  a=sinf(body+wob);a=mixf(a,sinf(nec+wob),nk);a=mixf(a,sinf(rmp+wob*.7f),rp);a=mixf(a,sinf(lgs+wob*.5f),lg);if(face>.0f){float l=hypotf(h.x+77,(h.y-117)*1.0f);a=mixf(a,sinf((h.x*.5f+h.y*.86f)*2.1f+z*.9f+l*.05f),face);}
  float bl=ss(-.16f,.16f,a+.05f);bl*=1-ss(8,4,z)*ss(66,60,p.y)*(p.x>-30&&p.x<34);k=mx(mul(v(.66f,.60f,.51f),.86f+.26f*d2),v(.022f,.018f,.016f),bl);k=mx(k,v(.03f,.024f,.022f),fmaxf(ss(-87.5f,-90,h.x),ss(10,8,p.y)));if(p.x>58&&p.y<68)k=v(.025f,.02f,.018f);}
 else if(VR==ELEPHANT){k=mx(v(.155f,.135f,.118f),v(.215f,.185f,.155f),ss(.34f,.70f,d1));k=mul(k,.80f+.38f*d2);k=mx(k,v(.26f,.19f,.135f),ss(.5f,.72f,fbm(add(mul(p,.06f),v(3,1,8))))*.55f);if(p.y<5.4f&&p.x<(p.x<0?-37:36))k=mx(k,v(.33f,.28f,.22f),.5f*ss(.45f,.6f,d2));if(p.x>56&&p.y<54)k=v(.03f,.025f,.022f);return k;}
 else if(BIRD){const Bird*B0=BRD+VR-DUCK;V H=headAt(),q=sub(p,B0->bc);float t=ss(B0->n0.y+6,B0->n0.y+14,p.y-(p.x-B0->n0.x)*.35f)*ss(6,-6,p.x-B0->n0.x-4),wing=ss(.10f,.24f,(q.y+q.x*B0->tilt)/B0->br.y+.05f)*ss(-B0->br.x*.72f,-B0->br.x*.56f,q.x),bar=.5f+.5f*sinf(p.x*.82f+p.y*.30f+1.2f*noise(mul(p,.2f)));
   if(VR==DUCK&&!FEM){V grey=mx(v(.34f,.33f,.31f),v(.45f,.44f,.42f),.5f+.5f*sinf(p.x*2.6f+p.y*1.7f));k=grey;k=mx(k,v(.105f,.040f,.022f),ss(-16,-26,p.x+(p.y-60)*.12f));k=mx(k,v(.17f,.135f,.10f),wing);{float bl=ss(20,23,q.x)*ss(40,37,q.x)*ss(4,6,q.y)*ss(13,11,q.y)*(z>12);k=mx(k,v(.03f,.06f,.32f),bl);float wh=fmaxf(ss(17,19,q.x)*ss(22.5f,20.5f,q.x),ss(38,40,q.x)*ss(43,41,q.x))*ss(4,6,q.y)*ss(13,11,q.y)*(z>12);k=mx(k,v(.7f,.7f,.68f),wh);}k=mx(k,v(.02f,.02f,.022f),ss(38,46,p.x));k=mx(k,v(.66f,.65f,.62f),ss(58,62,p.x));float nk=(p.y-(p.x+40)*.5f);k=mx(k,v(.70f,.70f,.67f),ss(87,89.5f,nk)*(p.x<-20));k=mx(k,mx(v(.006f,.085f,.034f),v(.012f,.05f,.075f),d1),ss(91.5f,93.5f,nk)*(p.x<-20));return k;}
   if(VR==DUCK){float sp=noise(v(p.x*.55f,p.y*.9f,p.z*.9f));k=mx(v(.10f,.062f,.034f),v(.36f,.25f,.145f),ss(.36f,.62f,sp));k=mx(k,mx(v(.09f,.06f,.036f),v(.26f,.18f,.11f),bar),wing*.7f);float hd=ss(94,100,p.y-(p.x+40)*.5f)*(p.x<-20);k=mx(k,v(.33f,.24f,.15f),hd);k=mx(k,v(.06f,.04f,.026f),hd*fmaxf(ss(H.y+4,H.y+7,p.y),ss(2.2f,1.2f,fabsf(p.y-H.y-2))));return k;}
   if(VR==GOOSE){k=mx(v(.17f,.125f,.085f),v(.34f,.27f,.195f),bar);k=mx(k,v(.52f,.45f,.36f),ss(-12,-26,p.x)*(1-wing)*.8f);k=mx(k,v(.70f,.68f,.63f),ss(34,44,p.x)*ss(4,-4,q.y));k=mx(k,v(.022f,.020f,.019f),fmaxf(ss(54,60,p.x)*ss(-2,3,q.y),ss(95,99,p.y-(p.x+40)*.3f)*(p.x<-12)));V e=sub(p,add(H,v(1.5f,-1.8f,0)));float ch=ss(1.05f,.85f,hypotf((e.x-e.y*.35f)/3.8f,(e.y+1)/6.2f));k=mx(k,v(.78f,.76f,.72f),ch*(z>1.5f||p.y<H.y-3));return k;}
   if(VR==SWAN){k=mx(v(.026f,.024f,.025f),v(.075f,.068f,.066f),bar*wing*.8f+.25f*d1);k=mx(k,v(.72f,.70f,.67f),ss(B0->br.x*.62f,B0->br.x*.72f,q.x)*ss(4,7,q.y)*ss(17,14,q.y)*(z>5));return k;}
   {float st=noise(v(p.x*1.5f,p.y*.28f,p.z*1.5f));k=mx(v(.060f,.044f,.031f),v(.25f,.19f,.135f),ss(.30f,.68f,st));k=mul(k,.75f+.5f*ss(70,112,p.y)*(p.x>-24));float nk=ss(108,116,p.y);k=mx(k,mx(v(.16f,.20f,.25f),v(.05f,.045f,.04f),ss(.40f,.66f,noise(v(p.x*1.1f,p.y*.5f,p.z*1.1f)))),nk);k=mx(k,v(.030f,.026f,.024f),ss(H.y+.6f,H.y+3,p.y));return k;}}
 else if(VR==ROO){V a=FEM?v(.235f,.200f,.170f):v(.30f,.145f,.072f),b=FEM?v(.34f,.30f,.26f):v(.41f,.225f,.125f);k=mx(a,b,ss(.36f,.70f,d1));k=mul(k,.88f+.22f*d2);float be=ss(3,-6,(p.x-14)*.72f+(p.y-70)*.70f+4)*ss(13,7,z)*(p.y>40&&p.y<124);k=mx(k,v(.56f,.47f,.36f),be*.85f);k=mx(k,v(.50f,.42f,.33f),ss(127,123.5f,p.y)*(p.x<-46)*.8f);k=mx(k,v(.52f,.45f,.36f),ss(1.2f,.5f,fabsf(p.y-129.5f-(p.x+50)*.05f))*(p.x<-46&&p.x>-59)*.7f);k=mx(k,v(.055f,.038f,.030f),fmaxf(ss(80,74,p.y)*(p.x<-28&&p.y>40),fmaxf(ss(9,5,p.y)*(p.x<18)*.8f,ss(82,104,p.x)*.7f)));k=mx(k,v(.045f,.032f,.027f),ss(-59,-62.5f,p.x));return k;}
 else if(VR==CROC){float cy=p.x<28?16:mixf(16,6.4f,ss(28,104,p.x));float be=ss(1,-3,p.y-cy+4)*ss(18,14,z);float bd=ss(.50f,.64f,.5f+.32f*sinf(p.x*.36f)+.45f*(noise(mul(p,.16f))-.5f));k=mx(v(.175f,.160f,.095f),v(.060f,.054f,.036f),bd*.85f);k=mul(k,.72f+.55f*noise(mul(p,.85f)));{float s1=.5f+.5f*cosf(p.x*2*M_PI/5.2f),s2=.5f+.5f*cosf(p.z*2*M_PI/5.4f);k=mul(k,.70f+.42f*ss(.02f,.25f,s1*s2));}k=mx(k,v(.52f,.47f,.33f),be*.9f);if(p.x<-58){float hy=mixf(15.5f,12.2f,cl((-48-p.x)/60,0,1));float te=ss(1.6f,.9f,fabsf(p.y-hy+1))*ss(.15f,.55f,sinf(p.x*1.6f));k=mx(k,v(.72f,.68f,.55f),te*(z>2.2f));}return k;}
 else if(LOW){V q=lowp(p);float zz=fabsf(q.z);if(VR==POSSUM){k=mx(v(.15f,.135f,.12f),v(.30f,.275f,.245f),ss(.34f,.68f,d1));k=mx(k,v(.075f,.064f,.056f),ss(.5f,.72f,d2)*.45f);k=mx(k,v(.62f,.55f,.42f),ss(27,20,q.y+.35f*zz)*(q.x>-34&&q.x<30)*ss(12,8,zz));k=mx(k,v(.55f,.50f,.42f),ss(39,35.5f,q.y)*ss(-32,-38,q.x)*.8f);k=mx(k,v(.030f,.024f,.021f),ss(44,58,q.x));k=mx(k,v(.50f,.30f,.25f),ss(4.5f,3,q.y)*.6f);k=mx(k,v(.34f,.25f,.21f),(q.y>53&&q.x<-24)*.5f);k=mx(k,v(.09f,.07f,.06f),ss(6,3.4f,hypotf(q.x+50,(q.y-43.5f)*1.6f))*.7f);return k;}
  int H=VR==HARE_;k=mx(H?v(.20f,.120f,.060f):v(.165f,.125f,.085f),H?v(.38f,.245f,.130f):v(.325f,.250f,.170f),ss(.34f,.66f,d1));k=mx(k,v(.060f,.044f,.032f),ss(.5f,.72f,noise(mul(p,1.3f)))*.50f);k=mx(k,v(.42f,.25f,.13f),ss(-14,-24,q.x)*ss(30,40,q.y)*ss(52,44,q.y)*.55f);
  k=mx(k,v(.70f,.66f,.59f),ss(17,11,q.y+(zz>8?4:0))*(q.x>-24&&q.x<34)*ss(11,8,zz));k=mx(k,v(.74f,.71f,.66f),ss(42,45,q.x)*ss(37,33,q.y));if(H)k=mx(k,v(.03f,.025f,.022f),ss(43,46,q.x)*ss(33,36,q.y));k=mx(k,v(.60f,.54f,.46f),ss(49.5f,46,q.y)*ss(-38,-43,q.x)*.8f);
  {float l=hypotf(q.x+46.2f,(q.y-56.4f)*1.1f);k=mx(k,v(.55f,.47f,.36f),ss(5.4f,4.2f,l)*(zz>4)*.75f);k=mx(k,v(.03f,.022f,.018f),ss(3.3f,2.9f,l)*(zz>4));}
  if(q.y>63&&q.x<-12){float tip=H?96:86;k=mx(k,v(.022f,.018f,.016f),ss(tip-9,tip-4,q.y)*(H?1:.55f));k=mx(k,v(.42f,.27f,.21f),ss(.1f,-.4f,0)*.0f);}return k;}
 else if(VR==FALLOW||VR==SIKA){int F=VR==FALLOW;k=mx(F?v(.235f,.128f,.062f):v(.175f,.090f,.046f),F?v(.335f,.195f,.100f):v(.26f,.145f,.075f),ss(.38f,.68f,d1));k=mx(k,F?v(.68f,.62f,.52f):v(.34f,.27f,.20f),low*ss(12,7,z)*.9f+.45f*low*(F?1:0));k=mx(k,F?v(.50f,.38f,.25f):v(.15f,.09f,.055f),leg*.7f);if(!FEM&&!F)k=mx(k,v(.085f,.052f,.034f),neck*.6f);
  // rows of white spots down the back and sides, never on the neck or legs
  {float gx=p.x/7.4f,gy=(p.y-60)/7.0f;int j=floorf(gy);gx+=.5f*(j&1);int i=floorf(gx);float ox=.5f+1.25f*(noise(v(i*7.3f+.5f,j*3.1f+.5f,z>0?p.z>0?2.5f:8.5f:1))-.5f),oy=.5f+1.15f*(noise(v(i*2.9f+5,j*8.7f+.5f,p.z>0?4.5f:1.5f))-.5f);float e=hypotf((gx-i-ox)*7.4f,(gy-j-oy)*7.0f*.92f);float rs=.72f+.62f*noise(v(i*5.1f+.5f,j*4.3f+.5f,z>0?p.z>0?6.5f:3.5f:1));float sp=ss(1.95f*rs,1.25f*rs,e)*ss(-40,-32,p.x)*ss(52,46,p.x)*ss(66,71,p.y)*ss(3.0f,4.2f,z);k=mx(k,v(.74f,.68f,.57f),sp*(F?.95f:.70f));}
  if(F)k=mx(k,v(.70f,.63f,.52f),ss(1.5f,.7f,fabsf(p.y-67-.10f*(p.x-6)))*ss(-26,-18,p.x)*ss(34,26,p.x)*.75f);
  k=mx(k,v(.045f,.030f,.022f),ss(2.4f,1.0f,z)*ss(92,97,p.y)*(p.x>-34)*(p.x<56)*.85f);k=mx(k,v(.78f,.74f,.67f),ss(46,51,p.x)*ss(72,80,p.y)*ss(10,7.5f,z));k=mx(k,v(.03f,.022f,.018f),ss(1.3f,.6f,fabsf(z-9.2f))*ss(47,51,p.x)*ss(76,82,p.y)*ss(99,95,p.y)*.9f);if(p.x>58)k=mx(k,F?v(.03f,.022f,.018f):v(.74f,.69f,.62f),F?ss(3,1.8f,z):.7f);
  k=mx(k,F?v(.36f,.23f,.13f):v(.22f,.135f,.080f),face*.5f);k=mx(k,v(.03f,.022f,.018f),ss(-88.5f,-91,h.x)*.8f);}
 else if(VR==PBEAR){k=mx(v(.66f,.62f,.52f),v(.58f,.53f,.42f),ss(.38f,.70f,d1));k=mul(k,.93f+.12f*d2);k=mx(k,v(.025f,.02f,.02f),ss(-90,-91,h.x));}
 else if(VR==GIRAFFE){V q=RAW,c0=v(0,0,0);float s=8.2f,a1=1e9,a2=1e9;V g=mul(v(q.x,q.y,q.z*1.1f),1/s);int ix=floorf(g.x),iy=floorf(g.y),iz=floorf(g.z);(void)c0;
  for(int i=-1;i<2;i++)for(int j=-1;j<2;j++)for(int l=-1;l<2;l++){float X=ix+i,Y=iy+j,Z=iz+l;V o=v(X+noise(v(X*7.1f+.5f,Y*3.3f+.5f,Z*5.7f+.5f)),Y+noise(v(X*2.9f+9.5f,Y*8.3f+.5f,Z*4.1f+.5f)),Z+noise(v(X*5.3f+.5f,Y*4.7f+7.5f,Z*6.1f+.5f)));float e=len(sub(g,o));if(e<a1){a2=a1;a1=e;}else if(e<a2)a2=e;}
  float pa=ss(.07f,.15f,a2-a1+.05f*(d2-.5f));pa*=1-fmaxf(face*.85f,ss(40,30,p.y));pa*=1-.8f*ss(68,60,p.y)*ss(8,4,z)*(p.x>-30&&p.x<34);
  k=mx(mul(v(.60f,.46f,.28f),.86f+.26f*d2),mx(v(.27f,.125f,.045f),v(.19f,.082f,.030f),ss(.4f,.65f,d1)),pa);k=mx(k,v(.05f,.03f,.02f),ss(-88.5f,-92,h.x)*.7f);if(p.x>58&&p.y<84)k=v(.03f,.022f,.018f);}
 else{k=mx(v(.018f,.015f,.014f),v(.040f,.030f,.025f),ss(.36f,.70f,d1));k=mx(k,v(.17f,.105f,.062f),ss(-80.5f,-85,h.x));k=mx(k,v(.02f,.016f,.015f),ss(-90,-91,h.x));}
 return k;}
static V(*OWNC_)(int,V,V);
static V colour(int id,V p,V n){V c;if(OWNC_)return OWNC_(id,p,n);float b=fbm(mul(p,.9f)),a=fbm(mul(p,.17f)),z=fabsf(p.z);
 if(BARE&&id!=BONE){float pi=noise(mul(p,2.4f)),fi=noise(v(p.x*.35f,p.y*2.4f,p.z*2.4f));int bd=BIRD&&VR!=EMU;
  if(id==FAT){c=bd?mx(v(.70f,.50f,.33f),v(.60f,.36f,.25f),ss(.35f,.65f,a)):v(.72f,.60f,.42f);if(bd)c=mx(c,v(.42f,.24f,.17f),ss(.70f,.86f,pi)*.55f);c=mul(c,.86f+.24f*b);return c;}
  V dk=bd?v(.23f,.030f,.026f):VR==CROC?v(.60f,.36f,.29f):v(.21f,.022f,.020f),lt=bd?v(.36f,.060f,.046f):VR==CROC?v(.74f,.54f,.45f):v(.33f,.045f,.036f);c=mx(dk,lt,ss(.25f,.75f,fi*.6f+b*.4f));c=mx(c,VR==CROC?v(.80f,.68f,.58f):v(.52f,.30f,.25f),ss(.66f,.80f,a)*.35f);if(!bd&&id==TOPSIDE){float f0=0;{int o=OFFM,k=ONLYK;OFFMT=1;R q={1e9f,NONE,1e9f,1e9f};bare(p,&q);OFFMT=0;(void)o;(void)k;f0=ss(-.55f,-.2f,q.d);}float t=fbm(add(mul(p,.10f),v(3,7,1)));c=mx(c,v(.66f,.52f,.38f),f0*(.10f+.72f*ss(.56f,.74f,t+.10f*(pi-.5f))));}return c;}
 if(S.muscle&&(id<=TOPSIDE+2||id==BONE)){V k=neckend(p);
  if(p.x<-52&&k.y<.55f&&k.y>-1&&(id==NECK||id==BONE)&&dot(n,norm(v(-22,24,0)))>.55f){float bo=hypotf(k.x-1.2f,k.z*.9f),tr=hypotf(k.x+5.6f,k.z),oe=hypotf(k.x+3.4f,(k.z-1.4f)*.45f),g=noise(v(k.x*2.2f,1,k.z*2.2f)),g2=noise(v(k.x*6,1,k.z*6));
   float cell=1e9,ce2=1e9;for(int i=0;i<9;i++){float A=i*.698f+.3f,R2=i&1?5.2f:4.1f;float q=hypotf(k.x-.4f-R2*cosf(A)*1.15f,k.z-R2*sinf(A)*.8f);if(q<cell){ce2=cell;cell=q;}else if(q<ce2)ce2=q;}
   c=mul(v(.115f,.013f,.014f),.75f+.5f*g+.25f*g2);c=mx(c,v(.42f,.28f,.25f),ss(.42f,.10f,ce2-cell+.25f*(g2-.5f))*.75f);
   c=mx(c,v(.46f,.30f,.22f),ss(2.75f,2.45f,bo+.35f*(g-.5f)));c=mx(c,v(.24f,.045f,.035f),ss(1.95f,1.4f,bo+.4f*(g2-.5f))*.7f);{float co=hypotf(k.x-2.9f,k.z);c=mx(c,v(.50f,.34f,.25f),ss(1.35f,1.1f,co));c=mx(c,v(.66f,.55f,.46f),ss(.72f,.55f,co));}
   c=mx(c,v(.56f,.44f,.38f),ss(1.9f,1.7f,tr));c=mx(c,v(.03f,.008f,.008f),ss(1.28f,1.15f,tr));c=mx(c,v(.33f,.15f,.13f),ss(.85f,.6f,oe)*(tr>1.7f));return c;}
  if(dot(n,v(0,-1,0))>.72f&&((p.x>40&&p.y<39)||(p.x<-28&&p.y<34.2f))){V q=p.x>0?v(50.6f,0,8):v(-36,0,8);float d=hypotf(p.x-q.x,z-q.z),g=noise(mul(p,3));c=mx(v(.56f,.47f,.38f),v(.20f,.035f,.03f),ss(.75f,.45f,d+.3f*(g-.5f)));c=mx(c,v(.24f,.06f,.05f),ss(1.15f,1.4f,d+.4f*(g-.5f))*.8f);return c;}}
 switch(id){
 case HIDE:case BELLYFUR:if(SP||VR){V h=headW(p);float d1=fbm(mul(p,.09f)),d2=fbm(mul(p,.4f)),face=ss(-62,-68,p.x+(118-p.y)*.35f),leg=ss(57,49,p.y);V k;
   if(VR)k=coatV(p,h,d1,d2,face,leg);
   else if(SP==SHEEP){k=mx(v(.60f,.52f,.385f),v(.36f,.28f,.185f),ss(.42f,.66f,d1)*.7f);k=mul(k,.66f+.62f*noise(mul(p,1.5f)));V sh=mx(v(.60f,.52f,.43f),v(.42f,.26f,.21f),.35f*d2);k=mx(k,sh,1-woolly(p));k=mx(k,v(.74f,.43f,.35f),.8f*earbit(p));k=mx(k,v(.30f,.17f,.14f),ss(-88,-92,h.x)*.7f);}
   else if(SP==TAHR){float mane=FEM?0:ss(0,-26,p.x)*ss(50,57,p.y);k=mx(FEM?v(.13f,.072f,.036f):v(.060f,.030f,.018f),FEM?v(.19f,.115f,.06f):v(.105f,.055f,.030f),ss(.38f,.68f,d1));k=mx(k,mx(v(.25f,.155f,.078f),v(.13f,.070f,.036f),ss(.36f,.64f,d2)),mane*.9f);k=mx(k,v(.035f,.021f,.015f),fmaxf(face,.75f*leg));k=mx(k,v(.03f,.018f,.013f),ss(1.8f,.8f,fabsf(p.z))*ss(-10,4,p.x)*ss(92,98,p.y)*.8f);}
   else if(SP==CHAMOIS){k=mx(v(.185f,.098f,.044f),v(.115f,.056f,.026f),ss(.38f,.68f,d1));k=mx(k,v(.018f,.011f,.008f),leg*.94f);k=mx(k,v(.05f,.028f,.018f),ss(1.9f,.9f,fabsf(p.z))*ss(90,97,p.y)*(1-face));k=mx(k,v(.46f,.36f,.25f),face);{float yl=106.5f+(h.x+92)*.70f;k=mx(k,v(.035f,.02f,.014f),face*ss(1.9f,.9f,fabsf(h.y-yl))*ss(-90,-87,h.x)*ss(.9f,1.8f,fabsf(h.z)));}k=mx(k,v(.62f,.52f,.40f),ss(52,57,p.x)*ss(7,4,fabsf(p.z))*ss(72,80,p.y));}
   else if(GOATY){k=mx(v(.60f,.54f,.44f),v(.44f,.35f,.25f),ss(.40f,.68f,d1)*.7f);float br=ss(-50,-57,p.x+(100-p.y)*.25f+4*(d2-.5f));k=mx(k,v(.17f,.052f,.02f),br);k=mx(k,v(.58f,.50f,.42f),br*ss(1.7f,1.0f,fabsf(p.z))*ss(-72,-78,p.x)*.9f);}
   else if(SP==CATTLE){k=mul(v(.155f,.040f,.016f),.7f+.6f*d1);float w=ss(-61,-66,p.x+(118-p.y)*.35f+3*(d2-.5f));w=fmaxf(w,ss(63,58,p.y+7*(d1-.5f))*ss(9,5,fabsf(p.z))*(p.y>48));w=fmaxf(w,ss(33,28,p.y+5*(d2-.5f)));w=fmaxf(w,ss(-50,-56,p.x)*ss(5,2,fabsf(p.z))*ss(96,88,p.y));w=fmaxf(w,p.x>58&&p.y<62&&fabsf(p.z)<3?1:0);if(FEM)w=fmaxf(w,ss(22,25,p.x)*ss(44,41,p.x)*ss(60,57,p.y)*ss(9,6.5f,fabsf(p.z))*(p.y>42));{V e=sub(hsp(v(p.x,p.y,z)),v(-6.0f,1.0f,5.4f));w*=1-ss(1.6f,3.2f,dot(e,v(-.24f,.06f,.97f)))*(hsp(p).x<1);}k=mx(k,mul(v(.62f,.55f,.45f),.75f+.4f*d2),w);}
   else{k=mx(v(.56f,.31f,.235f),v(.48f,.20f,.15f),ss(.4f,.7f,d1)*.6f);k=mul(k,.84f+.32f*d2);k=mx(k,v(.34f,.22f,.14f),ss(.52f,.70f,fbm(add(mul(p,.14f),v(4,4,1))))*.45f*ss(92,62,p.y));V e=sub(v(p.x,p.y,z),v(-65.6f,123.4f,5.2f));if(dot(e,earAx())>1.5f)k=mx(k,v(.60f,.26f,.20f),.5f);}
   if(OWNHEAD){V g=hsp(p);g.z=fabsf(g.z);V e=sub(g,eyeAt());float s=SP==PIG?.98f:1.36f,l=hypotf(e.x/(s*1.45f),(e.y+.10f*e.x)/s);k=mx(k,SP==PIG?v(.34f,.17f,.13f):v(.12f,.055f,.04f),ss(1.25f,.95f,l)*(fabsf(e.z)<3)*.85f);if(SP==CATTLE)k=mx(k,v(.42f,.24f,.19f),ss(21.5f,24.5f,g.x)*.8f);
    V eb=SP==PIG?v(-4.2f,5.0f,4.5f):v(-6.0f,1.0f,5.4f);if(SP==PIG&&dot(sub(g,eb),norm(v(.30f,.74f,.60f)))>2)k=mx(k,v(.60f,.29f,.225f),.45f);}
   else{float l=OWN?9:len(sub(v(h.x,h.y,fabsf(h.z)),v(-77.1f,118.05f,5.2f)));k=mx(k,v(.03f,.02f,.016f),ss(2.15f,1.72f,l)*(SP==PIG&&!VR?.6f:.9f));}
   if(S.limb&TAILUP&&p.x>48){float q=hypotf(p.y-88,z);k=mx(k,v(.34f,.13f,.11f),ss(4.2f,2.6f,q));k=mx(k,v(.03f,.008f,.008f),ss(1.3f,.5f,q));}
   c=k;break;}{c=FEM?v(.25f,.135f,.068f):v(.235f,.112f,.052f);V tan=v(.33f,.19f,.10f),pale=v(.60f,.50f,.37f),dark=v(.105f,.06f,.038f);
  #define BL(k,q) c=mx(c,q,k);
  BL(ss(98,64,p.y)*.75f,tan) BL(ss(96,106,p.y)*ss(-54,-36,p.x)*.55f,dark) BL(ss(56,38,p.y)*.7f,dark)
  BL(ss(72,60,p.y)*ss(-34,-20,p.x)*ss(36,24,p.x)*ss(14,8,z),pale) BL(ss(47,57,p.x)*ss(66,78,p.y)*ss(10.5f,6,z)*.9f,pale) BL(ss(108.5f,104,p.y+(p.x+80)*-.15f)*ss(-66,-74,p.x)*.55f,pale) BL(ss(-60,-72,p.x)*ss(102,112,p.y)*.45f,v(.20f,.125f,.085f)) BL(ss(-50,-62,p.x)*ss(112,100,p.y)*.30f,dark) BL(ss(-87.5f,-90.6f,p.x)*ss(105,106.4f,p.y)*.85f,v(.05f,.036f,.03f)) BL(ss(-84.5f,-86.6f,p.x)*ss(-90.2f,-88,p.x)*.42f,pale) BL(ss(105.6f,104.2f,p.y+(p.x+88)*-.3f)*ss(-83,-86.5f,p.x)*.75f,pale) BL(ss(118,121.5f,p.y)*ss(-62,-68,p.x)*ss(-82,-76,p.x)*.5f,dark) BL(ss(-46,-58,p.x)*ss(112,94,p.y)*.55f,v(.075f,.047f,.032f)) {V e=sub(v(p.x,p.y,z),v(-64.8f,121.6f,4.3f));float t=dot(e,norm(v(.42f,.46f,.80f)));if(t>3&&t<17&&p.y>120)BL(ss(3,6,t)*ss(17,13,t)*(n.x<-.05f?.62f:0),pale)}
  {float l=len(sub(v(p.x,p.y,z),v(-77.1f,118.05f,5.2f)));BL(ss(3.6f,2.6f,l)*.14f,pale) BL(ss(2.15f,1.72f,l)*.93f,v(.02f,.014f,.011f)) BL(ss(1.9f,.6f,len(sub(v(p.x,p.y,z),v(-80.6f,115.7f,4.4f))))*.7f,dark)}
  if(S.limb&TAILUP&&p.x>48){float q=hypotf(p.y-88,z);c=mx(c,v(.30f,.10f,.085f),ss(4.2f,2.6f,q));c=mx(c,v(.03f,.008f,.008f),ss(1.3f,.5f,q));}
  V f=p.y<52?v(0,-1,0):p.x<-52?norm(v(.75f,-.66f,0)):norm(v(.93f,-.36f,0));V q=sub(p,mul(f,dot(p,f)*.90f));float h=noise(mul(q,4.2f))*.5f+noise(mul(q,8.5f))*.5f,g=fbm(mul(p,.3f));if(MESH)h=.5f;c=mul(c,(MESH?1.f:.80f+.35f*h)*(.80f+.40f*g));if(MESH){float w1=fbm(mul(v(p.x,p.y*1.5f,p.z),.075f)),w2=fbm(add(mul(p,.33f),v(7,7,7)));c=mx(c,v(.13f,.085f,.055f),ss(.46f,.66f,w1)*.30f);c=mul(c,.74f+.26f*w2);}break;}
 case HOOF:if(BIRD){c=VR==DUCK?v(.62f,.20f,.035f):VR==EMU?v(.13f,.105f,.085f):v(.040f,.037f,.036f);c=mul(c,.78f+.4f*noise(mul(p,1.6f)));break;}c=mul(v(.045f,.036f,.033f),.7f+.6f*b);break;case EYE:if(OWNHEAD){V g=hsp(p),e=eyeAt();float l=hypotf((g.x-e.x)*.62f,(g.y-e.y)*1.35f);c=mx(v(.045f,.020f,.010f),v(.005f,.004f,.004f),ss(.95f,.7f,l/(SP==PIG?.75f:1.1f)));break;}if(VR==CROC){V q=sub(p,v(-64.4f,23.2f,0));c=fabsf(q.x)<.42f?v(.01f,.01f,.01f):v(.36f,.27f,.06f);break;}if(OWN){c=v(.03f,.018f,.010f);break;}{V hh=headW(p);V q=v(hh.x+77.1f,hh.y-118.05f,0);float ir=hypotf(q.x*.9f,q.y),pu=hypotf(q.x*.62f,q.y*1.5f);c=mx(v(.050f,.022f,.009f),v(.006f,.004f,.004f),ss(1.0f,1.35f,ir));c=mx(c,v(.003f,.003f,.004f),ss(.78f,.60f,pu));break;}case NOSE:{float q=noise(mul(p,5));if(BIRD){V H=headAt();float t=(H.x-p.x);c=VR==DUCK?(FEM?mx(v(.42f,.17f,.05f),v(.10f,.07f,.05f),ss(.4f,.6f,noise(mul(p,.35f)))):v(.50f,.42f,.075f)):VR==SWAN?mx(v(.50f,.035f,.030f),v(.72f,.62f,.58f),ss(1.4f,.6f,fabsf(t-15.4f))):v(.035f,.032f,.031f);c=mul(c,.86f+.25f*q);break;}if(VR)c=mul(v(.035f,.029f,.027f),.7f+.6f*q);else if(SP){c=SP==PIG?v(.50f,.24f,.19f):SP==CATTLE?v(.36f,.20f,.165f):v(.17f,.10f,.09f);c=mul(c,.7f+.6f*q);if(OWNHEAD){V h=hsp(p);h.z=fabsf(h.z);float o=SP==PIG?hypotf((h.y+3.8f)*.86f,h.z-1.45f):hypotf((h.y+.9f)*.7f+(h.z-3)*.2f,h.z-3.0f);c=mx(c,v(.05f,.015f,.013f),ss(1.0f,.6f,o));}break;}c=mul(v(.040f,.031f,.029f),.6f+.8f*q);break;}case ANTLER:if(VR==GIRAFFE){c=p.y>129.5f?v(.03f,.022f,.018f):v(.40f,.27f,.15f);break;}if(VR==ELEPHANT){c=mul(v(.60f,.52f,.40f),.8f+.3f*noise(mul(p,.9f)));break;}if(VR>=BISON){float h=noise(v(p.x*1.2f,p.y*1.2f,p.z*3));c=mx(v(.045f,.038f,.034f),v(.13f,.11f,.09f),h);break;}if(SP){float h=noise(v(p.x*1.2f,p.y*1.2f,p.z*3));c=mx(v(.10f,.07f,.045f),v(.30f,.235f,.16f),h);break;}{float h=noise(v(p.x*2.2f,p.y*.5f,p.z*2.2f));c=mx(v(.17f,.105f,.06f),v(.55f,.45f,.32f),ss(150,162,p.y)*.7f+.3f*h);break;}
 case BONE:c=mul(v(.62f,.52f,.375f),.70f+.42f*b);if(!S.muscle&&p.y>127){float h=noise(v(p.x*2.2f,p.y*.5f,p.z*2.2f));c=mx(v(.17f,.105f,.06f),v(.55f,.45f,.32f),ss(150,162,p.y)*.7f+.3f*h);}if(S.muscle){c=mx(c,v(.42f,.13f,.10f),.30f+.45f*ss(.42f,.62f,a));c=blood(p,c,.6f);}break;
 case RUMEN:{c=mul(v(.30f,.265f,.20f),.72f+.5f*b);float ve=fabsf(fbm(mul(p,.42f))-.5f);c=mx(c,v(.33f,.05f,.05f),ss(.022f,.003f,ve)*.45f*ss(.42f,.6f,b));c=mx(c,v(.72f,.62f,.42f),ss(.58f,.7f,a)*.6f);break;}
 case GUT:{c=mul(v(.50f,.30f,.25f),.75f+.45f*b);float ve=fabsf(fbm(mul(p,.7f))-.5f);c=mx(c,v(.36f,.03f,.04f),ss(.022f,.004f,ve)*.5f);break;}
 case LIVER:c=mul(v(.135f,.022f,.022f),.85f+.3f*b);break;case LUNG:c=mx(v(.62f,.27f,.24f),v(.40f,.09f,.09f),ss(.4f,.65f,b));break;case HEART:c=mx(v(.25f,.022f,.026f),v(.78f,.62f,.38f),ss(.54f,.66f,a)*.7f);break;case KIDNEY:c=v(.17f,.03f,.028f);break;
 case CAVITY:{float rb=(p.x+(p.y-80)*.28f+42)*2*M_PI/4.1f;c=mul(v(.33f,.045f,.045f),.7f+.6f*b);if(p.x<10)c=mx(c,v(.58f,.36f,.30f),.55f*ss(.1f,.9f,cosf(rb)));c=mx(c,v(.74f,.60f,.42f),ss(.55f,.68f,a)*.5f);c=blood(p,c,.85f);break;}
 case FAT:c=mx(v(.70f,.52f,.36f),v(.50f,.14f,.11f),ss(.45f,.62f,b)*.7f);break;
 default:{V f=fibre(id,p);V q=sub(p,mul(f,dot(p,f)*.965f));float s1=noise(mul(q,2.6f)),s2=noise(mul(q,6.4f)),s3=noise(mul(q,13));c=v(.265f,.030f,.034f);
  if(id==RIBS)c=v(.30f,.055f,.05f);if(id==FLANK)c=v(.33f,.075f,.065f);if(id==NECK)c=v(.235f,.026f,.03f);if(id==BACKSTRAP)c=v(.29f,.034f,.037f);if(id==KNUCKLE)c=v(.285f,.036f,.038f);if(id==TENDER)c=v(.32f,.045f,.047f);
  c=mul(c,.47f);c.y*=.70f;c.z*=.66f;float lo=fbm(add(mul(q,.13f),v(3,17,5)));c=mul(c,.70f+.62f*lo);c=mul(c,.80f+.16f*s1+.14f*s2+.12f*s3);
  c=mx(c,v(.105f,.020f,.016f),ss(.50f,.72f,fbm(add(mul(p,.11f),v(50,2,8))))*.45f); // air-dried, browner areas
  c=mx(c,v(.34f,.16f,.14f),ss(.66f,.80f,noise(mul(q,3.4f)))*.20f); // pale threads between muscle bundles
  // silverskin: a thin sheet you can see the meat through, in long soft sweeps
  {float haunch=ss(22,34,p.x),shd=id==SHOULDER?1:0,low=ss(70,52,p.y)*(haunch+shd);float e=fbm(add(mul(q,.085f),v(11,4,7)))*.55f+fbm(add(mul(p,.055f),v(3,8,1)))*.45f+.035f*(s2-.5f);
  float want=id==BACKSTRAP?.60f:id==FLANK?.62f:id==RIBS?.40f:id==RUMP?.50f:id==SILVER?.46f:id==KNUCKLE?.50f:id==TOPSIDE?.52f:id==SHOULDER?.36f:id==NECK?.24f:.5f;want+=.35f*low;
  float sheet=ss(.60f-.30f*want,.70f-.22f*want,e),streak=.74f+.26f*ss(.25f,.75f,s1*.6f+s2*.4f);V wf=mx(v(.40f,.25f,.235f),v(.56f,.47f,.45f),ss(.4f,.75f,e+.15f*s1));c=mx(c,wf,sheet*streak*(.30f+.32f*want));
  float edge=ss(.05f,0,fabsf(e-(.63f-.26f*want)));c=mx(c,v(.55f,.42f,.38f),edge*.22f*streak);}
  V pf=add(mul(p,.17f),v(31,7,3));float ft=noise(pf)*.55f+noise(mul(pf,2.1f))*.28f+noise(mul(pf,4.7f))*.17f;float top=ss(84,99,p.y)*ss(6,30,p.x);float fa=id==RUMP?top:id==SILVER?.45f*top:id==FLANK?.30f+.5f*ss(74,60,p.y):id==RIBS?.55f*ss(72,58,p.y):id==BACKSTRAP?.85f*ss(8,32,p.x):0;if(SP){float k=SX->fat*(id==FSHANK||id==HSHANK?.35f:id==SHOULDER&&SP!=PIG?.3f:id==NECK?.7f:1);fa=fminf(fa+k,1.25f);}
  float lob=noise(mul(p,1.9f));float fatk=ss(.80f-.44f*fa,.98f-.36f*fa,ft+.10f*(s2-.5f)+.06f*(lob-.5f)+.12f*fa);c=mx(c,mul(v(.62f,.50f,.38f),.80f+.26f*lob+.14f*s2),fatk*.80f*ss(0,.12f,fa));
  // white connective tissue where one muscle meets the next
  {float g=GAP+.35f*(s1-.5f)+.5f*(a-.5f);c=mx(c,v(.50f,.37f,.33f),ss(2.2f,.2f,g)*.55f);c=mx(c,v(.10f,.02f,.02f),ss(.22f,0,g)*.5f);}
  if((id==FSHANK&&p.y<44)||(id==HSHANK&&p.y<54)){float te=noise(v(p.x*1.6f,p.y*.10f,p.z*1.6f));V tn=mx(v(.30f,.13f,.12f),v(.52f,.44f,.42f),ss(.35f,.62f,te+.2f*(s1-.5f)));c=mx(c,mul(tn,.8f+.35f*s2),.85f*ss(id==FSHANK?47:56,id==FSHANK?38:47,p.y));}
  if(id==BACKSTRAP){float w=ss(1.15f,.25f,z+.35f*(s1-.5f)+.15f*cosf(p.x*1.5f));c=mx(c,v(.56f,.44f,.38f),w*.85f*ss(-1.5f,-.2f,flesh(p)));c=mx(c,v(.08f,.016f,.016f),ss(.28f,.05f,fabsf(z-1.25f)+.3f*(s2-.5f))*.6f);}
  if(id==RIBS){float rb=(p.x+(p.y-80)*.28f+42)*2*M_PI/4.1f;c=mx(c,v(.56f,.38f,.32f),.40f*ss(.3f,1,cosf(rb))*(.5f+.7f*b)*ss(98,88,p.y));}
  if(id!=RIBS&&id!=FLANK&&id!=TENDER){float in=ss(-.7f,-2.0f,flesh(p));if(in>0){V k=mul(v(.115f,.0125f,.0145f),.66f+.42f*lo+.20f*s1+.16f*s2);float w=fbm(add(mul(q,.10f),v(9,2,6)))*.6f+fbm(mul(p,.09f))*.4f+.05f*(s2-.5f);k=mx(k,v(.36f,.20f,.19f),ss(.53f,.66f,w)*(.50f+.25f*s1));c=mx(c,k,in);}}
  float ve=fabsf(fbm(mul(add(p,v(4,1,9)),.21f))-.5f);c=mx(c,v(.10f,.008f,.018f),ss(.010f,.002f,ve)*.45f*ss(.48f,.56f,b));
  c=blood(p,c,.38f);}}
 return c;}
typedef struct{char*name;Scene s;V dir,up,c;float w;}Shot;// w = width in cm
// Two studio softboxes seen in wet surfaces; e is how blurred they are.
static float softbox(V r,V L,V L2,V up,float e){float o=0;V Z[2]={L,L2};float hx[2]={.42f,.10f},hy[2]={.20f,.55f},pw[2]={9,4.5f};for(int i=0;i<2;i++){V z=Z[i],x=norm(v(up.y*z.z-up.z*z.y,up.z*z.x-up.x*z.z,up.x*z.y-up.y*z.x)),y=v(z.y*x.z-z.z*x.y,z.z*x.x-z.x*x.z,z.x*x.y-z.y*x.x);if(dot(r,z)<.05f)continue;float a=fabsf(dot(r,x)/dot(r,z)),b=fabsf(dot(r,y)/dot(r,z));o+=pw[i]*ss(hx[i]+e,hx[i]-e,a)*ss(hy[i]+e,hy[i]-e,b)*(hx[i]*hy[i])/((hx[i]+e)*(hy[i]+e));}return o+.25f+.35f*fmaxf(0,dot(r,up));}
static unsigned RS=7;static float rnd(){RS^=RS<<13;RS^=RS>>17;RS^=RS<<5;return (RS>>8)/16777216.f;}
typedef struct{int q;float k;}Str;static int cmp(const void*a,const void*b){float x=((Str*)a)->k,y=((Str*)b)->k;return x<y?1:x>y?-1:0;}
static V hair(V p){float z=p.z;if(OWNF)return norm(v(1,-.10f,(z>0?1:-1)*.12f));if(p.y<50)return norm(v(.12f,-1,0));if(p.x<-68)return norm(v(.80f,.35f,.0f));if(p.x<-44&&p.y>92)return norm(v(.62f,-.78f,0));if(p.x>50&&p.y>74)return norm(v(.25f,-.95f,0));return norm(v(.88f,-.42f-.25f*ss(80,60,p.y),(z>0?1:-1)*.10f));}
// Draws individual hairs and muscle fibres over the shaded picture, following the lie of each.
static void strands(float*rgb,float*dep,unsigned char*ids,V*pos,V*nor,V*spos,int w,int h,float px,V c0,V f,V rt,V up){int N=w*h,n=0;Str*L=malloc(sizeof(Str)*N);float*src=malloc(N*12);unsigned char*id0=malloc(N);memcpy(src,rgb,N*12);memcpy(id0,ids,N);RS=12345;
 for(int q=0;q<N;q++){int id=id0[q];RS=(unsigned)(q+1)*2654435761u;rnd();rnd();float u=rnd();int fur=id==HIDE||id==BELLYFUR,fl=id>=NECK&&id<=TENDER;if(!(fur&&u<.34f)&&!(fl&&u<.05f))continue;V p=pos[q];L[n].q=q;L[n++].k=(fur?dot(p,hair(p)):0)+rnd()*1.6f;}
 qsort(L,n,sizeof(Str),cmp);
 for(int i=0;i<n;i++){int q=L[i].q,id=id0[q],fur=id==HIDE||id==BELLYFUR;RS=(unsigned)(q+7)*2246822519u;rnd();rnd();V p=pos[q],nn=nor[q],d=fur?hair(p):fibre(id,spos[q]);if(!fur&&S.rot!=0&&len(sub(p,spos[q]))>.05f){float c=cosf(S.rot),z=sinf(S.rot);d=v(d.x*c-d.y*z,d.x*z+d.y*c,d.z);}d=sub(d,mul(nn,dot(d,nn)));if(len(d)<.12f)continue;d=norm(d);float ln;
  if(fur){ln=OWNF?1.7f:p.y<50?.62f:p.x<-66?.7f:id==BELLYFUR?2.8f:p.x<-44?2.9f:2.0f;ln*=.6f+.8f*rnd();d=norm(add(d,add(mul(nn,.16f+.14f*rnd()),mul(v(rnd()-.5f,rnd()-.5f,rnd()-.5f),.42f))));}else{ln=1.5f+3.5f*rnd();d=norm(add(d,mul(v(rnd()-.5f,rnd()-.5f,rnd()-.5f),.10f)));if(rnd()<.5f)d=mul(d,-1);}
  float dx=dot(d,rt)/px,dy=-dot(d,up)/px,m=hypotf(dx,dy)*ln;if(m<2)continue;int st=m+1;float sx=q%w,sy=q/w,br=rnd(),tone=fur?.62f+.85f*br*br+.12f:br<.5f?.80f:1.22f,warm=rnd();float curve=(rnd()-.5f)*.25f;
  float*c=src+q*3;for(int k=0;k<=st;k++){float t=k/(float)st;float X=sx+dx*ln*t-dy*ln*t*t*curve,Y=sy+dy*ln*t+dx*ln*t*t*curve;int x=X,y=Y;if(x<0||y<0||x>=w||y>=h)break;int o=y*w+x;float al=fur?.80f*(1-t*t*.75f):.17f*sinf(M_PI*(.06f+.88f*t)),sh=fur?tone*(.62f+.62f*t):tone;
    if(id0[o]!=id){if(!fur)break;if(id0[o]&&id0[o]!=HIDE&&id0[o]!=BELLYFUR&&dep[o]<dep[q]-.4f)break;}else if(fabsf(dep[o]-dep[q])>4)break;
    float g[3]={c[0]*sh,c[1]*sh*(fur?.94f+.10f*warm:1),c[2]*sh*(fur?.86f+.22f*warm:1)};if(!ids[o]){if(!fur)break;ids[o]=id;for(int z=0;z<3;z++)rgb[o*3+z]=g[z];}else for(int z=0;z<3;z++)rgb[o*3+z]+=(g[z]-rgb[o*3+z])*al;}}
 free(L);free(src);free(id0);(void)c0;(void)f;}
static void film(const char*out,Shot sh,float cells);
static void render(const char*out,Shot sh,int W,int H){if(getenv("FILM")){film(out,sh,atof(getenv("FILM")));return;}Scene SC=sh.s;S=SC;SPLAY=SC.skin&&norm(sh.dir).y>.9f;POSED=SC.skin&&!SC.open&&!SC.limb&&(norm(sh.dir).z>.9f||getenv("CLOSE"));V f=norm(sh.dir),rt,up;V ur=sh.up;rt=norm(v(f.y*ur.z-f.z*ur.y,f.z*ur.x-f.x*ur.z,f.x*ur.y-f.y*ur.x));up=v(rt.y*f.z-rt.z*f.y,rt.z*f.x-rt.x*f.z,rt.x*f.y-rt.y*f.x);
 int IDS=getenv("IDS")!=0,SS=IDS?1:2,w=W*SS,h=H*SS;float*rgb=calloc(w*h*3,4),*dep=calloc(w*h,4);unsigned char*ids=calloc(w*h,1);V*pos=calloc(w*h,sizeof(V)),*nor=calloc(w*h,sizeof(V)),*spos=calloc(w*h,sizeof(V));float px=sh.w/w;
 V L=norm(add(add(mul(f,-.75f),mul(up,.8f)),mul(rt,-.55f)));
 #pragma omp parallel for schedule(dynamic,4)
 for(int j=0;j<h;j++){S=SC;for(int i=0;i<w;i++){V o=add(add(add(sh.c,mul(rt,(i-w*.5f)*px)),mul(up,(h*.5f-j)*px)),mul(f,-140));float t=0;R r={9,0,9,9};int hit=0;for(int k=0;k<260&&t<280;k++){r=map(add(o,mul(f,t)));if(r.d<.03f){hit=1;break;}t+=fmaxf(r.d*.62f,.02f);}
  int q=j*w+i;dep[q]=1e4;if(!hit||!r.id)continue;if(IDS){dep[q]=t;ids[q]=r.id;continue;}V p=add(o,mul(f,t)),n=grad(p),n0=n;GAP=r.r2-r.r1;map(p);V P0=SRC;V c=colour(r.id,P0,n);
  int fl=r.id>=NECK&&r.id<=TENDER,wet=fl||(r.id>=RUMEN&&r.id<=CAVITY)||r.id==FAT||(r.id==BONE&&S.muscle),fur=r.id==HIDE||r.id==BELLYFUR;
  {V fb=fl?fibre(r.id,P0):fur?(p.y<52?v(0,-1,0):norm(v(.93f,-.36f,0))):v(1,0,0);float st=fl||fur?(fur?.90f:.965f):0;float fq=fl?3.1f:fur?5.f:1.3f,am=fl?.34f:fur?.30f:r.id==EYE?0:.28f;float e=.12f;V gn=v(0,0,0);for(int oc=0;oc<2;oc++){V qq=sub(p,mul(fb,dot(p,fb)*st));float g0=noise(mul(qq,fq));gn=add(gn,mul(v(noise(mul(add(qq,v(e,0,0)),fq))-g0,noise(mul(add(qq,v(0,e,0)),fq))-g0,noise(mul(add(qq,v(0,0,e)),fq))-g0),am/(e*fq*2.2f)*(oc?.6f:1)));fq*=2.3f;}n=norm(sub(n,mul(gn,.55f)));if(dot(n,f)>-.03f)n=norm(sub(n,mul(f,dot(n,f)+.03f)));}
  float ao=1;for(int k=1;k<=6;k++){float hh=k*k*.32f;ao-=fmaxf(0,hh-map(add(p,mul(n,hh))).d)/hh*.27f/(1+k*.25f);}ao=cl(ao,.06f,1);
  float dif=dot(n,L),wr=fmaxf(0,(dif+.22f)/1.22f),fr=cl(-dot(n,f),0,1);V hv=norm(sub(L,f));float nh=cl(dot(n,hv),0,1);float rough=ss(.25f,.75f,fbm(mul(p,.55f)));
  float sp=wet?0:r.id==EYE?powf(nh,90)*1.5f:r.id==NOSE?powf(nh,30)*.25f:r.id==HOOF?powf(nh,25)*.10f:fur?powf(nh,9)*.035f:powf(nh,16)*.05f;
  V L2=norm(add(add(mul(f,-.25f),mul(up,.45f)),mul(rt,.85f)));float rim=fmaxf(0,dot(n,L2));V h2=norm(sub(L2,f));(void)h2;float wetk=0;if(wet){V nw=norm(add(mul(n,.55f),mul(n0,.45f)));V rf=sub(f,mul(nw,2*dot(f,nw)));float F=.045f+.95f*powf(1-cl(-dot(nw,f),0,1),5);wetk=softbox(rf,L,L2,up,.04f+.16f*(1-rough))*F*(.55f+1.5f*rough);}
  float sha=1;{float tt=.8f;for(int k=0;k<34&&tt<70;k++){float d=map(add(p,mul(L,tt+.3f))).d;if(d<.02f){sha=0;break;}sha=fminf(sha,9*d/tt);tt+=fmaxf(d*.8f,.5f);}sha=cl(sha,0,1);}
  sp+=wetk*(.25f+.75f*sha)*ao;float fres=powf(1-fr,4)*(wet?.07f:fur?.06f:.04f);float sky=.5f+.5f*dot(n,up);
  V key=v(2.75f*wr*sha,2.62f*wr*sha,2.42f*wr*sha),amb=v((.30f+.34f*sky)*ao,(.31f+.36f*sky)*ao,(.34f+.42f*sky)*ao);V fill=v(.42f*rim*ao,.45f*rim*ao,.52f*rim*ao);
  float sss=fl?.10f*(1-sha)*ao+.05f+.55f*fmaxf(0,.5f-fabsf(dif-.05f))*(.3f+.7f*sha):0;
  rgb[q*3]=c.x*(key.x+amb.x+fill.x+sss*2)+sp*(sha+.12f)+fres*ao;rgb[q*3+1]=c.y*(key.y+amb.y+fill.y)+sp*(sha+.12f)*.97f+fres*ao;rgb[q*3+2]=c.z*(key.z+amb.z+fill.z)+sp*(sha+.12f)*.93f+fres*ao*1.05f;dep[q]=t;ids[q]=r.id;pos[q]=p;nor[q]=n0;spos[q]=P0;}}
 S=SC;if(!IDS)strands(rgb,dep,ids,pos,nor,spos,w,h,px,sh.c,f,rt,up);
 unsigned char*o=calloc(W*H*4,1),*idm=calloc(W*H,1);
 for(int j=0;j<H;j++)for(int i=0;i<W;i++){float a=0,c[3]={0,0,0};int cnt[NID]={0};for(int sj=0;sj<SS;sj++)for(int si=0;si<SS;si++){int q=(j*SS+sj)*w+i*SS+si;cnt[ids[q]]++;if(!ids[q])continue;a++;for(int m=0;m<3;m++){float x=fmaxf(rgb[q*3+m],0)*.46f;c[m]+=(x*(2.51f*x+.03f))/(x*(2.43f*x+.59f)+.14f);}}
  int q=j*W+i;if(a>0){for(int m=0;m<3;m++)o[q*4+m]=255*powf(cl(c[m]/a,0,1),1/2.2f);o[q*4+3]=255*cl(a/(SS*SS),0,1);}int b=0;for(int m=1;m<NID;m++)if(cnt[m]>cnt[b])b=m;idm[q]=b;}
 char fn[300];sprintf(fn,"%s/%s.rgba",out,sh.name);FILE*F=fopen(fn,"wb");fwrite(o,1,W*H*4,F);fclose(F);sprintf(fn,"%s/%s.id",out,sh.name);F=fopen(fn,"wb");fwrite(idm,1,W*H,F);fclose(F);
 printf("%s %d %d | %g %g %g | rt %g %g %g | up %g %g %g | w %g\n",sh.name,W,H,sh.c.x,sh.c.y,sh.c.z,rt.x,rt.y,rt.z,up.x,up.y,up.z,sh.w);fflush(stdout);free(rgb);free(dep);free(ids);free(pos);free(nor);free(spos);free(o);free(idm);}
// surface nets mesher: int16 positions, int8 normals, rgb, id
static void mesh(const char*out,const char*name,Scene s,float st){COARSE=st>.5f||(OWNHEAD&&s.skin);Scene SC=s;S=s;POSED=s.skin&&!s.open&&!s.limb&&!SPLAY;float zz=SPLAY?76:s.skin?34:SP?33:24;if(VR&&s.skin)zz=VR==MOOSE?66:VR==ELEPHANT?48:44;V lo=v(VR==ELEPHANT?-110:-104,VR==MOOSE||VR==GIRAFFE?-24:-1,VR&&s.skin?-zz:SP&&s.skin&&!SPLAY?-50:-zz),hi=v(VR==ROO||VR==CROC?110:VR>=DUCK?84:66,s.skin||(s.bones&&!s.muscle)?168:128,zz);int nx=(hi.x-lo.x)/st+1,ny=(hi.y-lo.y)/st+1,nz=(hi.z-lo.z)/st+1;float*g=malloc(sizeof(float)*nx*ny*nz);
 #define G(i,j,k) g[((k)*ny+(j))*nx+(i)]
 #pragma omp parallel for
 for(int k=0;k<nz;k++){S=SC;for(int j=0;j<ny;j++)for(int i=0;i<nx;i++)G(i,j,k)=map(v(lo.x+i*st,lo.y+j*st,lo.z+k*st)).d;}
 int*ix=malloc(sizeof(int)*nx*ny*nz);memset(ix,-1,sizeof(int)*nx*ny*nz);int nv=0,ni=0;V*P=malloc(sizeof(V)*6000000);unsigned*I=malloc(4*40000000);
 for(int k=0;k<nz-1;k++)for(int j=0;j<ny-1;j++)for(int i=0;i<nx-1;i++){float c[8];int m=0;for(int q=0;q<8;q++){c[q]=G(i+(q&1),j+(q>>1&1),k+(q>>2&1));if(c[q]<0)m|=1<<q;}if(m==0||m==255)continue;V a=v(0,0,0);int n=0;for(int e=0;e<8;e++)for(int b=1;b<8;b<<=1)if(!(e&b)){int f2=e|b;if((c[e]<0)!=(c[f2]<0)){float t=c[e]/(c[e]-c[f2]);a.x+=(e&1)+(b==1?t:0);a.y+=(e>>1&1)+(b==2?t:0);a.z+=(e>>2&1)+(b==4?t:0);n++;}}
  P[nv]=v(lo.x+(i+a.x/n)*st,lo.y+(j+a.y/n)*st,lo.z+(k+a.z/n)*st);ix[(k*ny+j)*nx+i]=nv++;}
 #define X(i,j,k) ix[((k)*ny+(j))*nx+(i)]
 #define Q(a,b,c,d,f) {int A=a,B=b,C=c,D=d;if(A>=0&&B>=0&&C>=0&&D>=0){if(f){int T=B;B=D;D=T;}I[ni++]=A;I[ni++]=B;I[ni++]=C;I[ni++]=A;I[ni++]=C;I[ni++]=D;}}
 for(int k=1;k<nz-1;k++)for(int j=1;j<ny-1;j++)for(int i=1;i<nx-1;i++){float a=G(i,j,k);if((a<0)!=(G(i+1,j,k)<0))Q(X(i,j-1,k-1),X(i,j,k-1),X(i,j,k),X(i,j-1,k),a>=0);if((a<0)!=(G(i,j+1,k)<0))Q(X(i-1,j,k-1),X(i-1,j,k),X(i,j,k),X(i,j,k-1),a>=0);if((a<0)!=(G(i,j,k+1)<0))Q(X(i-1,j-1,k),X(i,j-1,k),X(i,j,k),X(i-1,j,k),a>=0);}
 char fn[300];sprintf(fn,"%s/%s.mesh",out,name);FILE*F=fopen(fn,"wb");int hd[2]={nv,ni};fwrite(hd,4,2,F);short*ps=malloc(nv*6);signed char*nn=malloc(nv*3);unsigned char*cc=malloc(nv*4);
 #pragma omp parallel for
 for(int i=0;i<nv;i++){S=SC;V p=P[i];for(int k=0;k<3;k++){V n=grad(p);p=sub(p,mul(n,map(p).d*.7f));}V n=grad(p);R r=map(p);GAP=r.r2-r.r1;V c=colour(r.id,SRC,n);float ao=1;for(int k=1;k<=4;k++){float hh=k*k*.6f;ao-=fmaxf(0,hh-map(add(p,mul(n,hh))).d)*.24f/hh;}c=mul(c,cl(ao,.3f,1));ps[i*3]=p.x*100;ps[i*3+1]=p.y*100;ps[i*3+2]=p.z*100;nn[i*3]=n.x*127;nn[i*3+1]=n.y*127;nn[i*3+2]=n.z*127;cc[i*4]=255*powf(cl(c.x,0,1),1/2.2f);cc[i*4+1]=255*powf(cl(c.y,0,1),1/2.2f);cc[i*4+2]=255*powf(cl(c.z,0,1),1/2.2f);cc[i*4+3]=r.id;}
 fwrite(I,4,ni,F);fwrite(ps,2,nv*3,F);fwrite(nn,1,nv*3,F);fwrite(cc,1,nv*4,F);fclose(F);printf("mesh %s v %d t %d\n",name,nv,ni/3);}
#define B(i) (1u<<(i))
// One picture's worth of the scene as a fine mesh for tools/film.py: only what the camera sees, with each point's resting place so the surface travels with the meat.
static void film(const char*out,Shot sh,float cells){FILMING=1;MESH=1;Scene SC=sh.s;S=SC;V f=norm(sh.dir),rt,up,ur=sh.up;rt=norm(v(f.y*ur.z-f.z*ur.y,f.z*ur.x-f.x*ur.z,f.x*ur.y-f.y*ur.x));up=v(rt.y*f.z-rt.z*f.y,rt.z*f.x-rt.x*f.z,rt.x*f.y-rt.y*f.x);
 SPLAY=SC.skin&&f.y>.9f;POSED=SC.skin&&!SC.open&&!SC.limb&&f.z>.9f;float st=sh.w/cells,hw=sh.w*.5f+5,hh=sh.w*.375f+5;
 V lo=v(-110,BARE?-40:-1.5f,-62),hi=v(BARE?112:72,168,BARE?40:34);
 if(SPLAY){lo.z=-76;hi.z=76;}
 #define AX(m) {float e=fabsf(rt.m)*hw+fabsf(up.m)*hh+fabsf(f.m)*90;lo.m=fmaxf(lo.m,sh.c.m-e);hi.m=fminf(hi.m,sh.c.m+e);}
 AX(x)AX(y)AX(z)
 enum{BK=8};int nx=((int)((hi.x-lo.x)/st/BK)+1)*BK,ny=((int)((hi.y-lo.y)/st/BK)+1)*BK,nz=((int)((hi.z-lo.z)/st/BK)+1)*BK;float*g=malloc(sizeof(float)*(size_t)nx*ny*nz);
 #define G2(i,j,k) g[((size_t)(k)*ny+(j))*nx+(i)]
 #pragma omp parallel for schedule(dynamic,1) collapse(2)
 for(int K0=0;K0<nz;K0+=BK)for(int J0=0;J0<ny;J0+=BK){S=SC;for(int I0=0;I0<nx;I0+=BK){V c=v(lo.x+(I0+3.5f)*st,lo.y+(J0+3.5f)*st,lo.z+(K0+3.5f)*st);float d=map(c).d;V q=sub(c,sh.c);int far=fabsf(dot(q,rt))>hw+4*st||fabsf(dot(q,up))>hh+4*st;
  if(far||fabsf(d)*.5f>st*7.2f){float w=far?9:d;for(int k=0;k<BK;k++)for(int j=0;j<BK;j++)for(int i=0;i<BK;i++)G2(I0+i,J0+j,K0+k)=w;}
  else for(int k=0;k<BK;k++)for(int j=0;j<BK;j++)for(int i=0;i<BK;i++)G2(I0+i,J0+j,K0+k)=map(v(lo.x+(I0+i)*st,lo.y+(J0+j)*st,lo.z+(K0+k)*st)).d;}}
 int*ix=malloc(sizeof(int)*(size_t)nx*ny*nz);memset(ix,-1,sizeof(int)*(size_t)nx*ny*nz);int nv=0,ni=0;V*P=malloc(sizeof(V)*6000000);unsigned*I=malloc(4*40000000l);
 for(int k=0;k<nz-1;k++)for(int j=0;j<ny-1;j++)for(int i=0;i<nx-1;i++){float c[8];int m=0;for(int q=0;q<8;q++){c[q]=G2(i+(q&1),j+(q>>1&1),k+(q>>2&1));if(c[q]<0)m|=1<<q;}if(m==0||m==255||nv>5999990)continue;V a=v(0,0,0);int n=0;for(int e=0;e<8;e++)for(int b=1;b<8;b<<=1)if(!(e&b)){int f2=e|b;if((c[e]<0)!=(c[f2]<0)){float t=c[e]/(c[e]-c[f2]);a.x+=(e&1)+(b==1?t:0);a.y+=(e>>1&1)+(b==2?t:0);a.z+=(e>>2&1)+(b==4?t:0);n++;}}
  P[nv]=v(lo.x+(i+a.x/n)*st,lo.y+(j+a.y/n)*st,lo.z+(k+a.z/n)*st);ix[((size_t)k*ny+j)*nx+i]=nv++;}
 #define X2(i,j,k) ix[((size_t)(k)*ny+(j))*nx+(i)]
 for(int k=1;k<nz-1;k++)for(int j=1;j<ny-1;j++)for(int i=1;i<nx-1;i++){float a=G2(i,j,k);if((a<0)!=(G2(i+1,j,k)<0))Q(X2(i,j-1,k-1),X2(i,j,k-1),X2(i,j,k),X2(i,j-1,k),a>=0);if((a<0)!=(G2(i,j+1,k)<0))Q(X2(i-1,j,k-1),X2(i-1,j,k),X2(i,j,k),X2(i,j,k-1),a>=0);if((a<0)!=(G2(i,j,k+1)<0))Q(X2(i-1,j-1,k),X2(i,j-1,k),X2(i,j,k),X2(i-1,j,k),a>=0);}
 float*o=malloc(nv*24l);unsigned char*cc=malloc(nv*4l);
 #pragma omp parallel for schedule(dynamic,256)
 for(int i=0;i<nv;i++){S=SC;V p=P[i],p0=p;for(int k=0;k<2;k++){V n=grad(p);float d=cl(map(p).d,-st,st);p=sub(p,mul(n,d*.7f));}if(len(sub(p,p0))>st*1.2f)p=p0;V n=grad(p);R r=map(p);GAP=r.r2-r.r1;V s0=SRC;V c=colour(r.id,s0,n);float ao=1;for(int k=1;k<=4;k++){float hq=k*k*.6f;ao-=fmaxf(0,hq-map(add(p,mul(n,hq))).d)*.24f/hq;}if(BEAR)ao=.62f+.38f*ao;c=mul(c,cl(ao,.3f,1));o[i*6]=p.x;o[i*6+1]=p.y;o[i*6+2]=p.z;o[i*6+3]=s0.x;o[i*6+4]=s0.y;o[i*6+5]=s0.z;cc[i*4]=255*powf(cl(c.x,0,1),1/2.2f);cc[i*4+1]=255*powf(cl(c.y,0,1),1/2.2f);cc[i*4+2]=255*powf(cl(c.z,0,1),1/2.2f);cc[i*4+3]=r.id;}
 // Drop loose crumbs of meat that belong to nothing.
 {int*pa=malloc(nv*4l),*sz=calloc(nv,4);for(int i=0;i<nv;i++)pa[i]=i;
  #define ROOT(z) ({int r_=(z);while(pa[r_]!=r_){pa[r_]=pa[pa[r_]];r_=pa[r_];}r_;})
  for(int i=0;i<ni;i+=3){int r0=ROOT(I[i]);for(int k=1;k<3;k++){int r1=ROOT(I[i+k]);if(r1!=r0)pa[r1]=r0;}}for(int i=0;i<nv;i++)sz[ROOT(i)]++;
  float lim=1500*(cells/430)*(cells/430);int n2=0;for(int i=0;i<ni;i+=3){int id=cc[I[i]*4+3];if(id>=NECK&&id<=TENDER&&sz[ROOT(I[i])]<lim)continue;for(int k=0;k<3;k++)I[n2+k]=I[i+k];n2+=3;}ni=n2;free(pa);free(sz);}
 char fn[300],tm[320];sprintf(fn,"%s/%s.film",out,sh.name);sprintf(tm,"%s.part",fn);FILE*F=fopen(tm,"wb");int hd[2]={nv,ni};float cam[10]={f.x,f.y,f.z,up.x,up.y,up.z,sh.c.x,sh.c.y,sh.c.z,sh.w};fwrite(hd,4,2,F);fwrite(cam,4,10,F);fwrite(I,4,ni,F);fwrite(o,24,nv,F);fwrite(cc,4,nv,F);fclose(F);rename(tm,fn);printf("%s v %d t %d\n",sh.name,nv,ni/3);fflush(stdout);free(g);free(ix);free(P);free(I);free(o);free(cc);MESH=0;}
int main(int c,char**a){{const char*e=getenv("SPECIES");if(e){for(int i=0;i<NSP;i++)if(!strcmp(SPS[i].n,e))SP=i;for(int i=1;i<NVR;i++)if(!strcmp(VSP[i].n,e)){VR=i;SP=VB[i];}SX=VR?VSP+VR:SPS+SP;BP=VR?VBD+VR:BDS+SP;}e=getenv("SEX");FEM=e&&*e=='f';MAL=e&&*e=='m';e=getenv("FLAT");if(e)BODY=0;e=getenv("GRAZE");if(e)GRZ=atof(e);}const char*o=a[1];const char*only=c>2?a[2]:0;float q=c>3?atof(a[3]):1;
 Scene skin={1,0,0,0,0,0,999},mus={0,1,1,0,0,0,999},bone={0,0,1,0,0,0,999},org={0,0,1,1,0,0,999};
 Scene opn={1,0,0,1,1,0,999},gutted={1,0,0,0,1,0,999},half={1,1,1,0,0,0,-6};
 V side=v(0,0,1),up=v(0,1,0),C=v(-8,78,0);
 #define M(x) ({Scene s=mus;s.off=x;s;})
 unsigned hind=B(SILVER)|B(KNUCKLE)|B(TOPSIDE)|B(HSHANK)|B(RUMP);(void)hind;
 // seen from the deer's left side the head points left: look along +z from -z
 {const char*e=getenv("BARE");if(e){BARE=1;OFFM=atoi(e);}e=getenv("ONLY");if(e){BARE=1;ONLYK=atoi(e);}}
 V dD=VR==CROC?v(.10f,-1,.62f):BIRD&&VR!=EMU?v(0,1,.32f):VR==ROO&&BARE?v(.10f,-.75f,1):side,dU=BIRD&&VR!=EMU?v(0,0,1):up,dC=VR==CROC?v(27,13,0):VR==EMU?v(6,80,0):VR==ROO?v(30,65,0):v(-2,-3,0);float dW=VR==CROC?172:VR==EMU?122:VR==ROO?160:108;
 {const char*e=getenv("DIR");if(e)sscanf(e,"%f %f %f",&dD.x,&dD.y,&dD.z);if(e){dC=v(-14,81.5f,0);dW=221;if(getenv("CLOSE")){dC=v(SP==PIG?-66:-78,SP==PIG?84:92,0);dW=66;}if(fabsf(dD.y)>.9f)dU=v(0,0,1);}}
 Shot sh[]={{"dress",skin,dD,dU,dC,dW},{"skin",skin,side,up,v(-14,81.5f,0),221},{"meat",mus,side,up,v(-5,74,0),132},{"bones",bone,side,up,v(-16,66,0),158},{"organs",org,side,up,v(-16,66,0),158},
 {"w_pipe",(Scene){0,0,1,1,0,0,999,0,NOFORE},side,up,v(-44,92,0),84},{"belly",skin,v(0,1,0),v(0,0,1),v(-14,60,0),158},{"opened",opn,v(0,1,0),v(0,0,1),v(-14,60,0),158},{"gutted",gutted,v(0,1,0),v(0,0,1),v(-14,60,0),158},
 {"skinning",half,side,up,v(-14,81.5f,0),221},
 {"noshoulder",M(B(SHOULDER)|B(FSHANK)),side,up,v(-5,74,0),132},{"noloin",M(B(SHOULDER)|B(FSHANK)|B(BACKSTRAP)),side,up,v(-5,74,0),132},{"noneck",M(B(SHOULDER)|B(FSHANK)|B(BACKSTRAP)|B(NECK)),side,up,v(-5,74,0),132},{"hind",M(B(SHOULDER)|B(FSHANK)|B(BACKSTRAP)|B(NECK)|B(RIBS)|B(FLANK)|B(TENDER)),side,up,v(-5,74,0),132},
 {"back",mus,v(0,-1,0),v(0,0,-1),v(-5,74,0),132},{"haunch",mus,side,up,v(41,73,0),74},{"haunchin",(Scene){0,1,1,0,0,B(RIBS)|B(FLANK)|B(BACKSTRAP)|B(NECK)|B(SHOULDER)|B(FSHANK)|B(TENDER),999,1},side,up,v(41,73,0),74},{"shouldercu",mus,side,up,v(-37,70,0),80},
 // The course: each piece half off, then what is left, then the piece by itself.
 #define L(O,LB,NR,MV,ML,T,PV,RT,RX) (Scene){0,1,1,0,0,O,999,0,LB,NR,MV,ML,T,PV,RT,RX}
 #define FQ (B(SHOULDER)|B(FSHANK))
 #define HQ (B(SILVER)|B(KNUCKLE)|B(TOPSIDE)|B(HSHANK)|B(RUMP))
 #define DLOW norm(v(.42f,.62f,.66f))
 #define DTOP norm(v(.10f,-.80f,.60f))
 #undef BL
 #define BL (B(BACKSTRAP)|FQ)
 {"r_bung",(Scene){1,0,0,0,0,0,999,0,TAILUP},norm(v(-.80f,.34f,.50f)),up,v(48,82,0),62},
 {"k_1",(Scene){1,1,1,0,0,0,26},side,up,v(-14,81.5f,0),221},{"k_3",(Scene){1,1,1,0,0,0,-34},side,up,v(-14,81.5f,0),221},
 {"a_low",L(0,0,0,0,0,v(0,0,0),v(0,0,0),0,0),DLOW,up,v(-30,70,-6),84},
 {"a_low2",L(0,0,0,FQ,FORE,v(-3,5,-7),v(-30,92,-9),.05f,.42f),DLOW,up,v(-30,70,-6),84},
 {"a_top",L(0,0,0,FQ,FORE,v(-3,3,-6),v(-30,92,-9),.05f,.36f),DTOP,up,v(-26,84,-6),92},
 {"w_meat",(Scene){1,1,1,0,0,0,-64},side,up,v(-14,81.5f,0),221},{"w_nosh",(Scene){1,1,1,0,0,FQ,-64},side,up,v(-14,81.5f,0),221},{"w_noloin",(Scene){1,1,1,0,0,FQ|B(BACKSTRAP),-64},side,up,v(-14,81.5f,0),221},
 {"c_shoulder",L(0,0,0,FQ,FORE,v(-13,-9,-14),v(-34,94,-9),.30f,0),side,up,v(-5,74,0),132},
 {"b_top",L(FQ,0,0,0,0,v(0,0,0),v(0,0,0),0,0),v(0,-1,0),v(0,0,-1),v(2,74,0),104},
 {"b_top2",L(FQ,0,0,B(BACKSTRAP),NOBONE,v(0,1.5f,-7),v(4,99,-4),.03f,0),v(0,-1,0),v(0,0,-1),v(2,74,0),104},
 {"b_side2",L(FQ,0,0,B(BACKSTRAP),NOBONE,v(0,-1,-5),v(34,99,-4),-.16f,0),side,up,v(2,88,0),104},
 {"c_loin",L(FQ,0,0,B(BACKSTRAP),NOBONE,v(1,9,-8),v(-28,99,-4),.13f,0),side,up,v(-5,74,0),132},
 {"t_low",L(FQ|B(FLANK)|HQ,NOHIND,0,0,0,v(0,0,0),v(0,0,0),0,0),norm(v(-.06f,.97f,.22f)),v(0,0,1),v(20,88,0),62},
 {"t_low2",L(FQ|B(FLANK)|HQ,NOHIND,0,B(TENDER),NOBONE,v(-2,-8,-3),v(38,91,-4),-.16f,0),norm(v(-.06f,.97f,.22f)),v(0,0,1),v(20,88,0),62},
 {"n_low",L(BL,0,0,0,0,v(0,0,0),v(0,0,0),0,0),norm(v(.30f,.75f,.58f)),up,v(-46,82,0),72},
 {"n_far",L(BL,0,0,0,0,v(0,0,0),v(0,0,0),0,0),v(0,0,-1),up,v(-34,86,0),92},
 {"c_neck",L(BL,0,0,B(NECK),NECKB,v(-9,-3,-4),v(-46,90,0),.12f,0),side,up,v(-5,74,0),132},
 {"f_top",L(BL|B(NECK),0,0,B(FLANK),NOBONE,v(1,-3,-6),v(20,64,-10),0,-.45f),side,up,v(14,76,0),84},
 {"c_flank",L(BL|B(NECK),0,0,B(FLANK),NOBONE,v(1,-17,-14),v(20,80,-10),-.10f,0),side,up,v(-5,74,0),132},
 {"c_rib0",L(BL|B(NECK)|B(FLANK),KEEP,0,0,0,v(0,0,0),v(0,0,0),0,0),side,up,v(-5,74,0),132},
 {"c_ribs",L(BL|B(NECK)|B(FLANK),KEEP,0,B(RIBS),NOBONE,v(-3,-22,-14),v(-20,80,-10),.06f,0),side,up,v(-5,74,0),132},
 {"q_side",L(BL|B(NECK)|B(FLANK)|B(RIBS)|B(TENDER),KEEP,0,0,0,v(0,0,0),v(0,0,0),0,0),side,up,v(-5,74,0),132},
 {"q_low",L(BL|B(NECK)|B(FLANK)|B(RIBS)|B(TENDER),KEEP,0,0,0,v(0,0,0),v(0,0,0),0,0),norm(v(-.62f,.55f,.56f)),up,v(42,80,0),78},
 {"q_in",L(~HQ,0,1,0,0,v(0,0,0),v(0,0,0),0,0),norm(v(.05f,.50f,-.86f)),up,v(42,78,-6),70},
 {"q_in2",L(~HQ,0,1,HQ,HIND,v(1,-5,-5),v(44,92,-9),-.06f,.30f),norm(v(.05f,.50f,-.86f)),up,v(42,78,-8),74},
 {"c_haunch",L(BL|B(NECK)|B(FLANK)|B(RIBS)|B(TENDER),KEEP,0,HQ,HIND,v(4,-15,-14),v(45,86,-9),-.22f,0),side,up,v(-5,74,0),132},
 {"s_in",L(~FQ,FORE,1,0,0,v(0,0,0),v(0,0,0),0,0),v(0,0,-1),up,v(-36,68,0),92},
 {"h_front",L(~HQ|B(TOPSIDE)|B(RUMP),HIND,1,0,0,v(0,0,0),v(0,0,0),0,0),norm(v(.86f,0,.5f)),up,v(40,68,-9),70},
 {"h_knee",L(~HQ,HIND,1,0,0,v(0,0,0),v(0,0,0),0,0),side,up,v(42,56,0),46},{"h_knee2",L(~HQ,HIND,1,0,0,v(0,0,0),v(0,0,0),0,0),v(0,0,-1),up,v(42,56,0),46},
 {"h_out",L(~HQ,HIND,1,0,0,v(0,0,0),v(0,0,0),0,0),side,up,v(41,70,0),78},
 {"h_in",L(~HQ,HIND,1,0,0,v(0,0,0),v(0,0,0),0,0),v(0,0,-1),up,v(41,70,0),78},
 {"h_top",L(~HQ,HIND,1,B(TOPSIDE),NOBONE,v(-13,-5,-1),v(43,72,-5),.22f,0),v(0,0,-1),up,v(41,70,0),78},
 {"h_in2",L(~HQ|B(TOPSIDE),HIND,1,0,0,v(0,0,0),v(0,0,0),0,0),v(0,0,-1),up,v(41,70,0),78},
 {"h_rump",L(~HQ|B(TOPSIDE),HIND,1,B(RUMP),NOBONE,v(-6,8,-8),v(45,88,-9),.16f,0),side,up,v(41,73,0),82},
 {"h_out2",L(~HQ|B(TOPSIDE)|B(RUMP),HIND,1,0,0,v(0,0,0),v(0,0,0),0,0),side,up,v(41,70,0),78},
 {"h_knuckle",L(~HQ|B(TOPSIDE)|B(RUMP),HIND,1,B(KNUCKLE),NOBONE,v(-14,-1,-6),v(33,63,-10),.16f,0),side,up,v(38,70,0),82},
 {"h_out3",L(~HQ|B(TOPSIDE)|B(RUMP)|B(KNUCKLE),HIND,1,0,0,v(0,0,0),v(0,0,0),0,0),side,up,v(41,70,0),78},
 {"h_silver",L(~HQ|B(TOPSIDE)|B(RUMP)|B(KNUCKLE),HIND,1,B(SILVER),NOBONE,v(12,2,-6),v(44,62,-10),-.20f,0),side,up,v(45,70,0),82},
 {"h_out4",L(~HQ|B(TOPSIDE)|B(RUMP)|B(KNUCKLE)|B(SILVER),HIND,1,0,0,v(0,0,0),v(0,0,0),0,0),side,up,v(41,70,0),78},
 {"s_out",L(~FQ,FORE,1,0,0,v(0,0,0),v(0,0,0),0,0),side,up,v(-36,68,0),92},
 {"s_shank",L(~FQ,FORE,1,B(FSHANK),NOBONE,v(-3,-7,-4),v(-35,56,-10),.12f,0),side,up,v(-36,68,0),92},
 {"s_out2",L(~B(SHOULDER),FORE|UPPER,1,0,0,v(0,0,0),v(0,0,0),0,0),side,up,v(-36,68,0),92},
 {"s_bone",L(~B(SHOULDER),FORE,1,B(SHOULDER),NOBONE,v(20,-4,-10),v(-35,76,-12),-.10f,0),side,up,v(-30,68,0),92},
 #define ONE(I) L(~(I),NOBONE,1,0,0,v(0,0,0),v(0,0,0),0,0)
 {"i_backstrap",ONE(B(BACKSTRAP)),side,up,v(2,99,0),84},{"i_tender",ONE(B(TENDER)),side,up,v(25,91.5f,0),46},{"i_rump",ONE(B(RUMP)),side,up,v(37,93,0),44},{"i_topside",ONE(B(TOPSIDE)),v(0,0,-1),up,v(43,72,0),52},
 {"i_silver",ONE(B(SILVER)),side,up,v(48,74,0),58},{"i_knuckle",ONE(B(KNUCKLE)),side,up,v(34,75,0),54},{"i_neck",L(~B(NECK),NECKB,0,0,0,v(0,0,0),v(0,0,0),0,0),side,up,v(-52,94,0),74},
 {"i_hshank",L(~B(HSHANK),NOBONE,1,0,0,v(0,0,0),v(0,0,0),0,0),side,up,v(44,54,0),40},{"i_fshank",ONE(B(FSHANK)),side,up,v(-35,47,0),46},{"i_flank",ONE(B(FLANK)),side,up,v(18,78,0),72},{"i_ribs",ONE(B(RIBS)),side,up,v(-19,78,0),84}};
 // Pulls: each one is a strip of frames between three poses, so the meat moves with your finger.
 typedef struct{V t;float rot,rx,bend,sx;V org;}K;typedef struct{const char*name;Scene s;V dir,up,c;float w;V piv,bd,ba;float bl;K k[3];}Seq;
 #define P(X,Y,Z,RO,RX,BE) {v(X,Y,Z),RO,RX,BE,999,v(0,0,0)}
 #define HD(X) {v(0,0,0),0,0,0,X,v(0,0,0)}
 #define OG(X,Y,Z) {v(0,0,0),0,0,0,999,v(X,Y,Z)}
 #define LQ(O,LB,NR,MV,ML) L(O,LB,NR,MV,ML,v(0,0,0),v(0,0,0),0,0)
 #define ND v(0,0,0),v(1,0,0),1
 #define CARC (BL|B(NECK)|B(FLANK))
 Scene bungS={1,0,0,0,0,0,999,0,TAILUP};V OB=norm(v(-.10f,-.42f,.90f));
 Seq sq[]={
 {"p_bung",bungS,norm(v(-.80f,.34f,.50f)),up,v(48,82,0),62,v(0,0,0),ND,{OG(.1f,0,0),OG(4,-2,0),OG(9,-7,0)}},
 {"p_gut",opn,up,v(0,0,-1),v(0,0,0),0,v(0,0,0),ND,{OG(0,0,0),OG(12,-30,0),OG(66,-46,0)}},
 {"p_hide1",half,side,up,v(-14,81.5f,0),221,v(0,0,0),ND,{HD(66),HD(44),HD(26)}},
 {"p_hide2",half,side,up,v(-14,81.5f,0),221,v(0,0,0),ND,{HD(26),HD(-6),HD(-34)}},
 {"p_arm",LQ(0,0,0,FQ,FORE),DLOW,up,v(-30,70,-6),84,v(-30,92,-9),ND,{P(0,0,0,0,0,0),P(-1,2,-3,.02f,.20f,0),P(-3,5,-7,.05f,.42f,0)}},
 {"p_shoulder",LQ(0,0,0,FQ,FORE),DTOP,up,v(-22,80,-10),108,v(-30,92,-9),ND,{P(-3,3,-6,.05f,.36f,0),P(-7,-1,-17,.12f,.30f,0),P(-10,-10,-30,.22f,.2f,0)}},
 {"p_loin1",LQ(FQ,0,0,B(BACKSTRAP),NOBONE),side,up,v(2,88,0),104,v(36,99,-4),v(0,1,-.3f),v(-1,0,0),64,{P(0,0,0,0,0,0),P(0,0,-1,0,0,7),P(0,0,-2,0,0,15)}},
 {"p_loin2",LQ(FQ,0,0,B(BACKSTRAP),NOBONE),side,up,v(2,92,0),112,v(36,99,-4),v(0,1,-.3f),v(-1,0,0),64,{P(0,0,-2,0,0,15),P(2,8,-6,-.02f,0,8),P(2,17,-10,.04f,0,0)}},
 {"p_tender",LQ(FQ|B(FLANK)|HQ,NOHIND,0,B(TENDER),NOBONE),norm(v(-.06f,.97f,.22f)),v(0,0,1),v(20,88,0),62,v(10,92,-4),v(0,-.5f,-.85f),v(1,0,0),32,{P(0,0,0,0,0,0),P(0,0,0,0,0,11),P(-1,-10,-11,0,0,2)}},
 {"p_neckbend",LQ(BL,0,0,B(NECK),NECKB),side,up,v(-26,84,0),96,v(-46,90,0),ND,{P(0,0,0,0,0,0),P(0,0,0,.30f,0,0),P(0,0,0,-.14f,0,0)}},
 {"p_neck",LQ(BL,0,0,B(NECK),NECKB),side,up,v(-26,84,0),104,v(-46,90,0),ND,{P(0,0,0,0,0,0),P(-3,-2,0,.14f,0,0),P(-13,-7,-4,.24f,0,0)}},
 {"p_flank",LQ(BL|B(NECK),0,0,B(FLANK),NOBONE),OB,up,v(12,70,0),92,v(20,62,-13),ND,{P(0,0,0,0,0,0),P(0,-1,-2,0,-.95f,0),P(1,-15,-10,0,-1.05f,0)}},
 {"p_ribs",LQ(CARC,KEEP,0,B(RIBS),NOBONE),OB,up,v(-14,64,0),108,v(-20,62,-10),ND,{P(0,0,0,0,0,0),P(0,-1,-3,0,-.80f,0),P(0,-20,-10,0,-.85f,0)}},
 {"p_hip",LQ(~HQ,0,1,HQ,HIND),norm(v(.05f,.50f,-.86f)),up,v(42,78,-8),74,v(44,92,-9),ND,{P(0,0,0,0,0,0),P(0,-2,-2,-.03f,.15f,0),P(1,-5,-5,-.06f,.30f,0)}},
 {"p_haunch",LQ(CARC|B(RIBS)|B(TENDER),KEEP,0,HQ,HIND),norm(v(-.30f,-.18f,.93f)),up,v(30,68,0),134,v(45,86,-9),ND,{P(0,0,0,0,0,0),P(3,-6,-8,-.10f,.1f,0),P(10,-22,-18,-.22f,.1f,0)}},
 {"p_topside",LQ(~HQ,HIND,1,B(TOPSIDE),NOBONE),v(0,0,-1),up,v(43,70,0),88,v(43,72,-5),ND,{P(0,0,0,0,0,0),P(5,-1,2,-.10f,0,0),P(11,-3,2,-.22f,0,0)}},
 {"p_topside2",LQ(~HQ,HIND,1,B(TOPSIDE),NOBONE),v(0,0,-1),up,v(48,70,0),96,v(43,72,-5),ND,{P(11,-3,2,-.22f,0,0),P(18,-3,3,-.24f,0,0),P(27,-4,3,-.26f,0,0)}},
 {"p_rump",LQ(~HQ|B(TOPSIDE),HIND,1,B(RUMP),NOBONE),side,up,v(41,76,0),92,v(48,90,-9),ND,{P(0,0,0,0,0,0),P(0,3,-6,-.20f,0,0),P(-3,14,-9,-.12f,0,0)}},
 {"p_knuckle",LQ(~HQ|B(TOPSIDE)|B(RUMP),HIND,1,B(KNUCKLE),NOBONE),side,up,v(36,70,0),92,v(37,91,-10),ND,{P(0,0,0,0,0,0),P(-3,1,-5,-.40f,0,0),P(-19,0,-8,-.30f,0,0)}},
 {"p_silver",LQ(~HQ|B(TOPSIDE)|B(RUMP)|B(KNUCKLE),HIND,1,B(SILVER),NOBONE),side,up,v(48,70,0),96,v(50,90,-10),ND,{P(0,0,0,0,0,0),P(3,1,-5,.32f,0,0),P(17,1,-8,.26f,0,0)}},
 {"p_knee",LQ(~B(HSHANK),HIND,1,B(HSHANK),HIND|LOWER),side,up,v(42,62,0),72,v(33,60.5f,-10),ND,{P(0,0,0,0,0,0),P(0,0,0,.42f,0,0),P(0,0,0,-.22f,0,0)}},
 {"p_hshank",LQ(~B(HSHANK),HIND,1,B(HSHANK),HIND|LOWER),side,up,v(43,60,0),78,v(33,60.5f,-10),ND,{P(0,0,0,0,0,0),P(2,-5,-3,.12f,0,0),P(7,-13,-5,.18f,0,0)}},
 {"p_elbow",LQ(~FQ,FORE,1,B(FSHANK),FORE|LOWER),side,up,v(-36,68,0),92,v(-34,58,-10),ND,{P(0,0,0,0,0,0),P(0,0,0,-.60f,0,0),P(0,0,0,.12f,0,0)}},
 {"p_fshank",LQ(~FQ,FORE,1,B(FSHANK),FORE|LOWER),side,up,v(-36,64,0),100,v(-34,58,-10),ND,{P(0,0,0,0,0,0),P(-1,-5,-3,-.10f,0,0),P(-3,-15,-5,-.14f,0,0)}},
 {"p_bone",LQ(~B(SHOULDER),FORE|UPPER,1,B(SHOULDER),NOBONE),side,up,v(-28,76,0),92,v(-24,92,-12),ND,{P(0,0,0,0,0,0),P(5,0,-6,.24f,0,0),P(22,-1,-10,.10f,0,0)}}};
 // Camera and what is still on the deer, for every picture. The app turns the 3D model to match.
 #define PV(N,E,D,U,C,Wd) printf("{\"n\":\"%s\",\"d\":[%.3f,%.3f,%.3f],\"u\":[%.3f,%.3f,%.3f],\"c\":[%g,%g,%g],\"w\":%g,\"skin\":%d,\"meat\":%d,\"org\":%d,\"open\":%d,\"off\":%u,\"sx\":%g,\"limb\":%d,\"near\":%d}\n",N,norm(D).x,norm(D).y,norm(D).z,(U).x,(U).y,(U).z,(C).x,(C).y,(C).z,Wd,(E).skin,(E).muscle,(E).organs,(E).open,(E).off,(E).skinx,(E).limb,(E).near);
 if(only&&!strcmp(only,"views")){Shot*op=0;for(int i=0;i<(int)(sizeof sh/sizeof*sh);i++){Shot t=sh[i];if(!strcmp(t.name,"opened"))op=&sh[i];PV(t.name,t.s,t.dir,t.up,t.c,t.w)}for(int i=0;i<(int)(sizeof sq/sizeof*sq);i++){Seq z=sq[i];if(!z.w){z.dir=op->dir;z.up=op->up;z.c=op->c;z.w=op->w;}z.s.skinx=z.k[0].sx;PV(z.name,z.s,z.dir,z.up,z.c,z.w)}return 0;}
 // Carry points on the deer pictures over to this animal: reads "view x y" lines, writes "x y".
 if(only&&!strcmp(only,"map")){char n[60];float fx,fy;int sp=SP;while(scanf("%59s %f %f",n,&fx,&fy)==3){Scene e;V d,up2,cc;float w=0;for(int i=0;i<(int)(sizeof sh/sizeof*sh);i++)if(!strcmp(sh[i].name,n)){e=sh[i].s;d=sh[i].dir;up2=sh[i].up;cc=sh[i].c;w=sh[i].w;}
  for(int i=0;i<(int)(sizeof sq/sizeof*sq);i++)if(!strcmp(sq[i].name,n)){Seq z=sq[i];if(!z.w)for(int j=0;j<(int)(sizeof sh/sizeof*sh);j++)if(!strcmp(sh[j].name,"opened")){z.dir=sh[j].dir;z.up=sh[j].up;z.c=sh[j].c;z.w=sh[j].w;}e=z.s;K k=z.k[0];e.t=k.t;e.rot=k.rot;e.rx=k.rx;e.bend=k.bend;e.skinx=k.sx;e.org=k.org;e.piv=z.piv;e.bd=norm(z.bd);if(!(len(z.bd)>0))e.bd=v(0,1,0);e.ba=z.ba;e.bl=z.bl;d=z.dir;up2=z.up;cc=z.c;w=z.w;}
  if(!w){printf("%g %g\n",fx,fy);continue;}V f=norm(d),rt=norm(v(f.y*up2.z-f.z*up2.y,f.z*up2.x-f.x*up2.z,f.x*up2.y-f.y*up2.x)),uu=v(rt.y*f.z-rt.z*f.y,rt.z*f.x-rt.x*f.z,rt.x*f.y-rt.y*f.x);
  SP=0;BODY=0;S=e;float best=-1;for(int ring=0;ring<14&&best<0;ring++)for(int k=0;k<(ring?12:1)&&best<0;k++){V o2=add(add(add(cc,mul(rt,(fx-.5f)*w+ring*.8f*cosf(k*.5236f))),mul(uu,(.5f-fy)*w*.75f+ring*.8f*sinf(k*.5236f))),mul(f,-140));float t=0;for(int q=0;q<400&&t<280;q++){float g=map(add(o2,mul(f,t))).d;if(g<.04f){best=t;break;}t+=fmaxf(g*.6f,.03f);}}
  if(best<0)best=130;V P=add(add(add(add(cc,mul(rt,(fx-.5f)*w)),mul(uu,(.5f-fy)*w*.75f)),mul(f,-140)),mul(f,best)),Q=P;SP=sp;BODY=1;for(int q=0;q<400;q++)Q=sub(Q,mul(sub(warp(Q),P),.35f));V h=sub(Q,cc);printf("%.4f %.4f\n",dot(h,rt)/w+.5f,.5f-dot(h,uu)/(w*.75f));}return 0;}
 // Every cut and every group of bones as its own closed 3D piece.
 if(only&&!strcmp(only,"herd")){MESH=1;mesh(o,"herd",skin,OWNHEAD?.55f:.95f);return 0;}
 if(only&&!strcmp(only,"fine")){MESH=1;mesh(o,"f_skin",(Scene){1,0,0,0,0,0,999},.35f);mesh(o,"f_meat",(Scene){0,1,0,0,0,0,999},.3f);return 0;}
 if(only&&!strcmp(only,"parts")){MESH=1;char nm[20];for(int i=NECK;i<=TENDER;i++){sprintf(nm,"q%02d",i);mesh(o,nm,(Scene){0,1,0,0,0,~B(i),999},1.05f);}
  mesh(o,"q28",(Scene){0,1,1,0,0,~0u,999,0,NECKB},.6f);mesh(o,"q29",(Scene){0,1,1,0,0,~0u,999,0,HIND},.6f);mesh(o,"q30",(Scene){0,1,1,0,0,~0u,999,0,FORE},.6f);mesh(o,"q13",(Scene){0,1,1,0,0,~0u,999,0,NOFORE|NOHIND|KEEP},.6f);
   // the same legs on one side only, whole
  int leg[]={2,3,6,8,9,10,11};for(int k=0;k<7;k++){sprintf(nm,"n%02d",leg[k]);mesh(o,nm,(Scene){0,1,0,0,0,~B(leg[k]),999,0,0,1},1.05f);}mesh(o,"n29",(Scene){0,1,1,0,0,~0u,999,0,HIND,1},.6f);mesh(o,"n30",(Scene){0,1,1,0,0,~0u,999,0,FORE,1},.6f);
  mesh(o,"q31",(Scene){1,0,0,0,0,0,-64},1.3f);SPLAY=1;mesh(o,"open",(Scene){1,0,0,0,1,0,999},OWNHEAD?.55f:1.3f);mesh(o,"lay",(Scene){1,0,0,0,0,0,999},OWNHEAD?.55f:1.3f);SPLAY=0;return 0;}
 int nf=c>4?atoi(a[4]):0;if(nf){for(int i=0;i<(int)(sizeof sq/sizeof*sq);i++){Seq z=sq[i];if(only){char pat[80],hay[4000];sprintf(pat,",%s,",z.name);snprintf(hay,4000,",%s,",only);if(strcmp(only,"all")&&!strstr(hay,pat))continue;}
  if(!z.w)for(int j=0;j<(int)(sizeof sh/sizeof*sh);j++)if(!strcmp(sh[j].name,"opened")){z.dir=sh[j].dir;z.up=sh[j].up;z.c=sh[j].c;z.w=sh[j].w;}
  for(int f=0;f<nf;f++){float u=2.f*f/(nf-1);int h=u>=1;K A=z.k[h],Z=z.k[h+1];u-=h;
   #define I(M) (A.M+(Z.M-A.M)*u)
   #define IV(M) add(A.M,mul(sub(Z.M,A.M),u))
   Scene e=z.s;e.t=IV(t);e.rot=I(rot);e.rx=I(rx);e.bend=I(bend);e.skinx=I(sx);e.org=IV(org);e.piv=z.piv;e.bd=norm(z.bd);if(!(len(z.bd)>0))e.bd=v(0,1,0);e.ba=z.ba;e.bl=z.bl;
   char nm[60];sprintf(nm,"%s.%02d",z.name,f);Shot t={nm,e,z.dir,z.up,z.c,z.w};render(o,t,1280*q,960*q);}}
  return 0;}
 for(int i=0;i<(int)(sizeof sh/sizeof*sh);i++){if(only&&strcmp(only,"all")){char pat[80],hay[4000];sprintf(pat,",%s,",sh[i].name);snprintf(hay,4000,",%s,",only);if(!strstr(hay,pat)&&!(!strcmp(only,"course")&&sh[i].name[1]=='_'))continue;}Shot t=sh[i];int W=1280*q,H=960*q;render(o,t,W,H);}
 if(!only||!strcmp(only,"all")||!strcmp(only,"mesh")){MESH=1;mesh(o,"skin",skin,OWNHEAD?.38f:.95f);mesh(o,"meat",mus,.85f);mesh(o,"bones",bone,.55f);mesh(o,"organs",(Scene){0,0,0,1,0,0,999},1.0f);}
}
