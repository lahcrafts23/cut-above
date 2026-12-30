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
 d=smin(d,cone(m,v(-16,7.6f,3.5f),v(24,7.2f,3.7f),3.6f,3.6f),1.6f);return d;}
static void rabbit(V p,R*r){V m=p;m.z=fabsf(p.z);float w=noise(mul(p,.35f))-.5f,skin=1e9f;
 float tr=rabTrunk(p,m),fo=rabFore(m),hi=rabHind(m);
 // ribs show as soft ridges on the side of the chest
 float rb=ss(-39,-33,p.x)*ss(-4,-9,p.x)*ss(3.0f,5.0f,m.z)*ss(8,4,p.y);float body=tr-.30f*rb*cosf((p.x+p.y*.45f)*2*M_PI/3.3f);
 float seam=-1e9f;(void)seam;float full=smin(smin(body,fo,1.5f),hi,2.4f);
 float slit=ell(p,v(4,-11,0),v(20,9.5f,4.6f)),hol=tr+1.3f;
 if(FUR||SKX>-900){ // the coat, loose and thick
  float a=smin(smin(ell(p,v(-20,-.5f,0),v(25,12.6f,12.2f)),ell(p,v(8,-.8f,0),v(27,12.4f,12.6f)),7),ell(m,v(31,1,8),v(14,9.6f,10.5f)),6);
  a=smin(a,cone(p,v(-38,2,0),v(-52,3.5f,0),8.6f,6.6f),6);a=smin(a,cone(m,v(-32,0,9),v(-39,-3.4f,13),6.4f,4.6f),4);a=smin(a,cone(m,v(-39,-3.4f,13),v(-54,-4,12),4.4f,2.9f),3);a=smin(a,ell(m,v(-57,-4,12),v(4.4f,2.7f,3.1f)),2);
  a=smin(a,cone(m,v(40,0,12.6f),v(57,.4f,11.8f),6.0f,3.4f),4);a=smin(a,rcone(m,v(57,0,11.8f),v(76,-1.2f,12.8f),3.0f,2.6f,v(1,1,.86f)),3);
  a=smin(a,ell(p,v(41,6,0),v(6.4f,5.2f,4.6f)),2);
  float h=smin(ell(p,v(-60,3.8f,0),v(10,7.6f,7)),ell(p,v(-68.5f,1.6f,0),v(5.8f,5.0f,4.7f)),4);h=smin(h,ell(m,v(-65,.4f,3),v(5,4,3.4f)),2);a=smin(a,h,4);
  {V e0=v(-53.5f,7.2f,3.8f),e1=v(-67,11.5f,16.5f+(HARE?4:0)),ax=norm(sub(e1,e0)),q=sub(m,e0);float t=dot(q,ax),L=len(sub(e1,e0)),k=cl(t/L,0,1);V o=sub(q,mul(ax,t));V nn=norm(v(-.34f,.90f,-.25f)),sd=norm(v(ax.y*nn.z-ax.z*nn.y,ax.z*nn.x-ax.x*nn.z,ax.x*nn.y-ax.y*nn.x));float wd=(1.6f+2.6f*sinf(M_PI*powf(k,.72f)*.92f+.10f)),th=.85f;float e=(hypotf(dot(o,sd)/wd,dot(o,nn)/th)-1)*th;e=smax(e,fmaxf(-t-1,t-L),.8f);e=smax(e,-(hypotf(dot(o,sd)/(wd*.66f),(dot(o,nn)+.95f)/.8f)-1)*.8f,.4f);a=smin(a,e,1.2f);}
  a-=.8f*(noise(mul(p,.42f))-.5f);skin=a;
  if(OPN){float c=-slit;skin=smax(skin,c,.5f);if(skin<-1.3f&&0)skin=1e9f;skin=fmaxf(skin,-(full-.25f));}
  if(SKX>-900){ // skin pulled off as far as SKX, with a thick rolled edge turned inside out
   float edge=SKX+1.6f*sinf(p.z*.35f)+1.2f*(noise(v(p.y*.4f,p.z*.4f,3))-.5f);skin=smax(skin,p.x-edge,1.2f);float rad=hypotf(p.y+.4f,p.z);float ring=hypotf(p.x-edge+1.2f,(rad-(12.9f+.7f*sinf(atan2f(p.y,p.z)*5)))*.9f)-2.3f;u(r,ring,FAT,.8f);skin=fmaxf(skin,-(full-.3f));}
  u(r,skin,HIDE,0);
  if(SKX<-900||SKX>-50){u(r,len(sub(m,v(-61.4f,5.2f,6.1f)))-1.55f,EYE,0);u(r,ell(p,v(-73.8f,2.4f,0),v(1.3f,1.3f,1.7f)),NOSE,.3f);}
  if(SKX<-900&&!OPN)return;}
 // the meat
 float neckend=-49.5f-p.x;full=fmaxf(full,neckend);
 float inside=smin(ell(p,v(-20,-.6f,0),v(17.5f,8.4f,7.8f)),ell(p,v(6,-2.6f,0),v(23,7.4f,7.2f)),4);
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
 if(OFFP&2)bo=fminf(bo,len(sub(m,v(26,1.5f,6.0f)))-1.7f);if(ONE==1)bo=fminf(bo,len(sub(m,v(25,1.6f,7.2f)))-1.9f);
 if(ONE<0)bo=fminf(bo,cone(p,v(-46,3.4f,0),v(-51.0f,3.8f,0),1.7f,1.7f));if(ONE==2||OFFP&4){float sp=hypotf(p.y-4.4f,p.z)-1.9f;sp=smin(sp,fmaxf(fabsf(p.y-3.4f)-.5f,fabsf(p.z)-5.2f),.8f);bo=fminf(bo,fmaxf(sp,ONE==2?fmaxf(p.x-18.0f,-4.0f-p.x):fmaxf(fminf(p.x+3.1f,17.1f-p.x),fmaxf(-20-p.x,p.x-30))));}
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
 if(id==BONE)return mul(v(.72f,.62f,.50f),.84f+.3f*b);if(id==EYE)return v(.02f,.012f,.008f);if(id==NOSE)return v(.30f,.16f,.13f);
 // pale, fine-grained meat with silvery sheets over the back and thin streaks of fat
 float fi=noise(v(p.x*.30f,p.y*2.6f,p.z*2.6f)),pi=noise(mul(p,2.4f));V dk=HARE?v(.20f,.024f,.022f):v(.42f,.125f,.095f),lt=HARE?v(.31f,.055f,.044f):v(.58f,.24f,.185f);V c=mx(dk,lt,ss(.25f,.75f,fi*.62f+b*.38f));
 float back=ss(4,7.5f,p.y)*ss(-22,-14,p.x)*ss(28,20,p.x);c=mx(c,HARE?v(.42f,.24f,.22f):v(.70f,.44f,.37f),back*(.25f+.4f*ss(.45f,.7f,fbm(v(p.x*.10f,p.y*.5f,p.z*.5f)))));
 float se=1e9f;{V q=m;if(q.x>18&&q.z>5){float t=q.y-2.2f+.22f*(q.x-30)+.5f*sinf(q.x*.25f);se=fabsf(t);float t2=q.y+2.6f+.12f*(q.x-30);se=fminf(se,fabsf(t2));}if(q.x<-14&&q.z>6&&q.y>2)se=fminf(se,fabsf(q.y-6.4f-.12f*(q.x+25)));}
 c=mx(c,v(.74f,.52f,.43f),ss(.55f,.10f,se)*.55f);c=mx(c,v(.76f,.62f,.48f),ss(.66f,.80f,a+.12f*(pi-.5f))*.75f);
 float rb=ss(-39,-33,p.x)*ss(-4,-9,p.x)*ss(3,5,z)*ss(8,4,p.y);c=mx(c,v(.74f,.56f,.47f),rb*ss(.35f,.8f,cosf((p.x+p.y*.45f)*2*M_PI/3.3f))*.55f);return mul(c,.92f+.16f*pi);}
typedef struct{const char*n;int fur,opn,ins,off,one;float sx;V dir,up,c;float w;}Pic;
int main(int c,char**a){const char*o=c>1?a[1]:".",*only=c>2?a[2]:"all";float q=c>3?atof(a[3]):.5f;if(getenv("HARE"))HARE=1;OWNF=rabbit;OWNC_=small_colour;
 V T=v(0,-1,.10f),B=v(0,1,.06f),U=v(0,0,1);
 Pic L[]={{"rab_belly",1,0,0,0,-1,-999,B,U,v(0,0,3),170},{"rab_open",1,1,1,0,-1,-999,B,U,v(0,0,3),170},{"rab_skin",0,0,0,0,-1,-6,T,U,v(0,0,3),170},{"rab_top",0,0,0,0,-1,-999,T,U,v(4,0,0),136},{"rab_under",0,1,0,1,-1,-999,B,U,v(4,0,0),136},{"rab_body",0,1,0,3,-1,-999,T,U,v(4,0,0),136},
 {"rab_front",0,0,0,0,0,-999,T,U,v(-34,0,0),56},{"rab_back",0,0,0,0,1,-999,T,U,v(42,0,0),66},{"rab_saddle",0,1,0,3,2,-999,norm(v(-.55f,-.8f,.5f)),v(0,1,0),v(7,0,0),50}};
 for(int i=0;i<(int)(sizeof L/sizeof*L);i++){Pic P=L[i];char h[600],k[60];snprintf(h,600,",%s,",only);snprintf(k,60,",%s,",P.n);if(strcmp(only,"all")&&!strstr(h,k))continue;FUR=P.fur;OPN=P.opn;INS=P.ins;OFFP=P.off;ONE=P.one;SKX=P.sx;
  Shot t={P.n,{0,1,0,0,0,0,999},P.dir,P.up,P.c,P.w};render(o,t,1280*q,960*q);}
 return 0;}
