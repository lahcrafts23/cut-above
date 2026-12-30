// Small game and fish for the Real job pictures. Borrows the maths, light and camera from deer.c.
// cc -O3 -ffast-math -fopenmp small.c -lm -o small && ./small outdir all .8
#define main deer_main
#include "deer.c"
#undef main
// What is showing: FUR coat on, SKX how far the skin is still on (x less than SKX), OPN belly open, INS insides still in, OFFP pieces gone, ONE one piece alone.
static int FUR=0,OPN=0,INS=0,OFFP=0,ONE=-1,HARE=0;static float SKX=-999;
static float rcone(V p,V a,V b,float r1,float r2,V sq){return cone(v(p.x,p.y*sq.y,p.z*sq.z),v(a.x,a.y*sq.y,a.z*sq.z),v(b.x,b.y*sq.y,b.z*sq.z),r1,r2);}
static float rabFore(V m){float d=ell(m,v(-25,5.5f,7.2f),v(9.5f,5.6f,3.6f));d=smin(d,cone(m,v(-31,2,9.0f),v(-37,-3,12.5f),4.6f,3.3f),4);return smin(d,cone(m,v(-37,-3,12.5f),v(-52,-3.4f,11.6f),3.1f,1.6f),2);}
static float rabHind(V m){float d=cone(m,v(24,1.5f,6.4f),v(37,-.5f,12.6f),8.6f,6.0f);d=smin(d,ell(m,v(33,2.5f,10.5f),v(9,6.6f,7.2f)),3);d=smin(d,cone(m,v(38,-.6f,12.8f),v(48,0,12.4f),5.2f,3.8f),3);return smin(d,cone(m,v(48,0,12.4f),v(59,.4f,11.6f),3.5f,1.7f),3);}
static float rabTrunk(V p,V m){float d=ell(p,v(-22,-.5f,0),v(20,10.4f,9.6f));d=smin(d,ell(p,v(2,-1.5f,0),v(22,8.8f,8.8f)),6);d=smin(d,cone(p,v(12,2,0),v(30,2.5f,0),8.0f,5.4f),5);d=smin(d,cone(p,v(-36,2,0),v(-50,3.6f,0),6.4f,4.4f),5);d=smin(d,cone(p,v(30,3,0),v(37,4,0),3.6f,1.8f),3);
 d=smin(d,cone(m,v(-16,7.6f,3.5f),v(24,7.2f,3.7f),3.6f,3.6f),1.6f);d=smin(d,cone(p,v(-18,8.6f,0),v(25,8.0f,0),1.5f,1.4f),2.2f);return d;}
static void rabbit(V p,R*r){V m=p;m.z=fabsf(p.z);float w=noise(mul(p,.35f))-.5f,skin=1e9f;
 float tr=rabTrunk(p,m),fo=rabFore(m),hi=rabHind(m);
 // ribs show as soft ridges on the side of the chest
 float rb=ss(-39,-33,p.x)*ss(-4,-9,p.x)*ss(3.0f,5.0f,m.z)*ss(8,4,p.y);float body=tr-.30f*rb*cosf((p.x+p.y*.45f)*2*M_PI/3.3f);
 float seam=-1e9f;(void)seam;float full=smin(smin(body,fo,1.5f),hi,2.4f);
 float slit=ell(p,v(7,-12,0),v(23,10.5f,6.6f)),hol=tr+1.3f;
 if(FUR||SKX>-900){ // the coat, loose and thick
  float a=smin(smin(ell(p,v(-21,-.5f,0),v(24,13.4f,13.4f)),ell(p,v(8,-1.6f,0),v(27,14.2f,16.2f)),8),ell(m,v(30,1,9),v(15,10.6f,12.0f)),6);
  a=smin(a,cone(p,v(-38,2,0),v(-52,3.5f,0),8.6f,6.6f),6);a=smin(a,cone(m,v(-32,0,9),v(-39,-3.4f,13),6.4f,4.6f),4);a=smin(a,cone(m,v(-39,-3.4f,13),v(-54,-4,12),4.4f,2.9f),3);a=smin(a,ell(m,v(-57,-4,12),v(4.4f,2.7f,3.1f)),2);
  a=smin(a,cone(m,v(40,0,12.6f),v(57,.4f,11.8f),6.0f,3.4f),4);a=smin(a,rcone(m,v(57,0,11.8f),v(76,-1.2f,12.8f),3.0f,2.6f,v(1,1,.86f)),3);
  a=smin(a,ell(p,v(41,6,0),v(6.4f,5.2f,4.6f)),2);
  float h=smin(ell(p,v(-60,3.8f,0),v(10,7.6f,7)),ell(p,v(-68.5f,1.6f,0),v(5.8f,5.0f,4.7f)),4);h=smin(h,ell(m,v(-65,.4f,3),v(5,4,3.4f)),2);a=smin(a,h,4);
  {V e0=v(-53.5f,7.2f,3.8f),e1=v(-67,11.5f,16.5f+(HARE?4:0)),ax=norm(sub(e1,e0)),q=sub(m,e0);float t=dot(q,ax),L=len(sub(e1,e0)),k=cl(t/L,0,1);V o=sub(q,mul(ax,t));V nn=norm(v(-.34f,.90f,-.25f)),sd=norm(v(ax.y*nn.z-ax.z*nn.y,ax.z*nn.x-ax.x*nn.z,ax.x*nn.y-ax.y*nn.x));float wd=(1.6f+2.6f*sinf(M_PI*powf(k,.72f)*.92f+.10f)),th=.85f;float e=(hypotf(dot(o,sd)/wd,dot(o,nn)/th)-1)*th;e=smax(e,fmaxf(-t-1,t-L),.8f);e=smax(e,-(hypotf(dot(o,sd)/(wd*.66f),(dot(o,nn)+.95f)/.8f)-1)*.8f,.4f);a=smin(a,e,1.2f);}
  a=smin(a,smin(fo,hi,2)-1.5f,3);a-=.8f*(noise(mul(p,.42f))-.5f);skin=a;
  if(OPN){float c=-(slit-.9f);skin=smax(skin,c,.5f);if(skin<-1.3f&&0)skin=1e9f;skin=fmaxf(skin,-(full-.25f));}
  if(SKX>-900){ // skin pulled off as far as SKX, with a thick rolled edge turned inside out
   float edge=SKX+1.6f*sinf(p.z*.35f)+1.2f*(noise(v(p.y*.4f,p.z*.4f,3))-.5f);skin=smax(skin,p.x-edge,1.2f);float wob=.45f*sinf(p.x*.42f+3*noise(v(p.y*.14f,p.z*.14f,2)))+.5f*noise(v(p.x*.2f,p.y*.2f,p.z*.2f)),end=edge-31+2.2f*sinf(atan2f(p.y,p.z)*3+1),tube=smin(a,ell(p,v(-34,-1,0),v(17,12.5f,14.5f)),6)-1.9f+wob;float cf=smax(fabsf(tube)-.45f,fmaxf(p.x-edge-1.6f,end-p.x),.8f);cf=smin(cf,smax(fabsf(a+.2f)-.6f,fabsf(p.x-edge-1.0f)-1.6f,.6f),1.2f);
   u(r,cf,FAT,.3f);skin=fmaxf(skin,-(full-.3f));}
  u(r,skin,HIDE,0);
  if(SKX<-900||SKX>-50){u(r,len(sub(m,v(-61.4f,5.2f,6.1f)))-1.55f,EYE,0);u(r,ell(p,v(-73.8f,2.4f,0),v(1.3f,1.3f,1.7f)),NOSE,.3f);}
  if(SKX<-900&&!OPN)return;}
 // the meat
 float neckend=-49.5f-p.x;full=fmaxf(full,neckend);
 float inside=smin(ell(p,v(-20,-.6f,0),v(17.5f,8.4f,7.8f)),ell(p,v(6,-2.6f,0),v(23,7.4f,7.2f)),4);inside=smax(inside,p.y-(2.6f-.05f*p.z*p.z),1.2f);
 float d=full,cut=-1e9f;int cav=0;
 if(OPN){float c=-(OFFP||SKX>-900||!FUR?smax(slit,-1e9f,.1f):slit);d=smax(d,c,.6f);if(-inside>d-.2f&&!INS)cav=1;d=smax(d,-inside,.5f);}
 #define HX 25.f
 float gF=smax(fo-.9f,-(tr-.15f)*1.f,.8f),gH=smax(hi-1.3f,-ell(p,v(16,1,0),v(22,13,6.6f)),1.2f);
 float pc[6]={gF,gH,smax(p.x-17.5f,-3.5f-p.x,.3f),0,0,0};
 if(ONE>=0){float g=pc[ONE]+.18f*w;if(ONE==2){d=fmaxf(d,-(fo-2));d=fmaxf(d,-(hi-1));}cut=g;d=fmaxf(d,g);}
 else{if(OFFP&1){float g=-gF;cut=fmaxf(cut,g);d=fmaxf(d,g);}if(OFFP&2){float g=-gH;cut=fmaxf(cut,g);d=fmaxf(d,g);}if(OFFP&4){d=fmaxf(d,-pc[2]);cut=fmaxf(cut,-pc[2]);}}
 int id=cav&&-inside>=d-.3f?CAVITY:TOPSIDE;u(r,d+.05f*(noise(v(p.x*.5f,p.y*2.2f,p.z*2.2f))-.5f),id,0);
 // bone ends
 float bo=ONE==0||ONE==2||(OFFP&0)?1e9f:cone(m,v(56,.3f,11.8f),v(62,.5f,11.5f),1.5f,2.1f);if(OFFP&2)bo=1e9f;
 if(ONE==0||(ONE<0&&!(OFFP&1)))bo=fminf(bo,cone(m,v(-50,-3.3f,11.7f),v(-54,-3.4f,11.6f),1.1f,1.5f));
 if(OFFP&2&&ONE<0)bo=fminf(bo,len(sub(m,v(24.5f,1.5f,4.6f)))-1.5f);if(ONE==1)bo=fminf(bo,len(sub(m,v(25,1.6f,7.2f)))-1.9f);
 if(ONE<0)bo=fminf(bo,cone(p,v(-46,3.4f,0),v(-51.0f,3.8f,0),1.7f,1.7f));if(ONE==2||OFFP&4){float sp=hypotf(p.y-4.4f,p.z)-1.9f;sp=smin(sp,smax(fabsf(p.y-3.4f)-.22f,fabsf(p.z)-3.0f,.3f),.8f);bo=fminf(bo,fmaxf(sp,ONE==2?fmaxf(p.x-18.0f,-4.0f-p.x):fmaxf(fminf(p.x+3.1f,17.1f-p.x),fmaxf(-20-p.x,p.x-30))));}
 u(r,bo,BONE,.25f);
 if(INS&&OPN){float g=1e9f; // stomach, gut and liver as they lie behind the ribs
  u(r,ell(p,v(-9,-5.4f,1.5f),v(5.4f,3.9f,6.2f)),LIVER,.3f);u(r,ell(p,v(-1.5f,-6.4f,-1.6f),v(6.2f,3.4f,4.6f)),RUMEN,.4f);
  V q=sub(p,v(10,-6.2f,0));g=ell(q,v(0,0,0),v(12,3.4f,6.4f));float co=.55f*(.5f+.5f*cosf(p.x*1.9f+2.6f*sinf(p.z*.75f)+1.4f*sinf(p.x*.5f)));u(r,g-co+.3f,GUT,.4f);}
}
static V small_colour(int id,V p,V n){float b=fbm(mul(p,.9f)),a=fbm(mul(p,.17f)),z=fabsf(p.z);V m=v(p.x,p.y,z);
 if(id==HIDE){V k=mx(v(.17f,.115f,.070f),v(.29f,.205f,.130f),ss(.35f,.66f,b));k=mx(k,v(.075f,.055f,.040f),ss(.5f,.72f,noise(mul(p,1.9f)))*.55f);if(HARE)k=mx(k,v(.30f,.17f,.075f),.45f);
  k=mx(k,v(.66f,.61f,.54f),ss(-3.5f,-8,p.y+1.2f*(a-.5f)*4)*ss(-46,-40,p.x)*ss(14,9,z)*ss(46,34,p.x));k=mx(k,v(.70f,.66f,.60f),ss(36,41,p.x)*ss(6.5f,4,z)*ss(9,3,p.y));k=mx(k,v(.36f,.25f,.16f),ss(-46,-52,p.x)*ss(10,12,z)*ss(2,-2,p.y)*.7f);k=mx(k,v(.60f,.54f,.46f),ss(-55,-60,p.x)*ss(1.0f,-3,p.y)*ss(7,5,z));
  if(z>7&&p.x<-54&&p.y>5)k=mx(k,v(.34f,.20f,.155f),ss(.2f,-.5f,n.y)*.75f);return k;}
 if(id==FAT)return mul(mx(v(.66f,.47f,.38f),v(.56f,.30f,.24f),ss(.4f,.7f,a)),.86f+.28f*b);
 if(id==CAVITY){V k=mx(v(.30f,.055f,.045f),v(.42f,.13f,.10f),ss(.35f,.7f,b));float rb=ss(.2f,.7f,cosf((p.x+p.y*.45f)*2*M_PI/3.3f))*ss(-3,-7,p.x);return mx(k,v(.60f,.38f,.31f),rb*.6f);}
 if(id==LIVER)return mul(v(.17f,.022f,.018f),.8f+.4f*b);if(id==RUMEN)return mul(v(.42f,.36f,.28f),.8f+.4f*b);if(id==GUT)return mul(mx(v(.40f,.31f,.23f),v(.34f,.24f,.20f),ss(.4f,.65f,a)),.8f+.4f*b);
 if(id==BONE)return mul(ONE==2?v(1.0f,.66f,.52f):v(.86f,.62f,.45f),.84f+.3f*b);if(id==EYE)return v(.02f,.012f,.008f);if(id==NOSE)return v(.30f,.16f,.13f);
 // pale, fine-grained meat with silvery sheets over the back and thin streaks of fat
 float fi=noise(v(p.x*.30f,p.y*2.6f,p.z*2.6f)),pi=noise(mul(p,2.4f));V dk=HARE?v(.20f,.024f,.022f):v(.36f,.135f,.095f),lt=HARE?v(.31f,.055f,.044f):v(.50f,.245f,.175f);V c=mx(dk,lt,ss(.25f,.75f,fi*.62f+b*.38f));
 float back=ss(4,7.5f,p.y)*ss(-22,-14,p.x)*ss(28,20,p.x);c=mx(c,HARE?v(.42f,.24f,.22f):v(.70f,.44f,.37f),back*(.25f+.4f*ss(.45f,.7f,fbm(v(p.x*.10f,p.y*.5f,p.z*.5f)))));
 float se=1e9f;{V q=m;if(q.x>18&&q.z>5){float t=q.y-2.2f+.22f*(q.x-30)+.5f*sinf(q.x*.25f);se=fabsf(t);float t2=q.y+2.6f+.12f*(q.x-30);se=fminf(se,fabsf(t2));}if(q.x<-14&&q.z>6&&q.y>2)se=fminf(se,fabsf(q.y-6.4f-.12f*(q.x+25)));}
 c=mx(c,v(.74f,.52f,.43f),ss(.55f,.10f,se)*.55f);c=mx(c,v(.76f,.62f,.48f),ss(.66f,.80f,a+.12f*(pi-.5f))*.75f);
 float rb=ss(-39,-33,p.x)*ss(-4,-9,p.x)*ss(3,5,z)*ss(8,4,p.y);c=mx(c,v(.74f,.56f,.47f),rb*ss(.35f,.8f,cosf((p.x+p.y*.45f)*2*M_PI/3.3f))*.55f);return mul(c,.92f+.16f*pi);}
// ---------- fish, lying on one side with the head to the left. FK: which fish. FS: 0 whole, 1 one fillet off, 2 the fillet by itself, skin down.
enum{SNAPPER,TROUT,KAHAWAI,FLOUNDER};static int FK=0,FS=0;
#define SKINF LUNG
#define FLESH KIDNEY
static float fH(float x){float t=(x+47)/83;t=cl(t,0,1);float pk=FK==SNAPPER?.34f:FK==TROUT?.40f:.38f,Hm=FK==SNAPPER?17.5f:FK==TROUT?10.4f:11.6f,tl=FK==SNAPPER?.21f:FK==TROUT?.42f:.24f;
 float k=t<pk?powf(sinf(M_PI/2*t/pk),FK==SNAPPER?.62f:.60f):mixf(1,tl,powf(sinf(M_PI/2*(t-pk)/(1-pk)),FK==SNAPPER?1.55f:1.75f));return Hm*k;}
static float fT(float x){float t=cl((x+47)/83,0,1),Tm=FK==SNAPPER?7.2f:FK==TROUT?5.9f:6.8f;return Tm*(t<.36f?powf(sinf(M_PI/2*t/.36f),.62f):mixf(1,.16f,powf((t-.36f)/.64f,1.35f)))+.05f;}
static float fC(float x){return FK==SNAPPER?2.6f*ss(-47,-20,x)*ss(40,-5,x)-1.0f:0;} // snapper: humped back
static float fbody(V p){float H=fmaxf(fH(p.x),1.2f),T=fmaxf(fT(p.x),.8f);if(p.x<-48.5f)return len(sub(p,v(-46.5f,cl(p.y,-3,3),cl(p.z,-1,1))))-1.2f;float d=(hypotf((p.y-fC(p.x))/H,p.z/T)-1)*fminf(H,T)*.75f;return smax(d,fmaxf(-47.2f-p.x,p.x-37.5f),1.5f);}
// a flat fin: inside the outline (o<0), thin, with raised rays
static float fin(float o,float z,float ray,float th){return fmaxf(o,fabsf(z)-th-.10f*ray)*.6f;}
static float fins(V p){float x=p.x,y=p.y,d=1e9f;
 {float sp=mixf(2.6f,FK==TROUT?10.5f:15,cl((x-35)/14,0,1)),fork=FK==TROUT?50.5f-.8f*(1-fabsf(y)/10):40.5f+(FK==SNAPPER?.70f:.82f)*fabsf(y);float o=fmaxf(fmaxf(fabsf(y)-sp,x-fork),34-x);float a=atan2f(y,x-26);d=fminf(d,fin(o,p.z,cosf(a*70),.30f));}
 {float x0=FK==TROUT?-6:-19,x1=FK==TROUT?9:FK==SNAPPER?29:24,t=(x-x0)/(x1-x0),top=fC(x)+fH(x);float h=FK==TROUT?8.5f*powf(cl(1-t,0,1),.7f)*ss(0,.22f,t):FK==SNAPPER?(5.8f-1.2f*t)*powf(sinf(M_PI*cl(t*.94f+.05f,0,1)),.45f)*(.86f+.14f*(t<.55f?fabsf(cosf(x*1.45f)):1)):6.4f*(t<.45f?powf(sinf(M_PI*cl(t/.45f*.8f+.12f,0,1)),.8f):.42f)*(.88f+.12f*(t<.45f?fabsf(cosf(x*1.6f)):1));
  float o=fmaxf(fmaxf(x0-x,x-x1),fmaxf(y-(top+h),top-2.5f-y));d=fminf(d,fin(o,p.z,cosf((x-.25f*(y-top))*4.2f),.26f));}
 if(FK==TROUT)d=fminf(d,fin((hypotf((x-25.5f-.5f*(y-7))/1.9f,(y-6.9f)/2.6f)-1)*1.8f,p.z,0,.35f)); // the little fatty fin
 {float x0=FK==TROUT?14:FK==SNAPPER?13:9,x1=FK==TROUT?22:26,t=(x-x0)/(x1-x0),bt=fC(x)-fH(x);float h=(FK==TROUT?6.5f:FK==SNAPPER?4.6f:3.6f)*powf(cl(1-t,0,1),.55f)*ss(-.02f,.12f,t);float o=fmaxf(fmaxf(x0-x,x-x1),fmaxf((bt-h)-y,y-bt-2.5f));d=fminf(d,fin(o,p.z,cosf((x+.3f*(y-bt))*4.2f),.26f));}
 {float X=FK==TROUT?0:-19,bt=fC(X)-fH(X);V q=v(x-X,y-bt-.6f,fabsf(p.z)-1.4f);float u=q.x*.80f-q.y*.60f,w=q.x*.60f+q.y*.80f;float o=(hypotf((u-4.0f)/5.6f,w/1.9f)-1)*1.7f;d=fminf(d,fin(o,q.z,cosf(w*3.4f),.24f));} // belly fins
 if(FS==0||p.z>0){float X=-24.5f,Y=FK==SNAPPER?-5.5f:FK==TROUT?-4.8f:-2.5f,L=FK==SNAPPER?17:FK==TROUT?8.5f:7.5f,W=FK==SNAPPER?2.9f:2.1f;float u=(x-X)*.965f-(y-Y)*.26f,w=(x-X)*.26f+(y-Y)*.965f,t=cl(u/L,0,1);float o=fmaxf(fabsf(w)-W*powf(sinf(M_PI*powf(t*.93f+.05f,.62f)),.75f),fmaxf(-u,u-L));float zs=fT(x)*.99f+.35f+.9f*t;d=fminf(d,fin(o,fabsf(p.z)-zs,cosf(w*3.4f),.20f));} // side fin
 return d;}
static float gillx(float y){float c=(y-fC(-30)+1.0f)/(fH(-28)*.86f);return -25.6f-6.5f*c*c;} // back edge of the gill cover
static V eyeF(void){return FK==SNAPPER?v(-37.2f,4.6f,0):FK==TROUT?v(-39.2f,2.2f,0):v(-39.0f,2.0f,0);}
static float fillettop(float x){return fC(x)+fH(x)*.86f;}
static void fish3(V p,R*r){
 if(FS==2){ // the fillet lies skin down, flesh towards you, thick end to the left
  float x=p.x;float H=fH(x)*.90f,T=fT(x)*.82f;float yy=p.y-fC(x);float cut=-25-.42f*(yy+0)-x;float edge=(hypotf(yy/H,cl(p.z/T,-1,0)*1.0f)-1)*fminf(H,T)*.75f;float d=fmaxf(edge,p.z>0?p.z-.45f:-1e9f);d=smax(d,p.z-.35f-.5f*expf(-yy*yy*.25f)+.18f*sinf(x*.4f),.8f);d=smax(d,cut*.9f,.5f);d=smax(d,x-33,.8f);
  // flakes: shallow V-shaped lines that point to the head along the middle
  float fl=x+1.25f*fabsf(yy)*(fabsf(yy)<H*.55f?1:.55f)*-1.0f;d+=.035f*powf(.5f+.5f*cosf(fl*2*M_PI/2.6f),6);d+=.28f*expf(-yy*yy*2.2f)*ss(33,20,x);
  d*=.6f;u(r,d,FLESH,0);
  {float d2=fmaxf(edge+.02f,p.z+T*.55f);(void)d2;}
  // the thin sheet of rib bones over the belly
  if(yy<0)for(int i=0;i<13;i++){float X=-22+i*2.3f;V a=v(X,fC(X)-.9f,.42f),b=v(X+4.2f,fC(X)-fH(X)*.74f,.30f);float t=(i+1)/13.f;b=add(a,mul(sub(b,a),1.05f-.45f*t));u(r,cone(p,a,b,.21f,.10f),BONE,.28f);}
  for(int i=0;i<16;i++){float X=-23+i*1.9f;u(r,cone(p,v(X,fC(X)+.45f,-.6f),v(X-.7f,fC(X)+.55f,.72f),.15f,.10f),BONE,0);} // pin bones
  return;}
 float b=fbody(p),d=b;V e=eyeF();float z=fabsf(p.z);
 // gill cover, a hard plate with a stepped edge
 {float g=p.x-gillx(p.y),in=ss(fH(-28)*.93f,fH(-28)*.80f,fabsf(p.y-fC(-28)));d-=.42f*ss(.25f,-.25f,g)*ss(-9,-3,g)*in;d+=.38f*expf(-g*g*5)*in;float g2=p.x-gillx(p.y)+6.2f+.08f*p.y;d+=.16f*expf(-g2*g2*5)*in*ss(3.5f,1.5f,p.y);}
 {float my=FK==SNAPPER?-4.4f:FK==TROUT?-2.1f:-2.0f,L=FK==SNAPPER?-39.8f:FK==TROUT?-36.0f:-39.5f;float ln=p.y-my+.20f*(p.x+47);d+=.75f*expf(-ln*ln*9)*ss(L+.6f,L-.8f,p.x);} // mouth
 {float q=hypotf(p.x-e.x,p.y-e.y);d+=.45f*expf(-powf(q/2.1f,6));d-=.12f*expf(-powf((q-2.55f)/.4f,2));}
 {float q=hypotf(p.x-(e.x-4.4f),(p.y-e.y+.4f)*1.5f);d+=.4f*expf(-q*q*3.5f);} // nostril
 int body=p.x>gillx(p.y)+.4f; // scales
 if(body||p.x>-30){float sz=FK==TROUT?.62f:FK==SNAPPER?1.45f:1.25f;float u0=p.x/sz,v0=(p.y-.0f*p.x)/(sz*.72f);float row=floorf(v0);float fx=u0+(((int)row)&1?.5f:0);fx-=floorf(fx);float fy=v0-row;float c=hypotf(fx-.25f,(fy-.5f)*.9f);d+=(FK==TROUT?.02f:.075f)*ss(.40f,.62f,c)*(body?1:0);}
 float cutz=1e9f;
 if(FS==1&&p.z<0){ // fillet gone from the side you see: bones left behind
  float g=p.x-(gillx(p.y)+1.2f+.30f*(p.y+4));float k=fmaxf(fmaxf(-g,p.x-33.5f),fabsf(p.y-fC(p.x))-fH(p.x)*.93f);cutz=k; // inside the cut-out where k<0
  float yy=p.y-fC(p.x);float floor0=-(p.z)-(.75f+.25f*sinf(p.x*.7f)*ss(3,8,fabsf(yy)));if(k<.0f||1){float dd=fmaxf(d,-smax(-smax(-1e3f,-k,.1f)-1e-3f>0?-k:k,-1e9f,.01f));(void)dd;}
  float rem=smax(-k,floor0,.5f);d=smax(d,smin(-k>0?floor0:1e3f,-k>0?1e3f:-k,.01f)>0&&k<0?floor0:(k<.6f?-1e3f:-1e3f),.05f);(void)rem;
 }
 int id=SKINF;if(cutz<0&&b<-.35f)id=FLESH;u(r,d,id,0);
 if(cutz<0){for(int i=0;i<25;i++){float X=-20+i*2.18f,s=2.18f;(void)s;if(fabsf(p.x-X-3)>9)continue;float H=fH(X+4)*.88f;V a=v(X,fC(X),-1.0f);int rib=i<12;u(r,cone(p,a,v(X+4.6f,fC(X)+H,-.75f),.26f,.13f),BONE,.12f);u(r,cone(p,a,rib?v(X+4.4f,fC(X)-H*.92f,-1.9f):v(X+4.6f,fC(X)-H,-.75f),rib?.30f:.26f,.13f),BONE,.12f);}
  float bb=hypotf(p.y-fC(p.x),p.z+.5f)-(1.15f+.16f*cosf(p.x*2*M_PI/2.18f))*mixf(1,.6f,ss(5,33,p.x));u(r,fmaxf(bb,fmaxf(-23-p.x,p.x-33)),BONE,.2f);}
 u(r,fins(p),HOOF,.25f);
 {float ez=fT(e.x)*sqrtf(fmaxf(.05f,1-powf((e.y-fC(e.x))/fH(e.x),2)))-.95f;u(r,ell(v(p.x,p.y,z),v(e.x,e.y,ez),v(2.0f,2.0f,1.25f)),EYE,0);}
}
static V fish_colour(int id,V p,V n){float b=fbm(mul(p,.9f)),a=fbm(mul(p,.17f)),pi=noise(mul(p,2.4f));(void)n;V e=eyeF();
 if(FS==2&&id==FLESH){float yy=p.y-fC(p.x),H=fH(p.x)*.9f;V k=FK==TROUT?mx(v(.72f,.26f,.13f),v(.62f,.20f,.10f),b):FK==KAHAWAI?mx(v(.46f,.23f,.18f),v(.38f,.17f,.13f),b):mx(v(.74f,.56f,.48f),v(.68f,.47f,.40f),b);
  float fl=p.x-1.25f*fabsf(yy)*(fabsf(yy)<H*.55f?1:.55f);k=mx(k,FK==TROUT?v(.80f,.50f,.36f):v(.80f,.68f,.60f),powf(.5f+.5f*cosf(fl*2*M_PI/2.6f+1.6f*(a-.5f)),8)*(.25f+.4f*b));k=mx(k,FK==KAHAWAI?v(.20f,.045f,.035f):v(.50f,.14f,.10f),expf(-yy*yy*(FK==KAHAWAI?.35f:1.1f))*ss(-26,-5,p.x)*.65f);
  if(yy<-1&&p.x<8)k=mx(k,v(.72f,.60f,.54f),ss(-1,-3,yy)*ss(8,2,p.x)*.55f);if(p.z<-.9f)k=mx(k,v(.50f,.46f,.42f),.8f);return k;}
 if(id==FLESH){V k=FK==TROUT?v(.66f,.24f,.13f):FK==KAHAWAI?v(.42f,.19f,.15f):v(.68f,.48f,.41f);return mul(mx(k,v(.52f,.12f,.09f),ss(.55f,.75f,a)*.5f),.85f+.3f*b);}
 if(id==BONE)return mul(FS==1&&hypotf(p.y-fC(p.x),p.z)<2.2f?v(.70f,.48f,.40f):v(.80f,.70f,.58f),.85f+.3f*b);
 if(id==EYE){float q=hypotf(p.x-e.x,p.y-e.y);V k=FK==SNAPPER?v(.42f,.30f,.16f):v(.50f,.44f,.28f);k=mx(v(.006f,.006f,.008f),k,ss(.92f,1.08f,q));return mx(k,v(.05f,.04f,.03f),ss(1.65f,1.95f,q));}
 float H=fH(p.x),t=(p.y-fC(p.x))/fmaxf(H,1); // -1 belly, 1 back
 V k;
 if(FK==SNAPPER){k=mx(v(.72f,.60f,.56f),v(.56f,.22f,.17f),ss(-.75f,.25f,t+.25f*(a-.5f)));k=mx(k,v(.38f,.105f,.075f),ss(.15f,.95f,t));k=mx(k,v(.62f,.42f,.30f),ss(.50f,.75f,b)*.25f);
  float u0=p.x/2.7f,w0=p.y/2.5f;int i=floorf(u0),j=floorf(w0);float best=9;for(int A=-1;A<2;A++)for(int B=-1;B<2;B++){float X=i+A+.5f+.7f*(noise(v((i+A)*3.3f+.5f,(j+B)*5.7f+.5f,2))-.5f),Y=j+B+.5f+.7f*(noise(v((i+A)*7.1f+.5f,(j+B)*2.9f+.5f,9))-.5f);best=fminf(best,hypotf(u0-X,w0-Y));}
  if(id==SKINF&&t>-.25f&&p.x>-27)k=mx(k,v(.16f,.42f,.72f),ss(.21f,.11f,best)*ss(-.25f,.1f,t));}
 else if(FK==TROUT){k=mx(v(.66f,.56f,.36f),v(.33f,.25f,.10f),ss(-.7f,.1f,t+.2f*(a-.5f)));k=mx(k,v(.115f,.095f,.045f),ss(.05f,.85f,t));float u0=p.x/2.9f,w0=p.y/2.5f;int i=floorf(u0),j=floorf(w0);float best=9;int rd=0;for(int A=-1;A<2;A++)for(int B=-1;B<2;B++){float h=noise(v((i+A)*3.3f+.5f,(j+B)*5.7f+.5f,2)),X=i+A+.5f+1.0f*(h-.5f),Y=j+B+.5f+1.0f*(noise(v((i+A)*7.1f+.5f,(j+B)*2.9f+.5f,9))-.5f),q=hypotf(u0-X,w0-Y);if(q<best){best=q;rd=h>.62f&&fabsf(Y*2.5f)<4;}}
  if(t>-.45f){k=mx(k,v(.60f,.50f,.30f),ss(.40f,.30f,best)*.55f);k=mx(k,rd?v(.55f,.075f,.03f):v(.022f,.017f,.014f),ss(.26f,.18f,best));}}
 else{k=mx(v(.68f,.68f,.66f),v(.40f,.45f,.46f),ss(-.45f,.15f,t+.15f*(a-.5f)));k=mx(k,v(.055f,.115f,.135f),ss(.05f,.55f,t));float u0=p.x/2.6f,w0=p.y/1.9f;float q=hypotf(u0-floorf(u0)-.5f,w0-floorf(w0)-.5f+.2f*(pi-.5f));k=mx(k,v(.030f,.055f,.070f),ss(.36f,.22f,q)*ss(.0f,.25f,t)*ss(.95f,.8f,t)*(p.x>-24));}
 if(id==SKINF&&p.x>gillx(p.y)){float sz=FK==TROUT?.62f:FK==SNAPPER?1.45f:1.25f;float u0=p.x/sz,v0=p.y/(sz*.72f),row=floorf(v0),fx=u0+(((int)row)&1?.5f:0);fx-=floorf(fx);float c=hypotf(fx-.25f,(v0-row-.5f)*.9f);k=mul(k,1.10f-(FK==TROUT?.10f:.34f)*ss(.42f,.62f,c));}
 float ll=p.y-(fC(p.x)+H*(.30f-.25f*ss(-25,30,p.x)));if(id==SKINF&&p.x>-25)k=mul(k,1-.32f*expf(-ll*ll*14)); // the line along its side
 if(id==HOOF){V fc=FK==SNAPPER?v(.50f,.17f,.12f):FK==TROUT?v(.33f,.22f,.095f):v(.17f,.20f,.19f);k=mx(k,fc,.75f);float ry=p.x>34?cosf(atan2f(p.y,p.x-26)*70):fabsf(p.z)<.6f?cosf(p.x*4.2f):0;k=mul(k,.92f+.22f*ry);}
 if(p.x<gillx(p.y)&&id==SKINF)k=mx(k,mul(k,1.18f),ss(.45f,.7f,b));if(p.x<-44)k=mul(k,.8f);return mul(k,.92f+.16f*pi);}
// Flounder: flat, both eyes on the dark side, a soft fin all the way round.
static float flO(V p){float t=cl((p.x+44)/72,0,1);float H=20.5f*powf(sinf(M_PI*powf(t*.955f+.012f,.80f)),.86f)+.4f;return fmaxf(fabsf(p.y)-H,fmaxf(-44.2f-p.x,p.x-31));}
static float flH(float x){return 20.5f*powf(sinf(M_PI*powf(cl((x+44)/72,0,1)*.955f+.012f,.80f)),.86f)+.4f;}
static void flounder(V p,R*r){float x=p.x,o=flO(p),H=flH(x);
 if(FS==2){float yy=p.y,g=fmaxf(fmaxf(1.2f-yy,yy-H*.93f),fmaxf(-24-.5f*yy-x,x-28));float T=1.9f*powf(cl(1-powf(fabsf((yy-H*.40f)/(H*.62f)),2.2f),.02f,1),.5f);float d=smax(g*.6f,fabsf(p.z)-T,1.0f);d+=.03f*powf(.5f+.5f*cosf((x+.9f*yy)*2*M_PI/2.3f),6);u(r,d*.7f,FLESH,0);return;}
 float T=3.6f*powf(cl(1-powf((fabsf(p.y))/(H+.6f),2.4f),.0f,1),.5f)+.25f;float d=smax(o*.7f,fabsf(p.z)-T,1.1f);
 {float g=x-(-27.5f-.012f*p.y*p.y);d-=.22f*ss(.3f,-.3f,g)*ss(-7,-2,g)*ss(15,10,fabsf(p.y));d+=.25f*expf(-g*g*5)*ss(15,11,fabsf(p.y));} // gill cover
 {float ln=p.y+3.2f+.35f*(x+44);d+=.5f*expf(-ln*ln*7)*ss(-37.5f,-39,x);}
 {float c=p.y-6.5f*expf(-powf((x+24)/5.5f,2));d+=.16f*expf(-c*c*3)*(x>-26);} // the line down the middle, with its bend by the head
 d+=.05f*noise(v(x*1.9f,p.y*1.9f,1));
 float k=1e9f;if(FS==1&&p.z<0){k=fmaxf(fabsf(p.y)-H*.90f,fmaxf(-23.5f-.012f*p.y*p.y-x,x-28.5f));if(k<0)d=fmaxf(d,-p.z-.5f);}
 u(r,d,k<0?FLESH:SKINF,0);
 if(k<0){for(int i=0;i<30;i++){float X=-23+i*1.75f;if(fabsf(x-X-2.6f)>7)continue;for(int q=-1;q<2;q+=2){float h=flH(X+4)*.88f;u(r,cone(p,v(X,0,-.8f),v(X+4.4f,q*h,-.62f),.24f,.12f),BONE,.1f);}}float bb=hypotf(p.y,p.z+.5f)-(1.0f+.15f*cosf(x*2*M_PI/1.75f))*mixf(1,.6f,ss(5,28,x));u(r,fmaxf(bb,fmaxf(-24-x,x-28.5f)),BONE,.2f);}
 {float fo=fmaxf(o-4.6f*ss(-37,-22,x)*ss(29,16,x)-.2f,fmaxf(-37-x,x-27.5f));float a=cosf((x-.35f*fabsf(p.y))*3.6f);u(r,fin(fo,p.z,a,.30f),HOOF,.4f);}
 {float sp=mixf(3.4f,9.5f,cl((x-29)/13,0,1)),f2=fmaxf(fmaxf(fabsf(p.y)-sp,hypotf(x-22,p.y*.9f)-21),27-x);u(r,fin(f2,p.z,cosf(atan2f(p.y,x-16)*52),.34f),HOOF,.4f);}
 {V q=v(x+27.5f,p.y+1.5f,p.z+3.4f);float uu=q.x*.97f-q.y*.24f,w=q.x*.24f+q.y*.97f,t=cl(uu/8,0,1);u(r,fin(fmaxf(fabsf(w)-1.9f*powf(sinf(M_PI*powf(t*.93f+.05f,.6f)),.8f),fmaxf(-uu,uu-8)),q.z+.7f*t,cosf(w*3.4f),.2f)+(FS==1?99:0),HOOF,0);}
 for(int i=0;i<2;i++){V e=i?v(-36.2f,-.9f,-2.6f):v(-34.8f,4.9f,-2.5f);u(r,ell(p,e,v(2.35f,2.1f,1.7f)),SKINF,1.0f);u(r,ell(p,add(e,v(0,0,-.75f)),v(1.45f,1.35f,1.25f)),EYE,0);}}
static V fl_colour(int id,V p,V n){(void)n;float b=fbm(mul(p,.9f)),a=fbm(mul(p,.17f)),pi=noise(mul(p,2.4f));
 if(id==FLESH){V k=mx(v(.72f,.62f,.55f),v(.66f,.54f,.47f),b);if(FS==2)k=mx(k,v(.80f,.72f,.66f),powf(.5f+.5f*cosf((p.x+.9f*p.y)*2*M_PI/2.3f),8)*.5f);return mx(k,v(.55f,.20f,.15f),ss(.62f,.8f,a)*.35f);}
 if(id==BONE)return mul(v(.80f,.70f,.58f),.85f+.3f*b);
 if(id==EYE){float q=1e9f,w=0;for(int i=0;i<2;i++){V e=i?v(-36.2f,-.9f,0):v(-34.8f,4.9f,0);q=fminf(q,hypotf(p.x-e.x,(p.y-e.y)*1.25f));}(void)w;return mx(v(.006f,.006f,.008f),v(.36f,.27f,.09f),ss(.60f,.78f,q));}
 if(p.z>1.2f)return v(.72f,.66f,.60f);V k=mx(v(.115f,.088f,.052f),v(.20f,.155f,.090f),ss(.35f,.65f,b));k=mx(k,v(.055f,.042f,.030f),ss(.52f,.68f,a+.15f*(pi-.5f))*.7f);k=mx(k,v(.33f,.27f,.17f),ss(.70f,.80f,noise(mul(p,.55f)))*.5f);{float c=p.y-6.5f*expf(-powf((p.x+24)/5.5f,2));if(id==SKINF&&p.x>-26)k=mul(k,1-.45f*expf(-c*c*5));}if(id==HOOF){k=mx(k,v(.21f,.16f,.095f),.5f);float t=p.x>31?cosf(atan2f(p.y,p.x-16)*52):cosf((p.x-.35f*fabsf(p.y))*3.6f);k=mul(k,.92f+.22f*t);}return k;}
typedef struct{const char*n;int fur,opn,ins,off,one;float sx;V dir,up,c;float w;}Pic;
int main(int c,char**a){const char*o=c>1?a[1]:".",*only=c>2?a[2]:"all";float q=c>3?atof(a[3]):.5f;if(getenv("HARE"))HARE=1;OWNF=rabbit;OWNC_=small_colour;
 V T=v(0,-1,.10f),B=v(0,1,.06f),U=v(0,0,1);
 Pic L[]={{"rab_belly",1,0,0,0,-1,-999,B,U,v(1,0,2),164},{"rab_open",1,1,1,0,-1,-999,B,U,v(1,0,2),164},{"rab_skin",0,0,0,0,-1,-6,T,U,v(1,0,2),164},{"rab_top",0,0,0,0,-1,-999,T,U,v(4,0,0),136},{"rab_under",0,1,0,1,-1,-999,B,U,v(4,0,0),136},{"rab_body",0,1,0,3,-1,-999,T,U,v(4,0,0),136},
 {"rab_front",0,0,0,0,0,-999,T,U,v(-34,0,0),56},{"rab_back",0,0,0,0,1,-999,T,U,v(42,0,0),66},{"rab_saddle",0,1,0,3,2,-999,norm(v(.62f,-.62f,.48f)),v(0,1,0),v(7,0,0),46}};
 for(int i=0;i<(int)(sizeof L/sizeof*L);i++){Pic P=L[i];char h[600],k[60];snprintf(h,600,",%s,",only);snprintf(k,60,",%s,",P.n);if(strcmp(only,"all")&&!strstr(h,k))continue;FUR=P.fur;OPN=P.opn;INS=P.ins;OFFP=P.off;ONE=P.one;SKX=P.sx;
  Shot t={P.n,{0,1,0,0,0,0,999},P.dir,P.up,P.c,P.w};render(o,t,1280*q,960*q);}
 OWNF=fish3;OWNC_=fish_colour;const char*FN[]={"snap","trout","kah"};for(FK=0;FK<3;FK++)for(FS=0;FS<3;FS++){char nm[40],h[600],k[60];sprintf(nm,"%s_%s",FN[FK],FS==0?"whole":FS==1?"bones":"fillet");snprintf(h,600,",%s,",only);snprintf(k,60,",%s,",nm);if(strcmp(only,"all")&&strcmp(only,"fish")&&!strstr(h,k))continue;Shot t={nm,{0,1,0,0,0,0,999},FS==2?norm(v(0,-.10f,-1)):norm(v(0,-.06f,1)),v(0,1,0),FS==2?v(3,fC(0),0):v(2,0,0),FS==2?72.f:FK==0?110.f:108.f};render(o,t,1280*q,960*q);}
 OWNF=flounder;OWNC_=fl_colour;for(FS=0;FS<3;FS++){const char*nm=FS==0?"flou_whole":FS==1?"flou_bones":"flou_fillet";char h[600],k[60];snprintf(h,600,",%s,",only);snprintf(k,60,",%s,",nm);if(strcmp(only,"all")&&strcmp(only,"fish")&&!strstr(h,k))continue;Shot t={nm,{0,1,0,0,0,0,999},FS==2?norm(v(0,.12f,1)):norm(v(0,-.10f,1)),v(0,1,0),FS==2?v(-1.5f,9.5f,0):v(-.5f,0,0),FS==2?72.f:96.f};render(o,t,1280*q,960*q);}
 return 0;}
