// bake.cpp — turns signed-distance-field characters into pixel-art sprite sheets.
//
// Each character is a small skeleton (two-bone IK limbs) dressed in rounded
// primitives. Every animation frame is ray-marched from five directions (the
// other three are mirrored at draw time) into a CELL_W x CELL_H cell, as
//   <name>_c.png  one byte per pixel, FINE times finer than the cell: 0 = nothing near, 1..127 = 1 + material * 3 + ink,
//                 128..255 = outside, 128 + distance to the figure * DIST. The colours are in sprite_index.h (SHEET_PAL)
//   <name>_n.png  two bytes per pixel: view-space normal (x and y, four bits each), emission. Spread a little past the outline
// The shader lets neighbouring pixels vote (`pick` in shaders.h), so an outline is a curve and never a staircase.
// The game lights the sprites with those normals, so a torch really does light
// the side of a face it is on. Nothing here ships: only the PNGs do.
//
//   make solstice-art            (writes art/solstice/)
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../../src/engine/third_party/stb_image_write.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include <thread>
#include <atomic>
#include <vector>
#include <array>
using std::vector; using std::string;

struct V { float x=0,y=0,z=0; };
static V operator+(V a,V b){return{a.x+b.x,a.y+b.y,a.z+b.z};}
static V operator-(V a,V b){return{a.x-b.x,a.y-b.y,a.z-b.z};}
static V operator*(V a,float s){return{a.x*s,a.y*s,a.z*s};}
static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V cross(V a,V b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static float len(V a){return std::sqrt(dot(a,a));}
static V norm(V a){float l=len(a);return l>1e-6f?a*(1/l):V{0,1,0};}
static V mix(V a,V b,float t){return a+(b-a)*t;}
static float mixf(float a,float b,float t){return a+(b-a)*t;}
static float clampf(float x,float a,float b){return x<a?a:x>b?b:x;}
static const float PI=3.14159265f;
static V rotY(V p,float a){float c=cosf(a),s=sinf(a);return{c*p.x+s*p.z,p.y,-s*p.x+c*p.z};}
static V rotX(V p,float a){float c=cosf(a),s=sinf(a);return{p.x,c*p.y-s*p.z,s*p.y+c*p.z};} // +a tips up->forward(+z)
static V rotZ(V p,float a){float c=cosf(a),s=sinf(a);return{c*p.x-s*p.y,s*p.x+c*p.y,p.z};}

struct Mat { unsigned char r,g,b; float emit; bool soft; };
struct Prim { float cut=-9; int type; V a,b; float r1,r2; V rad; V ex,ey,ez; int mat; int grp; float k; V bc; float br; };

struct Model {
  vector<Prim> p; vector<Mat> mats; int grp=0; float k=0;
  int mat(int hex,float e=0,bool soft=false){ mats.push_back({(unsigned char)(hex>>16),(unsigned char)(hex>>8),(unsigned char)hex,e,soft}); return (int)mats.size()-1; }
  void group(float kk){ grp++; k=kk; }
  void cap(V a,V b,float r1,float r2,int m){ Prim q{}; q.type=0;q.a=a;q.b=b;q.r1=r1;q.r2=r2;q.mat=m;q.grp=grp;q.k=k;q.bc=(a+b)*.5f;q.br=len(a-b)*.5f+std::max(r1,r2);p.push_back(q);}
  // a bell of cloth: like cap, but cut flat at the hem instead of rounded
  void skirt(V a,V b,float r1,float r2,int m){ float L=len(b-a); V d=norm(b-a); cap(a,b+d*(L*.12f),r1,r2*1.10f,m); p.back().cut=b.y-r2*.45f; }
  void ell(V c,V rad,int m,V ex={1,0,0},V ey={0,1,0},V ez={0,0,1}){ float sc=len(ex); ex=norm(ex);ey=norm(ey);ez=norm(ez); rad=rad*sc; Prim q{}; q.type=1;q.a=c;q.rad=rad;q.ex=ex;q.ey=ey;q.ez=ez;q.mat=m;q.grp=grp;q.k=k;q.bc=c;q.br=std::max(rad.x,std::max(rad.y,rad.z));p.push_back(q);}
  void box(V c,V h,float r,int m,V ex={1,0,0},V ey={0,1,0},V ez={0,0,1}){ float sc=len(ex); ex=norm(ex);ey=norm(ey);ez=norm(ez); h=h*sc; r*=sc; Prim q{}; q.type=2;q.a=c;q.rad=h;q.r1=r;q.ex=ex;q.ey=ey;q.ez=ez;q.mat=m;q.grp=grp;q.k=k;q.bc=c;q.br=len(h)+r;p.push_back(q);}
};
static float sdPrim(const Prim&q,V p){
  if(q.type==0){ V pa=p-q.a,ba=q.b-q.a; float h=clampf(dot(pa,ba)/std::max(1e-6f,dot(ba,ba)),0,1); float d=len(pa-ba*h)-mixf(q.r1,q.r2,h); return q.cut>-8?std::max(d,q.cut-p.y):d;}
  V d=p-q.a; V l{dot(d,q.ex),dot(d,q.ey),dot(d,q.ez)};
  if(q.type==1){ V a{l.x/q.rad.x,l.y/q.rad.y,l.z/q.rad.z}; V b{a.x/q.rad.x,a.y/q.rad.y,a.z/q.rad.z}; float k0=len(a),k1=len(b); return k1<1e-5f?-q.rad.x:k0*(k0-1)/k1;}
  V e{fabsf(l.x)-q.rad.x,fabsf(l.y)-q.rad.y,fabsf(l.z)-q.rad.z}; V m{std::max(e.x,0.f),std::max(e.y,0.f),std::max(e.z,0.f)};
  return len(m)+std::min(std::max(e.x,std::max(e.y,e.z)),0.f)-q.r1;
}
static float scene(const Model&m,V p,int*mat){
  float best=1e9; int bm=0; float gd=1e9; int gm=0; float gb=1e9; int cur=-1;
  for(const Prim&q:m.p){
    if(q.grp!=cur){ if(gd<best){best=gd;bm=gm;} cur=q.grp; gd=1e9; gb=1e9; }
    float bound=len(p-q.bc)-q.br; if(bound>gd+q.k+.02f&&bound>.05f) continue;
    float d=sdPrim(q,p); if(d<gb){gb=d;gm=q.mat;}
    if(q.k>0&&gd<1e8){ float h=clampf(.5f+.5f*(gd-d)/q.k,0,1); gd=mixf(gd,d,h)-q.k*h*(1-h);} else gd=std::min(gd,d);
  }
  if(gd<best){best=gd;bm=gm;} if(mat)*mat=bm; return best;
}

// ---------------------------------------------------------------- pose
struct Pose {
  V root{0,0,0}; float lean=0,twist=0,roll=0; float headP=0,headY=0;
  V hR{-.26f,.62f,.05f},hL{.26f,.62f,.05f}; V fR{-.09f,0,0},fL{.09f,0,0};
  V wd{-.1f,-.6f,.6f}; float cape=0,hair=0,ph=0; float glow=1; float open=0;
  V nR,nL,mR,mL,tR,tL;   // only the bear has two heads: their necks, their mouths, the way they turn
};
static Pose lerp(const Pose&a,const Pose&b,float t){ Pose o; 
  #define L(f) o.f=mix(a.f,b.f,t)
  #define F(f) o.f=mixf(a.f,b.f,t)
  L(root);F(lean);F(twist);F(roll);F(headP);F(headY);L(hR);L(hL);L(fR);L(fL);L(wd);F(cape);F(hair);F(ph);F(glow);F(open);L(nR);L(nL);L(mR);L(mL);L(tR);L(tL); return o; }

struct Body { float hs; V pelvis,chest,neck,head; V cx,cy,cz; V hx,hy,hz; V shR,shL,elR,elL,haR,haL,hipR,hipL,knR,knL,anR,anL,wd; float s; };
static V ik(V a,V&c,float l1,float l2,V hint){ V d=c-a; float L=len(d); if(L>l1+l2-.001f){c=a+d*((l1+l2-.001f)/L);d=c-a;L=len(d);} V n=norm(d);
  float x=(l1*l1-l2*l2+L*L)/(2*L); float h=std::sqrt(std::max(0.f,l1*l1-x*x)); V u=norm(hint-n*dot(hint,n)); return a+n*x+u*h; }
struct Build { float hs=1.22f; float hip=.74f,spine=.42f,shW=.17f,headR=.165f,arm=.27f,leg=.375f; float s=1; };

static Body solve(const Pose&p,const Build&bd){
  Body b; b.s=bd.s; b.hs=bd.hs; V up{0,1,0};
  b.pelvis=p.root+V{0,bd.hip,0};
  auto R=[&](V v){ return rotY(rotZ(rotX(v,p.lean),p.roll),p.twist); };
  b.cx=R({1,0,0});b.cy=R({0,1,0});b.cz=R({0,0,1});
  b.chest=b.pelvis+R({0,bd.spine*.78f,0}); b.neck=b.pelvis+R({0,bd.spine,0});
  auto H=[&](V v){ return rotY(rotX(v,p.headP+p.lean*.35f),p.headY+p.twist*.5f); };
  b.hx=H({1,0,0});b.hy=H({0,1,0});b.hz=H({0,0,1});
  b.head=b.neck+H({0,bd.headR*1.12f*bd.hs,.02f}); b.hx=b.hx*bd.hs;b.hy=b.hy*bd.hs;b.hz=b.hz*bd.hs;
  b.shR=b.chest+R({-bd.shW,.03f,0}); b.shL=b.chest+R({bd.shW,.03f,0});
  b.haR=p.root+p.hR; b.haL=p.root+p.hL;
  b.elR=ik(b.shR,b.haR,bd.arm,bd.arm,V{-.6f,-.5f,-.8f}); b.elL=ik(b.shL,b.haL,bd.arm,bd.arm,V{.6f,-.5f,-.8f});
  V rr{p.root.x*.0f,0,p.root.z*.0f}; (void)rr;
  b.hipR=b.pelvis+V{-.075f,-.02f,0}; b.hipL=b.pelvis+V{.075f,-.02f,0};
  b.anR=p.fR+V{0,.07f,0}; b.anL=p.fL+V{0,.07f,0};
  b.knR=ik(b.hipR,b.anR,bd.leg,bd.leg,V{-.15f,.2f,1}); b.knL=ik(b.hipL,b.anL,bd.leg,bd.leg,V{.15f,.2f,1});
  b.wd=norm(p.wd); (void)up; return b;
}
// Cloth / hair: n strands of 3 segments hanging from an arc, blown back by `back`.
static void strands(Model&m,const Body&b,const Pose&p,V from,float half,int n,float length,float r0,float r1,float back,float amp,int mat,int trim,float spread,float curve){
  for(int i=0;i<n;i++){ float u=n>1?(i/(n-1.f))*2-1:0; V a=from+b.cx*(u*half)-b.cz*((1-u*u)*curve-curve*.3f);
    V prev=a; float ang=back*.35f;
    for(int s=0;s<4;s++){ float seg=length*(s<3?.30f:.10f); float w=sinf(p.ph*2*PI-s*1.1f+i*1.35f)*amp*(s+1)*.5f; ang+=back*(s<3?.32f:0); float an=clampf(ang+w,-.5f,1.75f);
      V dir=norm(V{0,-cosf(an),0}-norm(b.cz)*sinf(an)+norm(b.cx)*(u*spread+w*.35f)); V nx=prev+dir*seg; if(nx.y<.035f) nx.y=.035f;
      m.cap(prev,nx,mixf(r0,r1,s/4.f),mixf(r0,r1,(s+1)/4.f),(s==3&&trim>=0)?trim:mat); prev=nx; } }
}
static void legs(Model&m,const Body&b,int cloth,int boot,float r=.062f){
  m.group(.03f); m.cap(b.hipR,b.knR,r*1.25f,r,cloth); m.cap(b.knR,b.anR,r,r*.8f,boot); m.cap(b.anR+V{0,-.03f,-.01f},b.anR+V{0,-.04f,.10f},r*.72f,r*.62f,boot);
  m.group(.03f); m.cap(b.hipL,b.knL,r*1.25f,r,cloth); m.cap(b.knL,b.anL,r,r*.8f,boot); m.cap(b.anL+V{0,-.03f,-.01f},b.anL+V{0,-.04f,.10f},r*.72f,r*.62f,boot); }
static void arms(Model&m,const Body&b,int sleeve,int fore,int hand,float r=.05f){
  m.group(.02f); m.cap(b.shR,b.elR,r*1.15f,r,sleeve); m.cap(b.elR,b.haR,r,r*.8f,fore); m.ell(b.haR,{r,r,r},hand);
  m.group(.02f); m.cap(b.shL,b.elL,r*1.15f,r,sleeve); m.cap(b.elL,b.haL,r,r*.8f,fore); m.ell(b.haL,{r,r,r},hand); }
static void eyes(Model&m,const Body&b,float R,int eye,float w=.4f,float y=-.02f,float sz=1){
  int shine=m.mat(0xffffff,.25f,true); m.group(0); for(int s=-1;s<=1;s+=2){ m.ell(b.head+b.hx*(s*R*w)+b.hy*(R*y)+b.hz*(R*.88f),{.024f*sz,.040f*sz,.016f},eye,b.hx,b.hy,b.hz); m.ell(b.head+b.hx*(s*R*w-.008f*sz)+b.hy*(R*y+.017f*sz)+b.hz*(R*.88f+.014f),{.010f*sz,.012f*sz,.008f},shine,b.hx,b.hy,b.hz); } }
static void sword(Model&m,V h,V d,float L,int blade,int guard,float w=.026f){
  V side=norm(cross(d,V{0,1,.01f})); m.group(0); V up=norm(cross(side,d));
  m.box(h+d*(L*.5f+.09f),{L*.5f,w,.010f},.006f,blade,d,up,side); m.box(h+d*.075f,{.016f,.07f,.022f},.008f,guard,d,up,side); m.cap(h-d*.09f,h+d*.06f,.02f,.02f,guard); }

// ---------------------------------------------------------------- characters
typedef std::function<void(Model&,const Pose&)> Dress;

static void clareWith(Model&m,const Pose&p,bool armed){ Build bd; Body b=solve(p,bd);
  int skin=m.mat(0xf6cfae,0,true),dress=m.mat(0xf2ead8),gold=m.mat(0xe8b04a),boot=m.mat(0x4a2f2a),cloak=m.mat(0x24407e),trim=m.mat(0xe8b04a),hair=m.mat(0xc8361f),hair2=m.mat(0xe4572a),eye=m.mat(0x2a2a66,0,true),glove=m.mat(0x2b3f74),legm=m.mat(0xcfc6d6),blade=m.mat(0xdff4ff,p.glow*.85f);
  legs(m,b,legm,boot,.058f);
  m.group(.05f); m.cap(b.pelvis+V{0,.10f,0},b.chest,.095f,.125f,dress); m.skirt(b.pelvis+V{0,.06f,0},mix((b.hipR+b.hipL)*.5f,(b.knR+b.knL)*.5f,.72f)-b.cz*.02f,.10f,.205f,dress);
  m.group(0); m.cap(b.pelvis+V{0,.085f,0}+b.cx*-.03f,b.pelvis+V{0,.085f,0}+b.cx*.03f,.108f,.108f,gold);
  arms(m,b,dress,glove,glove,.046f);
  m.group(.05f); strands(m,b,p,b.chest+b.cy*.06f-b.cz*.09f,.15f,6,.78f,.055f,.075f,p.cape,.12f,cloak,trim,.28f,.07f);
  m.group(.03f); m.cap(b.shR+b.cy*.005f-b.cz*.02f,b.shL+b.cy*.005f-b.cz*.02f,.070f,.070f,cloak); m.ell(b.chest+b.cy*.06f+b.cz*.12f,{.032f,.032f,.02f},gold,b.cx,b.cy,b.cz);
  m.group(.02f); m.cap(b.neck-b.cy*.02f,b.head,.05f,.05f,skin); m.ell(b.head,{.150f,.158f,.150f},skin,b.hx,b.hy,b.hz);
  eyes(m,b,.155f,eye,.36f,-.16f,1.05f);
  { int lip=m.mat(0xb8483e,0,true),blush=m.mat(0xf0a48c,0,true); m.group(0); m.ell(b.head-b.hy*.088f+b.hz*.126f,{.022f,.0095f,.014f},lip,b.hx,b.hy,b.hz); for(int s=-1;s<=1;s+=2) m.ell(b.head+b.hx*(s*.092f)-b.hy*.062f+b.hz*.108f,{.022f,.014f,.014f},blush,b.hx,b.hy,b.hz); }
  m.group(.035f); m.ell(b.head+b.hy*.035f-b.hz*.035f,{.182f,.175f,.168f},hair,b.hx,b.hy,b.hz);
  for(int i=-2;i<=2;i++) m.ell(b.head+b.hx*(i*.062f)+b.hy*(.112f-abs(i)*.012f)+b.hz*(.118f-abs(i)*.022f),{.045f,.052f,.04f},i&1?hair2:hair,b.hx,b.hy,b.hz);
  for(int s=-1;s<=1;s+=2) m.cap(b.head+b.hx*(s*.15f)+b.hy*.03f+b.hz*.05f,b.head+b.hx*(s*.155f)-b.hy*.17f+b.hz*.03f,.04f,.02f,hair2);
  { Pose q=p; Body c=b; c.cx=b.hx;c.cz=b.hz; m.group(.05f); strands(m,c,q,b.head-b.hz*.15f+b.hy*.06f,.07f,3,.80f,.08f,.028f,p.hair,.16f,hair,hair2,.12f,.02f);} 
  m.group(0); m.ell(b.head+b.hy*.075f-b.hz*.17f,{.06f,.04f,.05f},gold,b.hx,b.hy,b.hz);
  if(armed) sword(m,b.haR,b.wd,.82f,blade,gold);
}
static void clare(Model&m,const Pose&p){ clareWith(m,p,true); }
static void bare(Model&m,const Pose&p){ clareWith(m,p,false); }   // the first evening: she has not found the sword
// The King's Lanternmen: a black coat with a paper lantern for a head.
static void lanternBase(Model&m,const Pose&p,const Body&b,int coat,int coat2,int metal,float bulk){
  int glow=m.mat(0xff9a38,.10f+p.glow*.80f),rib=m.mat(0xa8481c,p.glow*.35f),cap=m.mat(0x1c1a22),slit=m.mat(0x2a0e08,0);
  legs(m,b,coat2,cap,.066f*bulk);
  m.group(.06f); m.cap(b.pelvis+V{0,.06f,0},b.chest,.12f*bulk,.165f*bulk,coat); m.skirt(b.pelvis+V{0,.02f,0},mix((b.hipR+b.hipL)*.5f,(b.anR+b.anL)*.5f,.62f),.13f*bulk,.215f*bulk,coat);
  m.group(0); m.cap(b.pelvis+V{0,.08f,0}-b.cx*.03f,b.pelvis+V{0,.08f,0}+b.cx*.03f,.133f*bulk,.133f*bulk,metal);
  arms(m,b,coat,coat2,cap,.056f*bulk);
  m.group(.02f); m.ell(b.shR+b.cy*.03f,{.10f*bulk,.07f*bulk,.10f*bulk},metal,b.cx,b.cy,b.cz); m.ell(b.shL+b.cy*.03f,{.10f*bulk,.07f*bulk,.10f*bulk},metal,b.cx,b.cy,b.cz);
  m.group(0); V h=b.head+b.hy*.03f; m.ell(h,{.165f,.185f,.165f},glow,b.hx,b.hy,b.hz);
  for(int i=-1;i<=1;i++) m.ell(h+b.hy*(i*.085f),{.173f-.021f*abs(i),.013f,.173f-.021f*abs(i)},rib,b.hx,b.hy,b.hz);
  m.cap(h+b.hy*.165f,h+b.hy*.20f,.085f,.06f,cap); m.cap(h-b.hy*.165f,h-b.hy*.2f,.08f,.08f,cap); m.cap(h+b.hy*.2f,h+b.hy*.26f,.018f,.018f,metal);
  for(int s=-1;s<=1;s+=2) m.ell(h+b.hx*(s*.062f)+b.hy*.012f+b.hz*.150f,{.048f,.024f,.045f},slit,b.hx+b.hy*(s*.4f),b.hy-b.hx*(s*.4f),b.hz);
}
static void guard(Model&m,const Pose&p){ Build bd; Body b=solve(p,bd); int coat=m.mat(0x3a3550),c2=m.mat(0x24202f),metal=m.mat(0xa88a5a),steel=m.mat(0xb8c4d8,.05f); lanternBase(m,p,b,coat,c2,metal,1); sword(m,b.haR,b.wd,.72f,steel,metal,.034f); }
static void lancer(Model&m,const Pose&p){ Build bd; bd.hip=.78f; bd.leg=.395f; Body b=solve(p,bd); int coat=m.mat(0x7a2436),c2=m.mat(0x331824),metal=m.mat(0xc8a25a),steel=m.mat(0xd8e4f4,.08f),wood=m.mat(0x5a3a28); lanternBase(m,p,b,coat,c2,metal,.95f);
  m.group(0); V d=b.wd; m.cap(b.haR-d*.62f,b.haR+d*.78f,.02f,.02f,wood); m.cap(b.haR+d*.78f,b.haR+d*1.04f,.045f,.004f,steel); m.cap(b.haR+d*.74f,b.haR+d*.80f,.04f,.04f,metal); }
static void archer(Model&m,const Pose&p){ Build bd; Body b=solve(p,bd); int coat=m.mat(0x2f5a52),c2=m.mat(0x1d302f),metal=m.mat(0x9a9a6a),wood=m.mat(0x8a5a30),str=m.mat(0xe8e8f0,.2f); lanternBase(m,p,b,coat,c2,metal,.9f);
  m.group(0); V up{0,1,0},f=b.wd; V g=b.haL; V t=g+up*.40f-f*.13f,u=g-up*.40f-f*.13f; m.cap(g+f*.02f,mix(g,t,.55f)+f*.05f,.022f,.02f,wood); m.cap(mix(g,t,.55f)+f*.05f,t,.02f,.012f,wood); m.cap(g+f*.02f,mix(g,u,.55f)+f*.05f,.022f,.02f,wood); m.cap(mix(g,u,.55f)+f*.05f,u,.02f,.012f,wood);
  V nock=p.open>.05f?b.haR:mix(t,u,.5f); m.cap(t,nock,.006f,.006f,str); m.cap(u,nock,.006f,.006f,str); if(p.open>.05f) m.cap(nock,g+f*.18f,.010f,.010f,str); }
static void brute(Model&m,const Pose&p){ Build bd; bd.shW=.22f; bd.arm=.31f; Body b=solve(p,bd); int coat=m.mat(0x4a4038),c2=m.mat(0x2a2420),metal=m.mat(0x8894a8),wood=m.mat(0x4a3020); lanternBase(m,p,b,coat,c2,metal,1.38f);
  m.group(0); V d=b.wd; m.cap(b.haR-d*.25f,b.haR+d*.62f,.026f,.026f,wood); V side=norm(cross(d,V{0,1,.01f})); m.box(b.haR+d*.72f,{.13f,.12f,.20f},.02f,metal,d,norm(cross(side,d)),side); }
static void hiri(Model&m,const Pose&p){ Build bd; bd.hip=.80f;bd.leg=.41f;bd.shW=.19f;bd.arm=.29f; Body b=solve(p,bd);
  int skin=m.mat(0xc98d62,0,true),robe=m.mat(0xe06a1c),robe2=m.mat(0x9a2f1a),gold=m.mat(0xffcf5a,.25f),mask=m.mat(0xf4e6c8,0,true),dark=m.mat(0x2a1410),bead=m.mat(0x5a1a14);
  legs(m,b,robe2,skin,.06f);
  m.group(.06f); m.cap(b.pelvis+V{0,.08f,0},b.chest,.12f,.15f,robe); m.skirt(b.pelvis,mix((b.hipR+b.hipL)*.5f,(b.anR+b.anL)*.5f,.80f),.13f,.25f,robe);
  m.group(.03f); m.cap(b.shL+b.cy*.05f,b.pelvis-b.cx*.10f+b.cz*.05f+V{0,.06f,0},.10f,.08f,robe2);
  arms(m,b,skin,skin,skin,.052f);
  m.group(0); for(int i=0;i<9;i++){ float a=-1.35f+i*.3375f; m.ell(b.chest+b.cx*(sinf(a)*.15f)+b.cy*(.09f-cosf(a)*.13f)+b.cz*(.10f+.05f*cosf(a)),{.03f,.03f,.03f},bead);} 
  for(int s=0;s<2;s++){ V h=s?b.haL:b.haR,e=s?b.elL:b.elR; m.cap(mix(e,h,.72f),mix(e,h,.86f),.062f,.062f,gold);} 
  m.group(.02f); m.cap(b.neck,b.head,.055f,.055f,skin); m.ell(b.head,{.145f,.168f,.15f},skin,b.hx,b.hy,b.hz);
  m.group(0); m.ell(b.head+b.hz*.035f-b.hy*.01f,{.125f,.150f,.135f},mask,b.hx,b.hy,b.hz); m.cap(b.head+b.hy*.17f,b.head+b.hy*.27f,.05f,.055f,dark);
  for(int s=-1;s<=1;s+=2) m.ell(b.head+b.hx*(s*.055f)+b.hy*.01f+b.hz*.155f,{.035f,.012f,.03f},dark,b.hx-b.hy*(s*.3f),b.hy+b.hx*(s*.3f),b.hz);
  m.ell(b.head-b.hy*.075f+b.hz*.145f,{.045f,.012f,.03f},bead,b.hx,b.hy,b.hz); m.ell(b.head+b.hy*.075f+b.hz*.15f,{.02f,.02f,.03f},gold); }
// Hiri's two servants. Nobody sees them until they fall (chapter 2): dressed like the stagehands of a theatre, whom the audience agrees not to see. Tall, thin,
// a flat veil for a face, and hands as large as the prints they leave in the snow; her orange round the waist and the wrists.
// wd: where the right palm looks (the left one mirrors it); open: fingers spread; hair: how far the wrists are bent upwards.
static void greatHand(Model&m,V el,V ha,V palm,int s,float open,float bent,int cloth){   // s: 1 right, -1 left. The thumb is on the side of the body when the palm looks forward
  const float G=1.34f; V F=norm(norm(ha-el)*(1-bent)+V{0,bent,0}); palm=norm(palm-F*dot(palm,F)); V T=cross(F,palm)*(float)s; V c=ha+F*(.085f*G); m.group(.03f); m.ell(c,{.098f*G,.112f*G,.045f*G},cloth,T,F,palm); m.cap(ha-F*.03f,c,.05f,.060f*G,cloth);
  static const float L[4]={.165f,.200f,.186f,.140f}; const float curl=.50f-.42f*open;   // the first is beside the thumb
  for(int i=0;i<4;i++){ float u=1.5f-i; V d=norm(F+T*(u*(.05f+.16f*open))),k=c+(F*(.082f-.012f*fabsf(u))+T*(u*.050f))*G; V a=k+norm(d+palm*curl*.6f)*(L[i]*.55f*G),e=a+norm(d+palm*curl*1.7f)*(L[i]*.50f*G); m.group(.012f); m.cap(k,a,.029f*G,.025f*G,cloth); m.cap(a,e,.025f*G,.018f*G,cloth); }
  { V k=c+(F*-.045f+T*.070f)*G,d=norm(T*(.75f+.35f*open)+F*.75f+palm*.35f),a=k+d*(.090f*G),e=a+norm(d+F*.6f)*(.080f*G); m.group(.012f); m.cap(k,a,.037f*G,.031f*G,cloth); m.cap(a,e,.031f*G,.022f*G,cloth); } }
static void helper(Model&m,const Pose&p){ Build bd; bd.hs=.92f; bd.hip=.80f;bd.spine=.46f;bd.leg=.41f;bd.arm=.37f;bd.shW=.165f; Body b=solve(p,bd);
  int wrap=m.mat(0xa9b3c6),fold=m.mat(0x6d7890),hood=m.mat(0x4a5268),sash=m.mat(0xe06a1c),veil=m.mat(0xc2c9d8),hand=m.mat(0xe4dccb);
  legs(m,b,fold,wrap,.05f);
  m.group(.06f); m.cap(b.pelvis+V{0,.05f,0},b.chest,.085f,.125f,wrap); m.skirt(b.pelvis,mix((b.hipR+b.hipL)*.5f,(b.anR+b.anL)*.5f,.72f),.095f,.165f,fold);
  m.group(0); for(int i=0;i<3;i++) m.cap(mix(b.pelvis,b.chest,.30f+i*.24f)-b.cx*.03f,mix(b.pelvis,b.chest,.38f+i*.24f)+b.cx*.03f,.100f+.012f*i,.100f+.012f*i,i&1?wrap:fold);   // wound round and round
  m.cap(b.pelvis+b.cy*.05f-b.cx*.03f,b.pelvis+b.cy*.05f+b.cx*.03f,.108f,.108f,sash);
  m.group(.03f); strands(m,b,p,b.pelvis-b.cz*.09f+b.cy*.05f,.03f,2,.55f,.034f,.022f,p.cape,.2f,sash,-1,.2f,.02f);
  for(int s=1;s>=-1;s-=2){ V sh=s>0?b.shR:b.shL,el=s>0?b.elR:b.elL,ha=s>0?b.haR:b.haL; m.group(.02f); m.cap(sh,el,.058f,.046f,wrap); m.cap(el,ha,.046f,.040f,fold); m.group(0); m.cap(mix(el,ha,.76f),mix(el,ha,.92f),.056f,.056f,sash); greatHand(m,el,ha,V{p.wd.x*s,p.wd.y,p.wd.z},s,p.open,p.hair,hand); }
  m.group(.03f); m.cap(b.neck,b.head,.055f,.07f,hood); m.ell(b.head,{.142f,.150f,.148f},hood,b.hx,b.hy,b.hz); m.cap(b.head-b.hy*.06f-b.hz*.05f,b.neck-b.hy*.05f-b.hz*.05f,.115f,.135f,hood);   // the hood falls on the shoulders
  { V top=b.head+b.hy*.070f+b.hz*.138f,down=norm(b.hy*-1+b.hz*(.16f+.55f*p.cape)+V{0,-.30f,0}); m.group(.022f); for(int i=0;i<5;i++){ float u=(i-2)*.5f; V k=top+b.hx*(u*.105f)-b.hz*(.040f*u*u),e=k+down*(.30f-.05f*u*u+(i&1?.025f:0))+b.hx*(u*.050f)+b.hz*(i&1?.018f:0.f); m.cap(k,e,.026f,.033f,veil); }   // the veil hangs in folds from a band across the forehead
    m.group(0); for(int i=0;i<4;i++){ float u=-1+i*.5f,v=u+.5f; m.cap(top+b.hx*(u*.122f)-b.hz*(.046f*u*u-.012f),top+b.hx*(v*.122f)-b.hz*(.046f*v*v-.012f),.021f,.021f,sash); } } }
static void spirolo(Model&m,const Pose&p){ Build bd; bd.hip=.86f;bd.leg=.44f;bd.shW=.15f;bd.arm=.31f; Body b=solve(p,bd);
  int suit=m.mat(0x147a80),suit2=m.mat(0x0c3a48),pale=m.mat(0xe8f4ec),yel=m.mat(0xf8e060,.5f),dark=m.mat(0x101820);
  legs(m,b,suit2,suit,.05f); m.group(.04f); m.cap(b.pelvis,b.chest,.08f,.12f,suit); m.group(0); for(int i=0;i<3;i++) m.cap(mix(b.pelvis,b.chest,.15f+i*.35f)-b.cx*.02f,mix(b.pelvis,b.chest,.25f+i*.35f)+b.cx*.02f,.094f+.012f*i,.094f+.012f*i,i&1?yel:suit2);
  arms(m,b,suit,suit2,yel,.042f);
  m.group(.03f); strands(m,b,p,b.neck-b.cz*.06f,.05f,3,.95f,.05f,.03f,p.cape,.25f,yel,yel,.25f,.02f);
  m.group(.02f); m.ell(b.head,{.13f,.155f,.14f},pale,b.hx,b.hy,b.hz); m.group(.03f); m.ell(b.head+b.hy*.05f-b.hz*.04f,{.142f,.135f,.142f},suit2,b.hx,b.hy,b.hz);
  V q=b.head+b.hy*.12f-b.hz*.06f; for(int i=0;i<7;i++){ V n=q+norm(b.hy*(.9f-i*.28f)-b.hz*(.6f+i*.05f))*.06f; m.cap(q,n,.05f-.005f*i,.045f-.005f*i,suit2); q=n; }
  m.group(0); for(int s=-1;s<=1;s+=2) m.ell(b.head+b.hx*(s*.05f)+b.hy*.0f+b.hz*.13f,{.034f,.020f,.03f},yel,b.hx+b.hy*(s*.4f),b.hy-b.hx*(s*.4f),b.hz); (void)dark;
  sword(m,b.haR,b.wd,.42f,pale,dark,.018f); sword(m,b.haL,norm(V{-b.wd.x,b.wd.y,b.wd.z}),.42f,pale,dark,.018f); }
static void desiris(Model&m,const Pose&p){ Build bd; bd.hip=.82f;bd.leg=.42f;bd.shW=.15f; Body b=solve(p,bd);
  int skin=m.mat(0xe6e4f4,0,true),gown=m.mat(0x7fb8e0),gown2=m.mat(0xcfeaff,.10f),hair=m.mat(0xeaf4ff),hair2=m.mat(0xa8cdf0),ice=m.mat(0xb8f0ff,.6f),eye=m.mat(0x2458a8),deep=m.mat(0x2a4a86);
  m.group(.06f); m.cap(b.pelvis+V{0,.10f,0},b.chest,.085f,.115f,deep); m.cap(b.pelvis+V{0,.05f,0},b.pelvis+V{0,-.35f,0}-b.cz*.03f,.10f,.18f,gown); m.skirt(b.pelvis+V{0,-.35f,0}-b.cz*.03f,V{b.pelvis.x,.14f,b.pelvis.z-.06f},.18f,.28f,gown2);
  m.group(.04f); m.cap(b.shR,b.elR,.05f,.045f,skin); m.cap(b.elR,b.haR,.05f,.10f,gown2); m.group(.04f); m.cap(b.shL,b.elL,.05f,.045f,skin); m.cap(b.elL,b.haL,.05f,.10f,gown2); m.group(0); m.ell(b.haR,{.045f,.045f,.045f},skin); m.ell(b.haL,{.045f,.045f,.045f},skin);
  m.group(.05f); strands(m,b,p,b.chest+b.cy*.05f-b.cz*.08f,.15f,5,.95f,.045f,.07f,p.cape,.08f,gown,gown2,.3f,.06f);
  m.group(.02f); m.cap(b.neck-b.cy*.03f,b.head,.045f,.045f,skin); m.ell(b.head,{.138f,.158f,.142f},skin,b.hx,b.hy,b.hz); eyes(m,b,.15f,eye,.36f,-.10f);
  m.group(.03f); m.ell(b.head+b.hy*.035f-b.hz*.035f,{.168f,.168f,.158f},hair,b.hx,b.hy,b.hz); for(int s=-1;s<=1;s+=2){ m.cap(b.head+b.hx*(s*.05f)+b.hy*.13f+b.hz*.10f,b.head+b.hx*(s*.14f)+b.hy*.0f+b.hz*.08f,.045f,.035f,hair); m.cap(b.head+b.hx*(s*.14f)+b.hz*.08f,b.head+b.hx*(s*.15f)-b.hy*.36f+b.hz*.08f,.035f,.02f,hair2);} 
  { Body c=b;c.cx=b.hx;c.cz=b.hz; m.group(.05f); strands(m,c,p,b.head-b.hz*.10f,.11f,4,.98f,.075f,.04f,p.hair,.06f,hair,hair2,.15f,.03f);} 
  m.group(0); for(int i=-2;i<=2;i++) m.cap(b.head+b.hx*(i*.05f)+b.hy*(.165f-abs(i)*.012f)+b.hz*.05f,b.head+b.hx*(i*.075f)+b.hy*(.32f-abs(i)*.05f)+b.hz*.03f,.02f,.004f,ice); }
static void doll(Model&m,const Pose&p,bool red){ Build bd; bd.hip=.46f;bd.spine=.34f;bd.leg=.24f;bd.arm=.22f;bd.shW=.13f; Body b=solve(p,bd);
  int skin=m.mat(0xfff6f0,.05f,true),kim=m.mat(red?0xb01c30:0x1e1a26),kim2=m.mat(red?0x1e1a26:0xb01c30),gold=m.mat(0xf0b848,.12f),hair=m.mat(0x17121c),lip=m.mat(0xe01830,.25f),eye=m.mat(0x100c14),blush=m.mat(0xf8b8b0);
  legs(m,b,skin,gold,.042f); m.group(.05f); m.cap(b.pelvis+V{0,.08f,0},b.chest,.115f,.125f,kim); m.skirt(b.pelvis,V{b.pelvis.x*.6f,.13f,b.pelvis.z*.6f+.02f},.145f,.225f,kim);
  m.group(0); m.cap(b.pelvis+V{0,.10f,0}-b.cx*.03f,b.pelvis+V{0,.10f,0}+b.cx*.03f,.138f,.138f,kim2); m.cap(b.pelvis+V{0,.10f,0}-b.cx*.035f,b.pelvis+V{0,.10f,0}+b.cx*.035f,.141f,.0f,gold); m.box(b.pelvis+V{0,.12f,0}-b.cz*.16f,{.11f,.08f,.03f},.02f,gold,b.cx,b.cy,b.cz);
  for(int s=0;s<2;s++){ V sh=s?b.shL:b.shR,h=s?b.haL:b.haR,e=s?b.elL:b.elR; m.group(.03f); m.cap(sh,e,.06f,.06f,kim); m.cap(e,mix(e,h,.8f),.06f,.075f,kim); m.cap(mix(e,h,.8f),mix(e,h,.7f)-V{0,.19f,0},.06f,.05f,kim); m.group(0); m.ell(h,{.038f,.038f,.038f},skin);} 
  float R=.185f; V h=b.head+b.hy*.03f; b.head=h; m.group(.02f); m.ell(h,{R,R*1.0f,R*.95f},skin,b.hx,b.hy,b.hz); eyes(m,b,R,eye,.40f,-.08f,1.15f);
  m.group(0); m.ell(h-b.hy*.095f+b.hz*(R*.80f),{.042f,.018f,.03f},lip,b.hx,b.hy,b.hz); for(int s=-1;s<=1;s+=2) m.ell(h+b.hx*(s*.105f)-b.hy*.065f+b.hz*(R*.68f),{.03f,.018f,.03f},blush,b.hx,b.hy,b.hz);
  m.group(.03f); m.ell(h+b.hy*.045f-b.hz*.04f,{R*1.13f,R*1.05f,R*1.05f},hair,b.hx,b.hy,b.hz); m.box(h+b.hy*.095f+b.hz*(R*.72f),{R*.72f,.03f,.02f},.025f,hair,b.hx,b.hy,b.hz); for(int s=-1;s<=1;s+=2) m.cap(h+b.hx*(s*R*.98f)+b.hy*.02f+b.hz*.05f,h+b.hx*(s*R*.98f)-b.hy*.17f+b.hz*.05f,.045f,.05f,hair); m.ell(h+b.hy*.22f-b.hz*.05f,{.09f,.07f,.09f},hair,b.hx,b.hy,b.hz);
  m.group(0); m.cap(h+b.hy*.22f-b.hx*.19f-b.hz*.04f,h+b.hy*.25f+b.hx*.19f-b.hz*.04f,.012f,.012f,gold); m.ell(h+b.hy*.25f+b.hx*.19f-b.hz*.04f,{.035f,.035f,.035f},lip); }
static void dollR(Model&m,const Pose&p){doll(m,p,true);} static void dollB(Model&m,const Pose&p){doll(m,p,false);}
// The giants of the bridge: seen from the waist up, so that the whole picture goes to the face. Thin eyes that burn, brows that come down
// to the nose, and a mouth too wide for a doll: `open` is how far it laughs, `glow` how much the eyes burn. The jaw is a piece of wood that drops, as on a puppet.
static void giant(Model&m,const Pose&p,bool red){ Build bd; bd.hip=.10f;bd.spine=.40f;bd.leg=.24f;bd.arm=.30f;bd.shW=.20f; Body b=solve(p,bd);
  int skin=m.mat(0xfff4ee,.10f,true),shade=m.mat(0xd8b8c4,.04f,true),kim=m.mat(red?0xb01c30:0x26202f),kim2=m.mat(red?0x26202f:0xb01c30),gold=m.mat(0xf0b848,.15f),hair=m.mat(0x17121c),lip=m.mat(0xe01830,.45f),dark=m.mat(0x16060c),teeth=m.mat(0xf6ead2,.30f),eye=m.mat(red?0xffb030:0xff4a3a,.95f),pup=m.mat(0x12060a),blush=m.mat(0xf08a90,.1f),line=m.mat(0x3a1420);
  m.group(.05f); m.cap(b.pelvis-V{0,.12f,0},b.chest,.19f,.185f,kim); m.cap(b.shR,b.shL,.105f,.105f,kim); m.group(0); m.cap(b.pelvis-b.cx*.03f+V{0,.02f,0},b.pelvis+b.cx*.03f+V{0,.02f,0},.205f,.205f,kim2);
  for(int q=-1;q<=1;q+=2) m.cap(b.neck+b.cx*(q*.085f)+b.cz*.125f,b.pelvis+b.cx*(q*-.02f)+b.cz*.185f+V{0,.13f,0},.034f,.032f,q<0?kim2:gold);
  for(int q=0;q<2;q++){ V sh=q?b.shL:b.shR,h=q?b.haL:b.haR,e=q?b.elL:b.elR; V d=norm(h-e); m.group(.03f); m.cap(sh,e,.10f,.095f,kim); m.cap(e,mix(e,h,.85f),.095f,.115f,kim); m.cap(mix(e,h,.85f),mix(e,h,.72f)-V{0,.22f,0},.085f,.06f,kim); m.group(.008f); V u=norm(cross(d,V{0,0,1})),v=cross(d,u); m.ell(h+d*.03f,{.058f,.058f,.058f},skin); for(int k=0;k<4;k++){ float a=(k-1.5f)*.42f; V o=u*sinf(a)+d*cosf(a); V r=h+d*.03f+o*.05f,t=r+norm(o*.8f+v*-.25f+d*.35f)*.085f,z=t+norm(o*.35f+v*-.75f+d*.45f)*.075f; m.cap(r,t,.020f,.017f,skin); m.cap(t,z,.017f,.009f,skin); } }
  float R=.235f; V h=b.head+b.hy*.09f; const V x=b.hx,y=b.hy,z=b.hz; m.group(.02f); m.cap(b.neck,h-y*.12f,.075f,.075f,skin); m.ell(h,{R*1.02f,R*.98f,R*.93f},skin,x,y,z);
  const float o=p.open; V j=h-y*(.105f+o*.085f)+z*(R*.30f); m.ell(j,{.135f-.015f*o,.075f,.135f},skin,x,y,z);                                                       // the jaw
  m.group(0); const V mo=h-y*(.075f+o*.040f)+z*(R*.735f); const float mh=.012f+.052f*o; m.ell(mo,{.118f,mh+.012f,.062f},lip,x,y,z); m.ell(mo+z*.012f,{.106f,mh,.058f},dark,x,y,z);
  if(o>.05f) for(int k=-3;k<=3;k++){ float a=k*.300f; V c=mo+x*(.100f*sinf(a*1.05f))+z*(.066f*cosf(a)-.002f); float up=mh*sqrtf(std::max(0.f,1-powf(k/3.7f,2))); m.box(c+y*(up*.62f),{.0092f,.013f+.004f*o,.006f},.002f,teeth,x,y,z); m.box(c-y*(up*.66f),{.0086f,.009f+.003f*o,.006f},.002f,teeth,x,y,z); }
  for(int q=-1;q<=1;q+=2){ m.cap(mo+x*(q*.108f)+z*-.002f,mo+x*(q*.158f)+y*(.052f+.010f*o)-z*.052f,.0105f,.004f,lip); m.cap(h+x*(q*.120f)-y*(.055f+o*.030f)+z*(R*.80f),h+x*(q*.105f)-y*(.135f+o*.075f)+z*(R*.62f),.0045f,.0045f,line);   // a grin that climbs, and the slot of a puppet's jaw
    V e=h+x*(q*.088f)+y*.030f+z*(R*.80f); V ex=norm(x+y*(q*.36f)-z*(q*.34f)),ey=norm(y-x*(q*.36f)); m.ell(e,{.062f,.024f,.030f},line,ex,ey,z); m.ell(e+z*.010f-y*.002f,{.052f,.0165f,.028f},eye,ex,ey,z); m.ell(e+z*.026f-x*(q*.006f)-y*.002f,{.0085f,.018f,.014f},pup,x,y,z);
    m.cap(e+x*(q*-.046f)+y*.020f+z*.022f,e+x*(q*.070f)+y*.066f-z*.024f,.0135f,.0055f,hair); m.ell(h+x*(q*.150f)-y*.035f+z*(R*.66f),{.034f,.020f,.026f},blush,x,y,z); }
  m.ell(h-y*.012f+z*(R*.94f),{.013f,.010f,.012f},shade,x,y,z);
  m.group(.03f); m.ell(h+y*.060f-z*.050f,{R*1.13f,R*1.05f,R*1.05f},hair,x,y,z); m.box(h+y*.142f+z*(R*.66f),{R*.74f,.036f,.03f},.028f,hair,x,y,z); for(int q=-1;q<=1;q+=2) m.cap(h+x*(q*R*.99f)+y*.03f+z*.04f,h+x*(q*R*1.02f)-y*.26f+z*.03f,.054f,.058f,hair); m.ell(h+y*.29f-z*.06f,{.115f,.09f,.115f},hair,x,y,z); m.cap(h-y*.05f-z*.16f,b.chest-b.cz*.18f-V{0,.10f,0},.17f,.12f,hair);
  m.group(0); m.cap(h+y*.29f-x*.27f-z*.05f,h+y*.33f+x*.27f-z*.05f,.014f,.014f,gold); for(int k=0;k<5;k++){ float a=k*1.2566f; m.ell(h+y*.33f+x*.27f-z*.03f+(x*sinf(a)+y*cosf(a))*.036f,{.026f,.026f,.018f},lip,x,y,z); } m.ell(h+y*.33f+x*.27f-z*.01f,{.016f,.016f,.016f},gold); }
static void giantR(Model&m,const Pose&p){giant(m,p,true);} static void giantB(Model&m,const Pose&p){giant(m,p,false);}
static void amblico(Model&m,const Pose&p){ Build bd; bd.hip=.80f;bd.leg=.41f; Body b=solve(p,bd);
  int skin=m.mat(0xd8c4c8,0,true),coat=m.mat(0x4a2470),coat2=m.mat(0x24123c),silver=m.mat(0xd8dcf0,.10f),hair=m.mat(0xb8b0d0),mask=m.mat(0xe8ecff,.35f),eye=m.mat(0xd060ff,1),dark=m.mat(0x17101f);
  legs(m,b,coat2,dark,.058f); m.group(.05f); m.cap(b.pelvis+V{0,.07f,0},b.chest,.10f,.135f,coat); m.skirt(b.pelvis,mix((b.hipR+b.hipL)*.5f,(b.knR+b.knL)*.5f,.8f),.11f,.17f,coat); m.group(0); m.cap(b.chest+b.cz*.10f+b.cy*.07f,b.pelvis+b.cz*.12f,.03f,.02f,silver);
  arms(m,b,coat,coat2,skin,.048f); m.group(.05f); strands(m,b,p,b.chest-b.cz*.08f,.15f,5,.86f,.05f,.075f,p.cape,.16f,coat,coat2,.35f,.05f);
  m.group(.03f); m.cap(b.shR+b.cy*.05f,b.shL+b.cy*.05f,.07f,.07f,coat2); m.cap(b.neck-b.cx*.1f-b.cz*.05f,b.neck-b.cx*.12f+b.cy*.12f-b.cz*.06f,.05f,.02f,coat); m.cap(b.neck+b.cx*.1f-b.cz*.05f,b.neck+b.cx*.12f+b.cy*.12f-b.cz*.06f,.05f,.02f,coat);
  m.group(.02f); m.ell(b.head,{.138f,.158f,.142f},skin,b.hx,b.hy,b.hz); m.group(0); eyes(m,b,.15f,dark,.36f,-.08f); m.group(0); m.ell(b.head+b.hx*.055f+b.hz*.035f,{.095f,.145f,.125f},mask,b.hx,b.hy,b.hz); m.ell(b.head+b.hx*.062f-b.hy*.01f+b.hz*.155f,{.028f,.028f,.02f},eye,b.hx,b.hy,b.hz);
  m.group(.03f); m.ell(b.head+b.hy*.045f-b.hz*.04f,{.165f,.16f,.158f},hair,b.hx,b.hy,b.hz); for(int i=-2;i<=2;i++) m.cap(b.head+b.hx*(i*.055f)+b.hy*.13f+b.hz*.08f,b.head+b.hx*(i*.075f-.03f)+b.hy*(.05f-abs(i)*.03f)+b.hz*.15f,.04f,.015f,hair); for(int i=0;i<4;i++) m.cap(b.head+b.hx*((i-1.5f)*.08f)-b.hz*.1f,b.head+b.hx*((i-1.5f)*.11f)-b.hz*.17f-b.hy*.18f,.06f,.02f,hair); }
static void king(Model&m,const Pose&p){ Build bd; bd.hip=.86f;bd.leg=.44f;bd.shW=.21f;bd.arm=.31f;bd.spine=.46f; Body b=solve(p,bd);
  int skin=m.mat(0xd0a488,0,true),coat=m.mat(0x2a2030),red=m.mat(0x8a1626),fur=m.mat(0xe8e0d4),gold=m.mat(0xf4bc48,.18f),beard=m.mat(0x5c5450),eye=m.mat(0x16121a),steel=m.mat(0xf0e4d0,.12f);
  legs(m,b,coat,coat,.068f); m.group(.05f); m.cap(b.pelvis+V{0,.08f,0},b.chest,.13f,.165f,coat); m.skirt(b.pelvis,mix((b.hipR+b.hipL)*.5f,(b.knR+b.knL)*.5f,.95f),.14f,.21f,coat); m.group(0); m.cap(b.pelvis+V{0,.08f,0}-b.cx*.03f,b.pelvis+V{0,.08f,0}+b.cx*.03f,.145f,.145f,gold); m.cap(b.chest+b.cz*.14f+b.cy*.05f,b.pelvis+b.cz*.17f-V{0,.3f,0},.025f,.025f,gold);
  arms(m,b,coat,red,coat,.056f); m.group(.05f); strands(m,b,p,b.chest-b.cz*.10f,.21f,7,.98f,.06f,.085f,p.cape,.09f,red,fur,.32f,.08f);
  m.group(.05f); for(int i=-3;i<=3;i++) m.ell(b.chest+b.cx*(i*.078f)+b.cy*(.10f-abs(i)*.015f)+b.cz*(.10f-abs(i)*.03f),{.075f,.07f,.07f},fur); for(int i=-2;i<=2;i++) m.ell(b.chest+b.cx*(i*.09f)+b.cy*.11f-b.cz*.08f,{.08f,.08f,.07f},fur);
  m.group(.02f); m.ell(b.head,{.145f,.165f,.15f},skin,b.hx,b.hy,b.hz); eyes(m,b,.155f,eye,.36f,.0f,.85f); m.group(.03f); m.ell(b.head-b.hy*.09f+b.hz*.055f,{.12f,.10f,.10f},beard,b.hx,b.hy,b.hz); m.cap(b.head-b.hy*.12f+b.hz*.09f,b.head-b.hy*.25f+b.hz*.10f,.07f,.02f,beard); m.ell(b.head+b.hy*.04f-b.hz*.05f,{.158f,.155f,.145f},beard,b.hx,b.hy,b.hz);
  m.group(0); m.cap(b.head+b.hy*.105f-b.hx*.01f,b.head+b.hy*.135f+b.hx*.01f,.148f,.148f,gold); for(int i=0;i<8;i++){ float a=i*PI/4; V c=b.head+b.hx*(sinf(a)*.135f)+b.hz*(cosf(a)*.135f); m.cap(c+b.hy*.14f,c+b.hy*(i%2?.21f:.27f),.026f,.008f,gold);} 
  sword(m,b.haR,b.wd,.92f,steel,gold,.03f); }
static void villager(Model&m,const Pose&p,int v){ static int cs[3][3]={{0x5a4a3a,0x3a3028,0xc89868},{0x3a4a5a,0x28303c,0xe0b890},{0x5a3444,0x38222c,0xb88058}}; Build bd; if(v==2){bd.hip=.52f;bd.leg=.27f;bd.spine=.34f;bd.arm=.22f;} Body b=solve(p,bd);
  int coat=m.mat(cs[v][0]),c2=m.mat(cs[v][1]),skin=m.mat(cs[v][2],0,true),glow=m.mat(0xffc060,1),dark=m.mat(0x201814),eye=m.mat(0x181014);
  legs(m,b,c2,dark,.055f); m.group(.06f); m.cap(b.pelvis+V{0,.05f,0},b.chest,.12f,.15f,coat); m.skirt(b.pelvis,mix((b.hipR+b.hipL)*.5f,(b.anR+b.anL)*.5f,.85f),.13f,.23f,coat); arms(m,b,coat,coat,skin,.052f);
  m.group(.03f); m.cap(b.shR+b.cy*.05f,b.shL+b.cy*.05f,.09f,.09f,c2); m.group(.02f); m.ell(b.head,{.14f,.155f,.14f},skin,b.hx,b.hy,b.hz); eyes(m,b,.15f,eye,.36f,-.08f,.9f); m.group(.03f); m.ell(b.head+b.hy*.035f-b.hz*.045f,{.178f,.18f,.165f},c2,b.hx,b.hy,b.hz); m.cap(b.head+b.hy*.12f-b.hz*.06f,b.head+b.hy*.18f-b.hz*.16f,.09f,.03f,c2);
  m.group(0); V l=b.haR-V{0,.17f,0}+V{0,0,.03f}; m.cap(b.haR,l+V{0,.08f,0},.008f,.008f,dark); m.ell(l,{.065f,.08f,.065f},glow); m.cap(l+V{0,.075f,0},l+V{0,.09f,0},.04f,.03f,dark); }
// The man who carries Mochi. He looks like the villain of the story: tall, long black hair, a red cape with a collar up to his cheeks. He has no power at all.
static void manMan(Model&m,const Pose&p){ Build bd; bd.hip=.84f;bd.leg=.388f;bd.shW=.18f;bd.arm=.29f; Body b=solve(p,bd); int coat=m.mat(0x24203a),c2=m.mat(0x15121f),skin=m.mat(0xf2d6c8,0,true),red=m.mat(0xc41c2e),red2=m.mat(0x6e0c1c),gold=m.mat(0xf0c060,.10f),hair=m.mat(0x20203c),hair2=m.mat(0x3f4478),white=m.mat(0xe8e2ea),eye=m.mat(0xe0203a,.45f,true),brow=m.mat(0x17131f,0,true),lip=m.mat(0x9a4a56,0,true),silver=m.mat(0xc8ccdc);
  legs(m,b,c2,c2,.056f); m.group(.05f); m.cap(b.pelvis+V{0,.08f,0},b.chest,.098f,.140f,coat); m.skirt(b.pelvis+V{0,.02f,0},mix((b.hipR+b.hipL)*.5f,(b.knR+b.knL)*.5f,.62f)-b.cz*.02f,.105f,.158f,coat); m.group(0); m.ell(b.pelvis+b.cy*.085f,{.124f,.026f,.122f},gold,b.cx,b.cy,b.cz); for(int i=0;i<3;i++) m.ell(mix(b.pelvis,b.chest,.45f+.22f*i)+b.cz*(.112f+.012f*i),{.014f,.014f,.012f},silver);
  arms(m,b,coat,coat,c2,.048f); if(p.open>.3f){ m.group(.01f); m.ell(b.haR,{.050f,.055f,.046f},skin,b.cx,b.cy,b.cz); m.cap(b.haR+V{0,.03f,0},b.haR+V{.006f,.03f+.165f*p.open,.006f},.025f,.018f,skin); }      // one finger, up
  m.group(.05f); strands(m,b,p,b.chest+b.cy*.05f-b.cz*.09f,.20f,7,1.06f,.058f,.090f,p.cape,.12f,red,red2,.34f,.08f);
  m.group(.04f); m.cap(b.shR+b.cy*.03f,b.shR-b.cx*.035f-b.cy*.10f-b.cz*.02f,.080f,.070f,red); m.cap(b.shL+b.cy*.03f,b.shL+b.cx*.035f-b.cy*.10f-b.cz*.02f,.080f,.070f,red); m.cap(b.shR+b.cy*.045f-b.cz*.03f,b.shL+b.cy*.045f-b.cz*.03f,.072f,.072f,red);
  for(int s=-1;s<=1;s+=2){ m.group(.03f); for(int k=0;k<4;k++){ float a=.55f+k*.42f; V o=b.cx*(s*sinf(a)*.125f)+b.cz*(cosf(a)*.105f-.015f); m.cap(b.neck-b.cy*.03f+o,b.neck+b.cy*(.215f-.020f*k)+o*1.95f,.034f,.016f,red); } m.group(0); m.cap(b.neck-b.cy*.03f+b.cx*(s*.066f)+b.cz*.078f,b.neck+b.cy*.222f+b.cx*(s*.140f)+b.cz*.140f,.014f,.010f,gold); }      // the collar
  m.group(0); m.ell(b.chest+b.cy*.065f+b.cz*.135f,{.036f,.036f,.018f},gold,b.cx,b.cy,b.cz); m.ell(b.chest+b.cy*.060f+b.cz*.150f,{.016f,.014f,.010f},red2,b.cx,b.cy,b.cz);
  m.group(.02f); m.cap(b.neck-b.cy*.02f,b.head,.05f,.05f,skin); m.ell(b.head,{.134f,.162f,.140f},skin,b.hx,b.hy,b.hz); m.ell(b.head-b.hy*.10f+b.hz*.045f,{.075f,.062f,.070f},skin,b.hx,b.hy,b.hz);
  m.group(0); for(int s=-1;s<=1;s+=2){ if(p.open>.8f) m.cap(b.head+b.hx*(s*.028f)-b.hy*.014f+b.hz*.144f,b.head+b.hx*(s*.080f)-b.hy*.012f+b.hz*.128f,.0075f,.006f,brow); else m.ell(b.head+b.hx*(s*.052f)-b.hy*.012f+b.hz*.134f,{.027f,.0145f,.014f},eye,b.hx+b.hy*(s*.30f),b.hy-b.hx*(s*.30f),b.hz); m.cap(b.head+b.hx*(s*.022f)+b.hy*.014f+b.hz*.142f,b.head+b.hx*(s*.088f)+b.hy*.040f+b.hz*.122f,.010f,.007f,brow); } m.cap(b.head-b.hy*.092f+b.hz*.128f-b.hx*.020f,b.head-b.hy*.084f+b.hz*.126f+b.hx*.026f,.007f,.006f,lip);
  m.group(.03f); m.ell(b.head+b.hy*.045f-b.hz*.040f,{.160f,.158f,.155f},hair,b.hx,b.hy,b.hz);
  m.group(.012f); for(int k=0;k<9;k++){ float a=-1.5f+k*.375f; V r0=b.head+b.hy*.075f-b.hz*.03f; V d=norm(b.hx*sinf(a)+b.hy*(.35f+.75f*cosf(a))-b.hz*(.55f+.25f*(k&1))); m.cap(r0+d*.08f,r0+d*(.225f+.045f*(k%3)),.052f,.008f,k&1?hair2:hair); }      // swept back, in spikes
  m.group(.012f); for(int i=-2;i<=2;i++) m.cap(b.head+b.hx*(i*.046f+.02f)+b.hy*.135f+b.hz*.075f,b.head+b.hx*(i*.062f+(i<1?-.008f:.008f))+b.hy*(i==0?.028f:.050f-abs(i)*.022f)+b.hz*.148f,.036f,.008f,i==1?white:hair);
  for(int s=-1;s<=1;s+=2) m.cap(b.head+b.hx*(s*.130f)+b.hy*.05f+b.hz*.06f,b.head+b.hx*(s*.146f)-b.hy*.225f+b.hz*.085f,.034f,.008f,hair2);
  { Body c=b;c.cx=b.hx;c.cz=b.hz; m.group(.04f); strands(m,c,p,b.head-b.hz*.12f+b.hy*.02f,.10f,5,.66f,.062f,.018f,p.hair,.14f,hair,hair2,.16f,.03f);} }
static void villA(Model&m,const Pose&p){villager(m,p,0);} static void villB(Model&m,const Pose&p){villager(m,p,1);} static void villC(Model&m,const Pose&p){villager(m,p,2);}
// The hooded figure of the dream: Clare's own outline with the light taken out.
static void shadow(Model&m,const Pose&p){ Build bd; Body b=solve(p,bd); int blk=m.mat(0x0c0a16),edge=m.mat(0x1c1a34),blade=m.mat(0xdff4ff,.9f);
  legs(m,b,blk,blk,.058f); m.group(.06f); m.cap(b.pelvis+V{0,.05f,0},b.chest,.12f,.14f,blk); m.skirt(b.pelvis,mix((b.hipR+b.hipL)*.5f,(b.anR+b.anL)*.5f,.7f),.12f,.2f,blk); arms(m,b,blk,blk,blk,.05f); m.group(.05f); strands(m,b,p,b.chest+b.cy*.06f-b.cz*.09f,.15f,6,.82f,.06f,.08f,p.cape,.12f,blk,edge,.28f,.07f);
  m.group(.04f); m.ell(b.head+b.hy*.01f,{.17f,.18f,.17f},blk,b.hx,b.hy,b.hz); m.cap(b.head+b.hy*.1f,b.head+b.hy*.12f-b.hz*.2f,.12f,.04f,edge); sword(m,b.haR,b.wd,.82f,blade,edge); }

// The Seamstress: a sewing machine in the shape of a woman. A spool of thread for a
// skirt, a pincushion for a hat, a needle for an arm, a wound spring for a heart.
// The Haberdasher, who waits between two chapters: very tall, a hat as wide as a table, a tailor's tape over her eyes. Her dress is a toile: the bare cloth in which one tries a garment before cutting it.
static void mercer(Model&m,const Pose&p){ Build bd; bd.hs=.94f; bd.hip=.98f;bd.spine=.50f;bd.leg=.50f;bd.shW=.150f;bd.arm=.34f; Body b=solve(p,bd);
  int skin=m.mat(0xf4e6de,0,true),robe=m.mat(0xe6dcc8),robe2=m.mat(0xbfae98),in=m.mat(0x8c2440),glove=m.mat(0xf8e8de,.10f),hair=m.mat(0x2a2138),hair2=m.mat(0x4a3a5e),tape=m.mat(0xf6d873,.16f,true),tick=m.mat(0x2a2030,0,true),lip=m.mat(0x8c2440,0,true),hat=m.mat(0x15121f),band=m.mat(0x8c2440),steel=m.mat(0xcfd8ea,.15f);
  m.group(.06f); m.cap(b.pelvis+V{0,.08f,0},b.chest,.085f,.118f,robe); m.skirt(b.pelvis+V{0,.10f,0},V{b.pelvis.x*.5f,.10f,b.pelvis.z*.5f-.03f},.105f,.30f,robe);
  m.group(0); m.cap(b.pelvis+V{0,.13f,0}-b.cx*.02f,b.pelvis+V{0,.13f,0}+b.cx*.02f,.112f,.112f,band); m.cap(b.chest+b.cy*.08f+b.cz*.085f,b.pelvis+V{0,.16f,0}+b.cz*.105f,.030f,.020f,in); m.cap(b.pelvis+V{0,.10f,0}+b.cz*.13f,V{b.pelvis.x*.5f,.16f,b.pelvis.z*.5f+.26f},.016f,.034f,robe2);
  for(int s=0;s<2;s++){ V sh=s?b.shL:b.shR,h=s?b.haL:b.haR,e=s?b.elL:b.elR; V d=norm(h-e),w=mix(e,h,.80f); m.group(.035f); m.cap(sh,e,.062f,.066f,robe); m.cap(e,w,.066f,.088f,robe); V dn{mix(e,w,.55f).x,std::max(.20f,w.y-.50f),mix(e,w,.55f).z-.02f}; m.cap(w-V{0,.02f,0},mix(w,dn,.6f),.076f,.090f,robe); m.cap(mix(e,w,.4f),mix(mix(e,w,.4f),dn,.8f),.070f,.080f,robe); m.cap(mix(w,dn,.75f),dn,.086f,.070f,robe2);
    m.group(0); m.cap(w-d*.005f,w+d*.022f,.082f,.080f,in); m.group(.012f); m.cap(w,h,.030f,.030f,glove); V up=p.open>.5f?V{0,1,0}:V{0,-1,0}; V side=norm(cross(d,V{0,1,.01f})); m.ell(h+d*.035f,{.044f,.018f,.052f},glove,side,norm(cross(side,d)),d); for(int k=-1;k<=2;k++){ V r0=h+d*.075f+side*((k-.5f)*.021f); m.cap(r0,r0+d*(.075f-.010f*abs(k-1))+up*.012f+side*((k-.5f)*.006f),.0125f,.0085f,glove); } float th=s?-1.f:1.f; m.cap(h+d*.01f-side*(th*-.036f),h+d*.055f-side*(th*-.074f)+V{0,.012f,0},.014f,.010f,glove); }
  m.group(0); m.cap(b.pelvis+V{0,.10f,0}+b.cx*.115f+b.cz*.03f,b.pelvis+V{0,-.12f,0}+b.cx*.150f+b.cz*.05f,.006f,.006f,band); for(int s=-1;s<=1;s+=2){ V o=b.pelvis+V{0,-.13f,0}+b.cx*.152f+b.cz*.055f; m.ell(o+b.cz*(s*.028f),{.012f,.026f,.024f},steel); m.cap(o-V{0,.03f,0}+b.cz*(s*.012f),o-V{0,.20f,0}-b.cz*(s*.022f),.012f,.004f,steel);} 
  m.group(.02f); m.cap(b.neck-b.cy*.04f,b.head,.040f,.040f,skin); m.ell(b.head,{.126f,.158f,.134f},skin,b.hx,b.hy,b.hz); m.group(0); m.ell(b.head-b.hy*.092f+b.hz*.116f,{.024f,.010f,.014f},lip,b.hx,b.hy,b.hz); m.ell(b.head-b.hy*.042f+b.hz*.134f,{.012f,.022f,.014f},skin,b.hx,b.hy,b.hz);
  if(p.cape>.5f){ int eye=m.mat(0x3f7ce8,.45f,true); eyes(m,b,.158f,eye,.33f,.10f,.66f); for(int s=-1;s<=1;s+=2){ V q=b.neck+b.cx*(s*.075f)+b.cz*.060f-b.cy*.03f; m.cap(q,q-V{0,.46f,0}+b.cz*.055f,.020f,.020f,tape); } }   // the tape is round her neck
  else m.ell(b.head+b.hy*.036f,{.139f,.046f,.147f},tape,b.hx,b.hy,b.hz); if(p.cape<=.5f) for(int i=-3;i<=3;i++){ float a=i*.30f; V c=b.head+b.hx*(sinf(a)*.137f)+b.hz*(cosf(a)*.145f)+b.hy*(i&1?.022f:.034f); m.box(c,{.0065f,i&1?.016f:.028f,.008f},.001f,tick,b.hx,b.hy,b.hz);} 
  m.group(.03f); m.ell(b.head+b.hy*.045f-b.hz*.045f,{.146f,.150f,.136f},hair,b.hx,b.hy,b.hz); for(int s=-1;s<=1;s+=2) m.cap(b.head+b.hx*(s*.128f)+b.hy*.06f+b.hz*.055f,b.head+b.hx*(s*.142f)-b.hy*.44f+b.hz*.070f,.030f,.016f,hair2);
  { Body c=b;c.cx=b.hx;c.cz=b.hz; m.group(.05f); strands(m,c,p,b.head-b.hz*.10f,.10f,4,1.20f,.072f,.036f,p.hair,.05f,hair,hair2,.12f,.03f);} 
  { const V fy=b.hy,fz=b.hz; const float T=.30f; b.hy=fy*cosf(T)-fz*sinf(T); b.hz=fz*cosf(T)+fy*sinf(T); V c=b.head+fy*.125f-fz*.045f; m.group(.03f); m.ell(c,{.41f,.022f,.39f},hat,b.hx,b.hy,b.hz); m.cap(c,c+b.hy*.12f,.128f,.110f,hat); m.group(0); m.cap(c+b.hy*.030f,c+b.hy*.050f,.137f,.135f,band); V k=c+b.hx*.13f+b.hy*.045f+b.hz*.02f; m.cap(k,k+b.hx*.13f+b.hy*.26f-b.hz*.05f,.008f,.005f,steel); m.ell(k+b.hx*.13f+b.hy*.26f-b.hz*.05f,{.012f,.030f,.012f},steel);
    for(int i=0;i<14;i++){ float a=PI*.62f+i*(PI*.76f/13); V q=c+b.hx*(sinf(a)*.385f)+b.hz*(cosf(a)*.365f); m.cap(q,q-V{0,.18f+.05f*(i%3),0},.005f,.005f,in); m.ell(q-V{0,.19f+.05f*(i%3),0},{.012f,.016f,.012f},band);} } }
static void seam(Model&m,const Pose&p){ Build bd; bd.hip=.86f;bd.spine=.40f;bd.shW=.17f;bd.arm=.32f; Body b=solve(p,bd);
  int brass=m.mat(0xc08a3a,.06f),dark=m.mat(0x4a3020),wood=m.mat(0x7a4c2a),thread=m.mat(0x24407e),thread2=m.mat(0x3a62b4),porc=m.mat(0xf6efe4,.05f,true),pin=m.mat(0xb8202e),steel=m.mat(0xe6eefc,.25f),heart=m.mat(0xff5a3a,p.open>.05f?1.f:.0f),ink=m.mat(0x14101a),gold=m.mat(0xffd070,.35f);
  V o{p.root.x*.4f,0,p.root.z*.4f}; m.group(0); m.ell(o+V{0,.10f,0},{.36f,.055f,.36f},wood); m.ell(o+V{0,.17f,0},{.31f,.03f,.31f},brass);
  for(int i=0;i<7;i++){ float y=.24f+i*.072f; float r=.265f+.035f*sinf(PI*(i+.5f)/7); m.ell(mix(o,V{b.pelvis.x,0,b.pelvis.z},i/7.f)+V{0,y,0},{r,.050f,r},i&1?thread2:thread); }
  m.ell(b.pelvis+V{0,-.10f,0},{.30f,.045f,.30f},wood); m.ell(b.pelvis+V{0,-.05f,0},{.22f,.03f,.22f},brass);
  m.group(.04f); m.cap(b.pelvis+b.cy*.02f,b.chest-b.cy*.06f,.075f,.125f,brass); m.ell(b.chest+b.cy*.02f,{.155f,.13f,.125f},brass,b.cx,b.cy,b.cz);
  m.group(0); for(int s=-1;s<=1;s+=2){ float w=.055f+p.open*.15f; m.ell(b.chest+b.cx*(s*w)+b.cz*(.105f+p.open*.05f),{.060f,.095f,.030f},dark,norm(b.cx-b.cz*(s*p.open*.9f)),b.cy,norm(b.cz+b.cx*(s*p.open*.9f))); }
  if(p.open>.05f){ m.ell(b.chest+b.cz*(.10f+.05f*p.open),{.135f,.145f,.10f},heart,b.cx,b.cy,b.cz); m.ell(b.chest+b.cz*(.20f+.05f*p.open),{.055f,.06f,.035f},gold,b.cx,b.cy,b.cz); }
  m.group(.0f); m.ell(b.shR,{.075f,.075f,.075f},dark); m.ell(b.shL,{.075f,.075f,.075f},dark); m.cap(b.shR,b.elR,.032f,.032f,brass); m.cap(b.elR,b.haR,.030f,.026f,brass); m.ell(b.elR,{.05f,.05f,.05f},dark); m.cap(b.shL,b.elL,.032f,.032f,brass); m.cap(b.elL,b.haL,.030f,.026f,brass); m.ell(b.elL,{.05f,.05f,.05f},dark); m.ell(b.haL,{.05f,.05f,.05f},brass); m.ell(b.haR,{.055f,.055f,.055f},dark);
  { V d=b.wd; m.cap(b.haR-d*.16f,b.haR+d*.62f,.026f,.020f,steel); m.cap(b.haR+d*.62f,b.haR+d*1.0f,.020f,.004f,steel); V e=b.haR-d*.10f; m.cap(e,mix(e,b.haL,.5f)-V{0,.16f,0},.010f,.010f,thread2); m.cap(mix(e,b.haL,.5f)-V{0,.16f,0},b.haL,.010f,.010f,thread2); }
  { V k=b.chest-b.cz*.13f; m.cap(k,k-b.cz*.12f,.022f,.022f,dark); float a=p.ph*2*PI; V u=b.cx*cosf(a)+b.cy*sinf(a),v=b.cx*-sinf(a)+b.cy*cosf(a); for(int s=-1;s<=1;s+=2) m.ell(k-b.cz*.14f+u*(s*.10f),{.085f,.055f,.018f},brass,u,v,b.cz); }
  m.cap(b.neck-b.cy*.02f,b.head,.032f,.032f,dark); m.ell(b.head,{.135f,.165f,.135f},porc,b.hx,b.hy,b.hz);
  for(int s=-1;s<=1;s+=2){ m.ell(b.head+b.hx*(s*.052f)+b.hy*.0f+b.hz*.120f,{.030f,.009f,.03f},ink,b.hx,b.hy,b.hz); for(int i=-1;i<=1;i++) m.cap(b.head+b.hx*(s*.052f+i*.02f)-b.hy*.004f+b.hz*.136f,b.head+b.hx*(s*.052f+i*.026f)-b.hy*.024f+b.hz*.134f,.004f,.003f,ink); }
  m.ell(b.head-b.hy*.082f+b.hz*.118f,{.020f,.011f,.02f},pin,b.hx,b.hy,b.hz); m.ell(b.head+b.hy*.10f,{.150f,.030f,.150f},brass,b.hx,b.hy,b.hz); m.ell(b.head+b.hy*.155f,{.155f,.085f,.155f},pin,b.hx,b.hy,b.hz);
  for(int i=0;i<6;i++){ float a=i*PI/3+.4f; V d=norm(b.hx*(sinf(a)*.7f)+b.hz*(cosf(a)*.7f)+b.hy); V c=b.head+b.hy*.17f+d*.05f; m.cap(c,c+d*.12f,.006f,.006f,steel); m.ell(c+d*.13f,{.018f,.018f,.018f},i&1?gold:porc); } }

// ---------------------------------------------------------------- animation
struct Clip { string name; vector<Pose> f; };
// ---------------------------------------------------------------- the people of the margins (src/levels/solstice/world.txt)
// They walk on `ph` (0..1); `open` is how much they move: 0 standing, 1 running.
static V bez(V a,V b,V c,float t){ return mix(mix(a,b,t),mix(b,c,t),t); }
static void curve(Model&m,V a,V b,V c,float r0,float r1,int mat,int n=5){ V q=a; for(int i=1;i<=n;i++){ V r=bez(a,b,c,i/(float)n); m.cap(q,r,mixf(r0,r1,(i-1)/(float)n),mixf(r0,r1,i/(float)n),mat); q=r; } }
static void gaze(Model&m,V c,V ex,V ey,V ez,float s,int dark,int shine){ m.group(0); m.ell(c,{.030f*s,.044f*s,.018f*s},dark,ex,ey,ez); m.ell(c+ex*(-.010f*s)+ey*(.018f*s)+ez*(.015f*s),{.011f*s,.013f*s,.008f*s},shine,ex,ey,ez); }
static void moth(Model&m,const Pose&p){ int fur=m.mat(0xe8dcc4),fur2=m.mat(0xc8b08c),wing=m.mat(0xb89468),wing2=m.mat(0x7a5540),spot=m.mat(0xf2e2b0,.15f),spot2=m.mat(0x2c4a7c),dark=m.mat(0x1c1420,0,true),shine=m.mat(0xffffff,.3f,true),glass=m.mat(0xe0b050,.1f),leg=m.mat(0x5a4438);
  float w=sinf(p.ph*2*PI),st=p.open*sinf(p.ph*2*PI)*.12f,y=p.root.y+.02f*w; V hd{0,y+.98f,.05f};
  m.group(.02f); for(int s=-1;s<=1;s+=2){ m.cap({s*.08f,.32f,0},{s*.09f,.05f,s*st},.045f,.035f,leg); m.cap({s*.09f,.045f,s*st},{s*.09f,.035f,s*st+.09f},.034f,.030f,leg); }
  m.group(.06f); m.ell({0,y+.50f,-.02f},{.19f,.29f,.17f},fur); m.ell({0,y+.70f,.02f},{.205f,.13f,.18f},fur); m.group(0); m.ell({0,y+.42f,.10f},{.13f,.17f,.09f},fur2);
  m.group(.03f); m.ell(hd,{.17f,.155f,.155f},fur); for(int s=-1;s<=1;s+=2){ gaze(m,hd+V{s*.066f,-.012f,.140f},{1,0,0},{0,1,0},{0,0,1},1.25f,dark,shine); m.group(0); for(int k=0;k<10;k++){ float a=k*PI/5,b=a+PI/5; m.cap(hd+V{s*.066f+cosf(a)*.055f,-.012f+sinf(a)*.055f,.160f},hd+V{s*.066f+cosf(b)*.055f,-.012f+sinf(b)*.055f,.160f},.0075f,.0075f,glass); }
    m.group(0); V A=hd+V{s*.06f,.12f,.03f},C=hd+V{s*(.24f+.02f*w),.40f,.10f}; curve(m,A,hd+V{s*.07f,.34f,.02f},C,.016f,.010f,wing2); for(int k=2;k<7;k++){ V q=bez(A,hd+V{s*.07f,.34f,.02f},C,k/7.f); m.cap(q+V{-s*.05f,.03f,0},q+V{s*.05f,-.01f,0},.010f,.010f,wing2); }
    float fl=.35f+.22f*w*(1+p.open); V ax=norm(V{s*cosf(fl),0,-sinf(fl)}),nz=cross(ax,{0,1,0}); m.group(.02f); m.ell(V{s*.10f,y+.72f,-.14f}+ax*.24f,{.27f,.33f,.020f},wing,ax,{0,1,0},nz); m.ell(V{s*.08f,y+.40f,-.15f}+ax*.17f,{.19f,.24f,.020f},wing2,ax,{0,1,0},nz); m.group(0); m.ell(V{s*.10f,y+.78f,-.14f}+ax*.28f,{.10f,.11f,.034f},spot,ax,{0,1,0},nz); m.ell(V{s*.10f,y+.78f,-.14f}+ax*.28f,{.052f,.058f,.044f},spot2,ax,{0,1,0},nz);
    m.group(.02f); m.cap({s*.17f,y+.66f,.06f},{s*.14f,y+.48f,.19f},.038f,.030f,fur2); } }
static void knot(Model&m,const Pose&p){ int a=m.mat(0xd84a3c),b=m.mat(0xa82c30),c=m.mat(0xf08a5a),dark=m.mat(0x1c1420,0,true),shine=m.mat(0xffffff,.3f,true),leg=m.mat(0x6a2024),lip=m.mat(0x5a1418,0,true);
  float hop=p.open*fabsf(sinf(p.ph*2*PI))*.10f,y=.33f+hop+.012f*sinf(p.ph*2*PI),st=p.open*sinf(p.ph*2*PI)*.09f; m.group(.01f); for(int s=-1;s<=1;s+=2){ m.cap({s*.09f,.14f+hop,0},{s*.10f,.035f+hop*.5f,s*st},.030f,.028f,leg); m.ell({s*.10f,.030f+hop*.5f,s*st+.03f},{.040f,.028f,.06f},leg); }
  m.group(.015f); m.ell({0,y,0},{.25f,.225f,.235f},a); m.group(.012f); for(int k=0;k<4;k++){ float t=-.6f+k*.42f; V ex=norm(V{cosf(t),.35f*sinf(k*2.f),sinf(t)}),ez=norm(cross(ex,{0,1,0})),ey=cross(ez,ex); V q=ex*.255f; for(int j=1;j<=14;j++){ float g=j*2*PI/14; V r=ex*(cosf(g)*.250f)+ey*(sinf(g)*.226f); m.cap(V{0,y,0}+q,V{0,y,0}+r,.022f,.022f,k&1?b:c); q=r; } }
  for(int s=-1;s<=1;s+=2) gaze(m,{s*.085f,y+.02f,.236f},{1,0,0},{0,1,0},{0,0,1},1.35f,dark,shine); m.group(0); m.ell({0,y-.055f,.244f},{.024f,.012f,.012f},lip); m.group(0); curve(m,{0,y+.20f,0},{.02f,y+.42f,0},{.16f+.03f*sinf(p.ph*2*PI),y+.36f,-.04f},.022f,.013f,c); }
// four legs, a back and a neck; everybody with paws is made of it
struct Beast { float leg,body,girth,thick,neck; };
static V beast(Model&m,const Pose&p,const Beast&q,int fur,int belly,int paw){ float a=p.ph*2*PI,h=q.leg+q.girth*.7f+p.open*.05f*fabsf(sinf(a))+.006f*sinf(a); m.group(.04f); m.ell({0,h,-q.body*.30f},{q.girth,q.girth*1.02f,q.body*.42f},fur); m.ell({0,h+.01f,q.body*.28f},{q.girth*.94f,q.girth*1.06f,q.body*.38f},fur); m.group(0); m.ell({0,h-q.girth*.35f,q.body*.05f},{q.girth*.7f,q.girth*.72f,q.body*.5f},belly);
  for(int k=0;k<4;k++){ int s=k&1?1:-1; bool front=k&2; float ph=a+(front?0:PI)+(s>0?.6f:0),sw=p.open*sinf(ph)*q.leg*.75f,up=p.open*std::max(0.f,cosf(ph))*q.leg*.3f; V hip{s*q.girth*.55f,h-q.girth*.3f,front?q.body*.40f:-q.body*.42f},ft{s*q.girth*.55f,q.thick+up,hip.z+sw}; V kn=mix(hip,ft,.5f)+V{0,0,front?.03f:-.05f}; m.group(.02f); m.cap(hip,kn,q.thick*1.5f,q.thick*1.05f,fur); m.cap(kn,ft,q.thick*1.05f,q.thick*.9f,paw); m.ell(ft+V{0,-q.thick*.2f,q.thick*.5f},{q.thick*1.05f,q.thick*.8f,q.thick*1.35f},paw); }
  return {0,h+q.girth*.6f,q.body*.52f}; }
static void hare(Model&m,const Pose&p){ int fur=m.mat(0xb8a898),belly=m.mat(0xf0e8dc),paw=m.mat(0x8a786c),in=m.mat(0xe0a090),dark=m.mat(0x1c1420,0,true),shine=m.mat(0xffffff,.3f,true),red=m.mat(0xb8283a);
  V n=beast(m,p,{.17f,.44f,.135f,.034f,.1f},fur,belly,paw); V h=n+V{0,.17f,.10f}; m.group(.04f); m.cap(n+V{0,-.02f,-.03f},h,.085f,.07f,fur); m.ell(h,{.105f,.105f,.125f},fur); m.ell(h+V{0,-.03f,.085f},{.062f,.055f,.07f},belly); m.group(0); m.ell(h+V{0,-.008f,.150f},{.018f,.013f,.012f},in);
  for(int s=-1;s<=1;s+=2){ gaze(m,h+V{s*.074f,.022f,.078f},norm(V{.6f,0,-s*.8f}),{0,1,0},norm(V{s*.8f,0,.6f}),.95f,dark,shine); float b=.10f+p.open*.42f+.03f*sinf(p.ph*2*PI+s); V A=h+V{s*.045f,.08f,-.02f},E=A+V{s*.05f,.36f*cosf(b),-.36f*sinf(b)}; m.group(.01f); m.cap(A,mix(A,E,.55f),.030f,.046f,fur); m.cap(mix(A,E,.55f),E,.046f,.018f,fur); m.group(0); m.cap(mix(A,E,.25f)+V{0,.0f,.026f},mix(A,E,.8f)+V{0,0,.026f},.014f,.018f,in); }
  m.group(0); m.ell({0,.30f,-.37f},{.062f,.062f,.055f},belly); m.group(.01f); m.cap(n+V{-.07f,.05f,.03f},n+V{.07f,.05f,.03f},.055f,.055f,red); m.cap(n+V{.05f,.03f,-.02f},n+V{.10f,.00f,-.20f-.12f*p.open},.032f,.022f,red); }
static void stag(Model&m,const Pose&p){ int fur=m.mat(0x4a5a86),belly=m.mat(0xc8d0e4),paw=m.mat(0x2c3352),ant=m.mat(0xd8c49a),wax=m.mat(0xf4ead4,.12f),fl=m.mat(0xffc060,1),dark=m.mat(0x0c0c18,0,true),shine=m.mat(0xffffff,.4f,true),star=m.mat(0xe8f0ff,.35f);
  V n=beast(m,p,{.62f,.92f,.225f,.045f,.4f},fur,belly,paw); V h=n+V{0,.46f+.01f*sinf(p.ph*2*PI),.26f}; m.group(.06f); m.cap(n+V{0,-.10f,-.10f},h,.145f,.085f,fur); m.ell(h+V{0,.02f,.05f},{.090f,.092f,.13f},fur); m.cap(h+V{0,.0f,.10f},h+V{0,-.05f,.26f},.070f,.048f,fur); m.group(0); m.ell(h+V{0,-.03f,.305f},{.028f,.022f,.016f},dark); m.group(.04f); m.ell(n+V{0,.05f,.02f},{.13f,.19f,.13f},belly);
  for(int s=-1;s<=1;s+=2){ gaze(m,h+V{s*.082f,.035f,.095f},norm(V{.35f,0,-s*.94f}),{0,1,0},norm(V{s*.94f,0,.35f}),.95f,dark,shine); m.group(.01f); m.cap(h+V{s*.07f,.07f,-.02f},h+V{s*.21f,.10f,-.05f},.038f,.016f,fur); m.group(.01f); V A=h+V{s*.045f,.09f,0},B=h+V{s*.34f,.22f,-.10f},C=h+V{s*.36f,.64f,.02f}; curve(m,A,B,C,.028f,.016f,ant,6); static const float T[4]={.38f,.62f,.82f,1}; for(int k=0;k<4;k++){ V q=bez(A,B,C,T[k]),e=k==3?q:q+V{s*(k==1?.17f:-.10f),.13f,k==1?.02f:.06f}; m.group(.008f); if(k<3) m.cap(q,e,.018f,.012f,ant); m.group(0); m.cap(e+V{0,.01f,0},e+V{0,.085f,0},.019f,.019f,wax); m.ell(e+V{.004f*sinf(p.ph*6.28f+k),.130f,0},{.016f,.034f,.016f},fl); } }
  m.group(0); for(int k=0;k<9;k++){ float a=k*2.4f; m.ell({(k&1?1:-1)*.215f*cosf(a*.3f),.86f+.10f*sinf(a),-.42f+k*.095f},{.020f,.020f,.020f},star); } m.group(0); m.ell(h+V{0,.075f,.155f},{.018f,.034f,.014f},star); m.group(.01f); m.cap({0,.92f,-.72f},{0,.76f,-.80f},.045f,.025f,belly); }
static void whale(Model&m,const Pose&p){ static const int C[6]={0x2c4c8c,0x3c6ea8,0x243a70,0x5a88b8,0x34589c,0x2a6a90}; int k0[6]; for(int i=0;i<6;i++) k0[i]=m.mat(C[i]); int belly=m.mat(0xd8dce8),dark=m.mat(0x080c18,0,true),shine=m.mat(0xffffff,.6f,true),star=m.mat(0xfff0c8,.7f),red=m.mat(0xb8323c); float a=p.ph*2*PI; auto wv=[&](float z){ return 1.15f+.05f*sinf(a+z*2.2f)*(1-z*.4f); };
  static const float R[9]={.05f,.11f,.20f,.31f,.39f,.42f,.41f,.36f,.24f}; for(int i=0;i<8;i++){ float z=-1.12f+i*.262f,z2=z+.262f; m.group(.0f); m.cap({0,wv(z),z},{0,wv(z2),z2},R[i],R[i+1],k0[(i*5+1)%6]); } m.group(0); m.cap({0,wv(.0f)-.10f,-.10f},{0,wv(.95f)-.08f,.88f},.33f,.24f,belly);
  for(int s=-1;s<=1;s+=2){ gaze(m,{s*.345f,wv(.7f)+.02f,.72f},norm(V{.25f,0,-s*.97f}),{0,1,0},norm(V{s*.97f,0,.25f}),1.3f,dark,shine); float f=.35f*sinf(a+1); V ax=norm(V{s*.8f,-.45f+f*.6f,-.35f}); m.group(.02f); m.ell(V{s*.34f,wv(.3f)-.20f,.30f}+ax*.22f,{.30f,.035f,.11f},k0[2],ax,norm(cross({0,0,1},ax)),cross(ax,norm(cross({0,0,1},ax)))); V t{0,wv(-1.15f)+.02f*sinf(a),-1.15f}; V tx=norm(V{s*.85f,.18f+.25f*sinf(a-.8f),-.5f}); m.ell(t+tx*.19f,{.23f,.030f,.10f},k0[1],tx,norm(cross({0,0,1},tx)),cross(tx,norm(cross({0,0,1},tx)))); }
  m.group(0); for(int k=0;k<16;k++){ float z=-.75f+k*.105f,g=.5f+.9f*sinf(k*2.7f); int i=(int)((z+1.12f)/.262f); float r=R[std::min(i+1,8)]; m.ell({r*cosf(g)*(k&1?1:-1)*.98f,wv(z)+r*sinf(g)*.98f,z},{.022f,.022f,.022f},star); } m.box({0,wv(.15f)+.41f,.15f},{.13f,.012f,.12f},.01f,red); }
static void cat(Model&m,const Pose&p){ int fur=m.mat(0xf2e6d2),g=m.mat(0x8a7868),in=m.mat(0xe8a8a0),eye=m.mat(0x58d0b0,.55f+.9f*(p.glow-1)+1.1f*p.headP,true),dark=m.mat(0x14101c,0,true),shine=m.mat(0xffffff,.4f,true),bow=m.mat(0x3c4c9c),bell=m.mat(0xf0c050,.2f),bib=m.mat(0xfffaf0);
  float up=p.headP,wash=p.headY,hurt=p.roll;      // up: he sits bolt upright to cast, paws on the ground (never raised), and his eyes light up; wash: a paw goes to his ear; hurt: flat ears, a round back
  V n; if(up<.02f&&wash<.02f) n=beast(m,p,{.12f,.36f,.105f-.02f*hurt,.030f,.1f},fur,fur,g); else { float s=std::max(up,wash); V hip{0,.13f,-.13f}; n=mix(V{0,.255f,.187f},V{0,.33f+.10f*up,-.02f+.03f*up},s); m.group(.05f); m.ell(hip,{.125f,.125f,.13f},fur); m.cap(hip+V{0,.05f,.02f},n+V{0,-.05f,0},.115f,.085f,fur); m.group(0); m.ell(mix(hip,n,.55f)+V{0,-.02f,.085f},{.060f,.10f,.035f},bib);
    for(int q=-1;q<=1;q+=2){ m.group(.02f); m.ell({q*.10f,.05f,-.05f},{.045f,.045f,.09f},fur); m.ell({q*.105f,.028f,.05f},{.036f,.026f,.052f},g); V sh=n+V{q*.065f,-.06f,.04f},ft=mix(V{q*.055f,.028f,.10f},V{q*.045f,.028f,.115f},up); if(q>0&&wash>.02f) ft=mix(ft,V{.115f,n.y+.16f+.035f*sinf(p.ph*6.28f),.17f},wash); V kn=mix(sh,ft,.5f)+V{q*.03f,-.01f,.03f}; m.cap(sh,kn,.040f,.032f,fur); m.cap(kn,ft,.032f,.028f,g); m.ell(ft,{.034f,.032f,.034f},g); } }
  V h=n+V{.02f*wash,.13f-.03f*hurt,.09f+.02f*up}; m.group(.03f); m.cap(n+V{0,-.03f,-.04f},h,.08f,.07f,fur); m.ell(h,{.135f,.118f,.115f},fur); for(int q=-1;q<=1;q+=2) m.cap(h+V{q*.085f,-.030f,.035f},h+V{q*.158f,-.052f,.010f},.052f,.018f,fur); m.group(0); m.ell(h+V{0,.075f,-.02f},{.10f,.055f,.09f},g); m.ell(h+V{0,-.035f,.10f},{.045f,.030f,.030f},fur); m.group(0); m.ell(h+V{0,-.018f,.130f},{.013f,.009f,.009f},in);
  for(int s=-1;s<=1;s+=2){ V c=h+V{s*.058f,.012f,.094f}; float o=wash>.5f||hurt>.5f?.22f:1; m.group(0); m.ell(c,{.033f,.034f*o,.018f},eye); m.ell(c+V{0,0,.010f},{o<1?.026f:.009f-.004f*up,.028f*o,.014f},dark); if(o==1) m.ell(c+V{-.010f,.014f,.016f},{.007f,.008f,.006f},shine); V tip=h+mix(V{s*.105f,.165f,-.005f},V{s*.175f,.075f,-.06f},hurt); m.group(.008f); m.cap(h+V{s*.075f,.07f,0},tip,.045f,.010f,g); m.group(0); m.cap(h+V{s*.078f,.09f,.028f},mix(h,tip,.92f)+V{0,-.004f,.022f},.020f,.006f,in); }
  // the tail: short, never straight. A wave runs along it from the root to the tip, sideways and up and down, and the tip curls
  const int TN=11; const float TL=.040f*(1+.10f*up),z=up>.02f||wash>.02f?.09f:0; V tq{0,.24f-z*1.3f,-.28f+z*.8f}; m.group(.012f); for(int k=0;k<TN;k++){ float u=(k+.5f)/TN,a=2*PI*(p.ph-u*.85f),rise=(.15f+1.75f*sinf(PI*clampf(u*1.25f,0,1))-1.0f*std::max(0.f,u-.62f)/.38f)*(1-hurt)+hurt*(-.15f+1.25f*sinf(2*PI*(u*.95f+.02f)))+.50f*u*sinf(a),turn=1.05f*sqrtf(u)*sinf(a+1.1f); V d{sinf(turn)*cosf(rise*.8f),sinf(rise),-cosf(turn)*cosf(rise)}; V nx=tq+norm(d)*TL; nx.y=std::max(nx.y,.035f); float r0=.034f-.010f*u+.012f*(up+hurt)*sinf(PI*u); m.cap(tq,nx,r0,r0-.001f,g); tq=nx; }
  m.group(0); m.cap(n+V{-.05f,.03f,.05f},n+V{.05f,.03f,.05f},.068f,.068f,bow); m.ell(n+V{0,-.02f,.125f},{.026f,.026f,.024f},bell); }
static void snail(Model&m,const Pose&p){ int skin=m.mat(0xd8c08a),rim=m.mat(0x2f7a78),face=m.mat(0x49a39a),hole=m.mat(0x123038),th=m.mat(0xe8dcc0),dark=m.mat(0x1c1420,0,true),shine=m.mat(0xffffff,.3f,true); float w=sinf(p.ph*2*PI);
  m.group(.03f); m.cap({0,.07f,-.30f},{0,.075f,.22f+.02f*w},.045f,.075f,skin); m.cap({0,.08f,.22f+.02f*w},{0,.28f,.33f+.015f*w},.07f,.062f,skin); V h{0,.29f,.335f+.015f*w}; m.ell(h,{.085f,.075f,.08f},skin); for(int s=-1;s<=1;s+=2){ V e=h+V{s*.075f,.16f+.01f*w,.03f}; m.group(.005f); m.cap(h+V{s*.04f,.04f,0},e,.018f,.014f,skin); gaze(m,e+V{0,.012f,.010f},{1,0,0},{0,1,0},{0,0,1},.80f,dark,shine); }
  V c{0,.40f,-.06f}; V ax=norm(V{1,.0f,.12f}); m.group(0); for(int k=0;k<18;k++){ float a=k*PI/9,b=a+PI/9; auto P=[&](float t,float r){ return c+V{0,sinf(t)*r,cosf(t)*r}; }; m.cap(P(a,.285f),P(b,.285f),.052f,.052f,rim); } m.ell(c,{.055f,.285f,.285f},face,ax,{0,1,0},cross(ax,{0,1,0})); for(int k=0;k<4;k++){ float a=PI/4+k*PI/2; V q=c+V{0,sinf(a)*.085f,cosf(a)*.085f}; m.group(0); m.ell(q,{.066f,.036f,.036f},hole); } for(int s=-1;s<=1;s+=2){ m.group(0); m.cap(c+V{s*.062f,.060f,.060f},c+V{s*.062f,-.060f,-.060f},.016f,.016f,th); m.cap(c+V{s*.062f,.060f,-.060f},c+V{s*.062f,-.060f,.060f},.016f,.016f,th); } }
static void skivana(Model&m,const Pose&p){ Build bd; bd.hip=.74f; Body b=solve(p,bd); int skin=m.mat(0xdcc4cc,0,true),dr=m.mat(0x7a1e4a),dr2=m.mat(0x3c1030),silver=m.mat(0xe8dcf0,.12f),hair=m.mat(0xc8bcd8),eye=m.mat(0x701848,.35f,true),lip=m.mat(0x9a2850,0,true); legs(m,b,dr2,dr2,.050f);
  m.group(.05f); m.cap(b.pelvis+V{0,.10f,0},b.chest,.088f,.112f,dr); m.skirt(b.pelvis+V{0,.07f,0},V{b.pelvis.x*.5f,.16f,0},.10f,.27f,dr); m.group(0); m.cap(b.pelvis+V{0,.10f,0}-b.cx*.02f,b.pelvis+V{0,.10f,0}+b.cx*.02f,.103f,.103f,silver); arms(m,b,dr,dr2,skin,.040f); m.group(.03f); m.cap(b.shR+b.cy*.01f,b.shL+b.cy*.01f,.062f,.062f,dr2);
  m.group(.02f); m.cap(b.neck-b.cy*.02f,b.head,.042f,.042f,skin); m.ell(b.head,{.138f,.155f,.142f},skin,b.hx,b.hy,b.hz); eyes(m,b,.150f,eye,.38f,-.14f,1.0f); m.group(0); m.ell(b.head-b.hy*.088f+b.hz*.122f,{.020f,.009f,.013f},lip,b.hx,b.hy,b.hz); m.group(.035f); m.ell(b.head+b.hy*.04f-b.hz*.035f,{.170f,.168f,.160f},hair,b.hx,b.hy,b.hz); for(int s=-1;s<=1;s+=2) m.cap(b.head+b.hx*(s*.05f)+b.hy*.13f+b.hz*.09f,b.head+b.hx*(s*.135f)+b.hy*.01f+b.hz*.10f,.050f,.022f,hair);
  m.group(.04f); strands(m,b,p,b.head-b.hz*.06f+b.hy*.02f,.13f,6,.92f,.060f,.040f,p.hair,.12f,hair,silver,.10f,.05f); m.group(0); m.ell(b.head+b.hx*.12f+b.hy*.12f+b.hz*.05f,{.045f,.045f,.030f},dr,b.hx,b.hy,b.hz); }
static void father(Model&m,const Pose&p){ Build bd; bd.shW=.20f; bd.hip=.82f; bd.leg=.42f; Body b=solve(p,bd); int skin=m.mat(0xe8bc98,0,true),coat=m.mat(0x24407e),coat2=m.mat(0x1a2c58),shirt=m.mat(0xe8dcc4),gold=m.mat(0xe8b04a),boot=m.mat(0x4a2f2a),hair=m.mat(0xa83020),grey=m.mat(0xc8604a),eye=m.mat(0x2a2a66,0,true); legs(m,b,boot,boot,.064f);
  m.group(.05f); m.cap(b.pelvis+V{0,.09f,0},b.chest,.120f,.155f,coat); m.skirt(b.pelvis+V{0,.05f,0},mix((b.hipR+b.hipL)*.5f,(b.knR+b.knL)*.5f,.75f),.13f,.20f,coat); m.group(0); m.cap(b.chest+b.cz*.115f+b.cy*.07f,b.pelvis+b.cz*.115f+b.cy*.05f,.050f,.030f,shirt); m.cap(b.pelvis+V{0,.09f,0}-b.cx*.03f,b.pelvis+V{0,.09f,0}+b.cx*.03f,.134f,.134f,gold); arms(m,b,coat,coat2,skin,.054f); m.group(.03f); m.cap(b.shR+b.cy*.02f,b.shL+b.cy*.02f,.080f,.080f,coat2);
  m.group(.02f); m.cap(b.neck-b.cy*.02f,b.head,.055f,.055f,skin); m.ell(b.head,{.145f,.158f,.148f},skin,b.hx,b.hy,b.hz); eyes(m,b,.153f,eye,.36f,-.04f,.95f); m.group(.03f); m.ell(b.head-b.hy*.085f+b.hz*.045f,{.125f,.090f,.105f},hair,b.hx,b.hy,b.hz); m.group(0); m.ell(b.head-b.hy*.070f+b.hz*.145f,{.035f,.010f,.014f},skin,b.hx,b.hy,b.hz); m.group(.03f); m.ell(b.head+b.hy*.055f-b.hz*.04f,{.160f,.150f,.150f},hair,b.hx,b.hy,b.hz); for(int i=-1;i<=1;i++) m.ell(b.head+b.hx*(i*.065f)+b.hy*.125f+b.hz*.085f,{.05f,.04f,.045f},i?hair:grey,b.hx,b.hy,b.hz); }
// ---------------------------------------------------------------- the other world: people as they are, seven heads tall
static Build grown(float hip,float spine,float shW,float arm,float leg){ Build d; d.hs=1; d.headR=.120f; d.hip=hip; d.spine=spine; d.shW=shW; d.arm=arm; d.leg=leg; return d; }
struct Face { int skin,brow,lip,white,iris; };
static Face face(Model&m,int skin,int brow,int lip,int iris){ return {m.mat(skin),m.mat(brow),m.mat(lip),m.mat(0xe8e2dc),m.mat(iris)}; }
static void head(Model&m,const Body&b,const Face&f,bool man){ V h=b.head; V x=b.hx,y=b.hy,z=b.hz; m.group(.025f); m.cap(b.neck-b.cy*.03f,h-y*.03f-z*.015f,man?.056f:.046f,man?.054f:.043f,f.skin); m.ell(h+y*.018f-z*.008f,{.078f,.098f,.094f},f.skin,x,y,z); m.ell(h-y*.050f+z*.020f,{man?.062f:.055f,.066f,.068f},f.skin,x,y,z);
  m.group(.012f); m.cap(h+y*.012f+z*.084f,h-y*.026f+z*.100f,.008f,.012f,f.skin); for(int s=-1;s<=1;s+=2) m.ell(h+x*(s*.079f)-y*.004f-z*.004f,{.010f,.027f,.017f},f.skin,x,y,z);
  m.group(0); for(int s=-1;s<=1;s+=2){ V e=h+x*(s*.031f)+y*.012f+z*.079f; m.ell(e,{.0145f,.0075f,.012f},f.white,x,y,z); m.ell(e+z*.006f,{.0075f,.0080f,.008f},f.iris,x,y,z); m.cap(e+x*(s*-.012f)+y*.019f+z*.004f,e+x*(s*.018f)+y*.020f-z*.006f,man?.0065f:.0045f,.0035f,f.brow); } m.ell(h-y*.058f+z*.083f,{man?.020f:.019f,.0065f,.010f},f.lip,x,y,z); }
static void hand(Model&m,V el,V ha,int skin){ V d=norm(ha-el); m.group(.012f); m.cap(ha,ha+d*.055f,.026f,.021f,skin); m.cap(ha+d*.05f,ha+d*.105f+V{0,-.012f,.008f},.020f,.011f,skin); }
static void limb(Model&m,V a,V c,V e,float r0,float r1,float r2,int up,int low){ m.group(.02f); m.cap(a,c,r0,r1,up); m.cap(c,mix(c,e,.35f),r1,r1*1.02f,low); m.cap(mix(c,e,.35f),e,r1*1.02f,r2,low); }
static void shoe(Model&m,V an,V kn,int c,float w=.040f){ (void)kn; m.group(.02f); m.cap(an+V{0,-.022f,-.035f},an+V{0,-.036f,.115f},w,w*.78f,c); m.cap(an,an+V{0,-.02f,.03f},w*.95f,w,c); }
static void trunk(Model&m,const Body&b,int c,float chest,float waist,float hips){ m.group(.06f); m.ell(b.chest-b.cy*.04f,{chest,.175f,chest*.70f},c,b.cx,b.cy,b.cz); m.cap(mix(b.pelvis,b.chest,.42f),mix(b.pelvis,b.chest,.62f),waist,waist*1.04f,c); m.ell(b.pelvis+V{0,.02f,0},{hips,.125f,hips*.78f},c,b.cx,b.cy,b.cz); m.cap(b.shR-b.cy*.005f,b.shL-b.cy*.005f,.052f,.052f,c); }
// Clare without her things: a hospital gown tied at the back, bare feet, her hair undone.
static void gown(Model&m,const Pose&p){ Build bd=grown(.875f,.49f,.150f,.275f,.402f); Body b=solve(p,bd); Face f=face(m,0xe6b898,0x7a3a22,0xb4645a,0x34505e); int cl=m.mat(0xaecac6),cl2=m.mat(0x8fb2ae),hair=m.mat(0x9a3c1e),hair2=m.mat(0xb4552c),band=m.mat(0xf4f4ee);
  limb(m,b.hipR,b.knR,b.anR,.075f,.050f,.034f,f.skin,f.skin); limb(m,b.hipL,b.knL,b.anL,.075f,.050f,.034f,f.skin,f.skin); shoe(m,b.anR,b.knR,f.skin,.033f); shoe(m,b.anL,b.knL,f.skin,.033f);
  trunk(m,b,cl,.128f,.112f,.138f); m.group(.05f); V hem=mix((b.hipR+b.hipL)*.5f,(b.knR+b.knL)*.5f,.96f); m.skirt(b.pelvis+V{0,.04f,0},hem,.128f,.176f,cl); for(int k=0;k<7;k++){ float a=k*2*PI/7+.3f; V o=b.cx*sinf(a)+b.cz*cosf(a); m.group(.03f); m.cap(b.pelvis+o*.125f,hem+o*.172f+V{0,.02f,0},.012f,.024f,cl); }
  for(int q=0;q<2;q++){ V sh=q?b.shL:b.shR,e=q?b.elL:b.elR,h=q?b.haL:b.haR; m.group(.02f); m.cap(sh,mix(sh,e,.80f),.058f,.070f,cl); m.cap(mix(sh,e,.5f),e,.036f,.033f,f.skin); m.cap(e,h,.034f,.023f,f.skin); hand(m,e,h,f.skin); }
  m.group(0); for(int k=0;k<3;k++) m.cap(mix(b.chest,b.pelvis,k*.40f)-b.cz*(.105f-.003f*k)-b.cx*.035f,mix(b.chest,b.pelvis,k*.40f)-b.cz*(.107f-.003f*k)+b.cx*.035f,.007f,.007f,cl2); m.cap(mix(b.elL,b.haL,.86f),mix(b.elL,b.haL,.93f),.030f,.030f,band);
  head(m,b,f,false); m.group(.03f); m.ell(b.head+b.hy*.030f-b.hz*.020f,{.093f,.105f,.100f},hair,b.hx,b.hy,b.hz); for(int q=-1;q<=1;q+=2){ m.cap(b.head+b.hy*.112f+b.hz*.038f+b.hx*(q*.012f),b.head+b.hx*(q*.078f)+b.hy*.035f+b.hz*.055f,.028f,.022f,hair2); m.cap(b.head+b.hx*(q*.082f)+b.hy*.03f+b.hz*.040f,b.head+b.hx*(q*.088f)-b.hy*.20f+b.hz*.030f,.026f,.015f,q>0?hair:hair2); }
  { Body c=b; c.cx=b.hx;c.cz=b.hz; m.group(.03f); strands(m,c,p,b.head-b.hz*.060f+b.hy*.02f,.075f,6,.44f,.040f,.020f,p.hair*.7f,.06f,hair,hair2,.10f,.03f);}
  int rug=m.mat(0x8fb0b4),fold=m.mat(0xeef0ee); if(p.open>.5f){ m.group(.06f); V a=b.pelvis+V{0,.02f,.02f},k=mix(b.knR,b.knL,.5f)+V{0,.02f,0},e=mix(b.anR,b.anL,.5f)+V{0,.02f,.06f}; for(int q=-1;q<=1;q++){ V o{q*.15f,-.035f*q*q,0}; m.cap(a+o,k+o,.120f,.105f,rug); m.cap(k+o,e+o,.105f,.085f,rug); } m.group(.02f); m.cap(a+V{-.22f,.075f,-.03f},a+V{.22f,.075f,-.03f},.055f,.055f,fold); } }
// Desiris as the Doctor left her: seated in a chair with wheels, a blanket on her knees. open > .5: on the floor, without it.
static void wheel(Model&m,const Pose&p){ Build bd=grown(.875f,.50f,.148f,.275f,.44f); bool fl=p.open>.5f,none=p.open>.2f&&!fl; Pose q=p; q.root={0,(fl?.12f:.55f)-bd.hip,0}; q.hR=p.hR-q.root; q.hL=p.hL-q.root; Body b=solve(q,bd);
  Face f=face(m,0xe8cfc4,0x9a8c7c,0xb0706c,0x4a6a80); int cl=m.mat(0xb8c4d0),hair=m.mat(0xd9d2c4),hair2=m.mat(0xece7dc),rug=m.mat(0x7c4048),rug2=m.mat(0xb89a78),steel=m.mat(0x9aa2a8),tyre=m.mat(0x222326),pad=m.mat(0x24303c),sock=m.mat(0xe4e4e0);
  if(!none){ for(int k=-1;k<=1;k+=2){ V h=b.pelvis+V{k*.075f,-.01f,.02f},n=fl?V{k*.10f+.10f,.12f,.46f}:V{k*.085f,.56f,.44f},a=fl?V{k*.12f+.30f,.06f,.82f}:V{k*.085f,.16f,.54f}; limb(m,h,n,a,.078f,.052f,.036f,fl?cl:rug,fl?f.skin:rug); shoe(m,a,n,sock,.036f); }
    trunk(m,b,cl,.126f,.108f,.136f); for(int k=0;k<2;k++){ V sh=k?b.shL:b.shR,e=k?b.elL:b.elR,h=k?b.haL:b.haR; m.group(.02f); m.cap(sh,mix(sh,e,.85f),.056f,.060f,cl); m.cap(mix(sh,e,.6f),e,.034f,.032f,f.skin); m.cap(e,h,.032f,.022f,f.skin); hand(m,e,h,f.skin); }
    if(!fl){ m.group(.04f); m.box({0,.605f,.26f},{.17f,.030f,.22f},.025f,rug); m.box({0,.42f,.50f},{.16f,.19f,.020f},.018f,rug); m.group(0); for(int k=-1;k<=1;k++){ m.box({k*.10f,.640f,.26f},{.010f,.004f,.22f},.003f,rug2); m.box({k*.10f,.42f,.522f},{.010f,.19f,.004f},.003f,rug2); } for(int k=0;k<2;k++) m.box({0,.33f+k*.17f,.522f},{.16f,.010f,.004f},.003f,rug2); }
    head(m,b,f,false); m.group(.03f); m.ell(b.head+b.hy*.030f-b.hz*.020f,{.090f,.103f,.098f},hair,b.hx,b.hy,b.hz); for(int k=-1;k<=1;k+=2){ m.cap(b.head+b.hy*.112f+b.hz*.030f+b.hx*(k*.010f),b.head+b.hx*(k*.080f)+b.hy*.02f+b.hz*.050f,.026f,.021f,hair2); m.cap(b.head+b.hx*(k*.081f)+b.hy*.02f+b.hz*.046f,b.head+b.hx*(k*.086f)-b.hy*.24f+b.hz*.050f,.023f,.014f,hair2); }
    { Body c=b;c.cx=b.hx;c.cz=b.hz; m.group(.03f); strands(m,c,q,b.head-b.hz*.060f,.072f,6,.40f,.036f,.020f,p.hair*.6f,.03f,hair,hair2,.08f,.03f);} }
  if(fl) return; m.group(0); m.box({0,.475f,.10f},{.205f,.022f,.22f},.015f,pad); m.box({0,.80f,-.15f},{.205f,.22f,.014f},.012f,pad);
  for(int k=-1;k<=1;k+=2){ V c{k*.265f,.305f,-.04f}; for(int j=0;j<20;j++){ float a=j*PI/10,a2=a+PI/10; m.cap(c+V{0,cosf(a)*.29f,sinf(a)*.29f},c+V{0,cosf(a2)*.29f,sinf(a2)*.29f},.015f,.015f,tyre); m.cap(c+V{k*.03f,cosf(a)*.255f,sinf(a)*.255f},c+V{k*.03f,cosf(a2)*.255f,sinf(a2)*.255f},.007f,.007f,steel); if(j%2==0) m.cap(c,c+V{0,cosf(a+p.ph*.8f)*.28f,sinf(a+p.ph*.8f)*.28f},.0045f,.0045f,steel); } m.ell(c,{.028f,.032f,.032f},steel);
    m.ell({k*.19f,.075f,.38f},{.016f,.075f,.075f},tyre); m.cap({k*.21f,.46f,.32f},{k*.17f,.14f,.50f},.011f,.011f,steel); m.box({k*.095f,.105f,.555f},{.075f,.007f,.075f},.005f,tyre); m.cap({k*.21f,1.02f,-.16f},{k*.21f,1.03f,-.29f},.016f,.016f,tyre); m.cap({k*.21f,.30f,-.15f},{k*.21f,1.02f,-.16f},.011f,.011f,steel); m.cap({k*.225f,.72f,-.12f},{k*.225f,.72f,.22f},.018f,.018f,pad); m.cap({k*.225f,.72f,.20f},{k*.225f,.46f,.22f},.010f,.010f,steel); m.cap({k*.21f,.46f,-.15f},{k*.21f,.46f,.32f},.011f,.011f,steel); } }
// Dr. Mad: a coat too white, two round lenses, and hair that has seen the lightning.
static void mad(Model&m,const Pose&p){ Build bd; bd.hip=.84f;bd.leg=.43f;bd.shW=.16f;bd.arm=.31f;bd.spine=.45f; Body b=solve(p,bd); int skin=m.mat(0xe6cdb0,0,true),coat=m.mat(0xf2f4f0),coat2=m.mat(0xc2ccd0),glove=m.mat(0x2f8a68),dark=m.mat(0x23262e),lens=m.mat(0x7affc0,.85f),brass=m.mat(0xb98a42),hair=m.mat(0xdcdce6),tie=m.mat(0x8a2438),flask=m.mat(0x58f0a0,.8f),mouth=m.mat(0x5a1c26,0,true);
  legs(m,b,dark,dark,.052f); m.group(.05f); m.cap(b.pelvis+V{0,.07f,0},b.chest,.095f,.128f,coat); m.skirt(b.pelvis+V{0,.02f,0},mix((b.hipR+b.hipL)*.5f,(b.anR+b.anL)*.5f,.62f),.115f,.205f,coat); m.group(0); m.cap(b.chest+b.cz*.112f+b.cy*.05f,b.chest+b.cz*.112f-b.cy*.17f,.026f,.034f,tie); for(int k=0;k<4;k++) m.ell(mix(b.chest,b.pelvis,.35f+k*.28f)+b.cz*.128f+b.cx*.05f,{.014f,.014f,.012f},dark);
  arms(m,b,coat,coat2,glove,.050f); m.group(0); m.cap(mix(b.elR,b.haR,.55f),mix(b.elR,b.haR,.95f),.052f,.048f,glove); m.cap(mix(b.elL,b.haL,.55f),mix(b.elL,b.haL,.95f),.052f,.048f,glove); m.cap(b.shR-b.cx*.0f+b.cy*.07f,b.pelvis+b.cx*.11f+b.cz*.11f+V{0,.06f,0},.018f,.018f,brass); for(int k=0;k<3;k++) m.ell(b.pelvis+b.cx*(-.09f+k*.09f)+b.cz*.15f+V{0,.05f,0},{.026f,.042f,.026f},k&1?tie:flask);
  { V f=b.haR+V{0,.10f,.02f}; m.ell(f,{.062f,.062f,.062f},flask); m.cap(f+V{0,.05f,0},f+V{0,.12f,0},.018f,.022f,coat2); }
  m.group(.02f); m.cap(b.neck-b.cy*.02f,b.head,.046f,.046f,skin); m.ell(b.head,{.126f,.168f,.138f},skin,b.hx,b.hy,b.hz); m.ell(b.head-b.hy*.01f+b.hz*.145f,{.018f,.034f,.03f},skin,b.hx,b.hy,b.hz); m.group(0); for(int k=-1;k<=1;k+=2){ V e=b.head+b.hx*(k*.070f)+b.hy*.03f+b.hz*.122f; m.ell(e,{.074f,.074f,.028f},brass,b.hx,b.hy,b.hz); m.ell(e+b.hz*.016f,{.060f,.060f,.024f},lens,b.hx,b.hy,b.hz); m.ell(e+b.hz*.036f,{.026f,.028f,.012f},dark,b.hx,b.hy,b.hz); m.cap(b.head-b.hy*.066f+b.hz*.150f,b.head+b.hx*(k*.105f)-b.hy*.088f+b.hz*.112f,.030f,.014f,hair); } m.ell(b.head+b.hy*.03f-b.hz*.01f,{.132f,.020f,.142f},dark,b.hx,b.hy,b.hz); m.ell(b.head-b.hy*.095f+b.hz*.112f,{.044f,.010f,.016f},mouth,b.hx,b.hy,b.hz);
  m.group(.03f); for(int k=0;k<11;k++){ float a=-1.9f+k*.38f; V d=norm(b.hx*sinf(a)+b.hy*(cosf(a)*.75f+.25f)-b.hz*.35f); V r0=b.head+b.hy*.03f-b.hz*.04f; m.cap(r0+d*.09f,r0+d*(.235f+.05f*(k%3)),.060f,.014f,hair); } }
// Three more: 2, who serves in the cafe; 3, an old man; 4, a boy with something over his ears.
static void folk(Model&m,const Pose&p,int v){ static const int SKIN[3]={0xe4bc9c,0xd9b296,0x8a5a3c},BROW[3]={0x5a3018,0xc8c4bc,0x15100e},LIP[3]={0xb05a54,0xa87468,0x7a4238},COAT[3]={0xf0eee8,0x9a8662,0x4a6a58},LEG[3]={0x24262c,0x4c4840,0x3a4660},SHO[3]={0x1a1a1c,0x4a3022,0xe8e6e0},HAIR[3]={0x8a4a22,0xdcd8d0,0x14100e},EXTRA[3]={0x1e2024,0x5c5240,0xd8602c}; const int k=v-2; const bool man=v!=2;
  Build bd=v==2?grown(.875f,.49f,.150f,.275f,.402f):v==3?grown(.885f,.50f,.172f,.285f,.407f):grown(.90f,.50f,.168f,.290f,.414f); Body b=solve(p,bd); Face f=face(m,SKIN[k],BROW[k],LIP[k],0x2a201a); int coat=m.mat(COAT[k]),leg=m.mat(LEG[k]),sho=m.mat(SHO[k]),hair=m.mat(HAIR[k]),ex=m.mat(EXTRA[k]),dark=m.mat(0x16171a);
  limb(m,b.hipR,b.knR,b.anR,.080f,.055f,.044f,leg,leg); limb(m,b.hipL,b.knL,b.anL,.080f,.055f,.044f,leg,leg); shoe(m,b.anR,b.knR,sho,.038f); shoe(m,b.anL,b.knL,sho,.038f);
  trunk(m,b,coat,man?.150f:.128f,man?.132f:.106f,.138f);
  if(v==2){ m.group(.03f); V hem=mix((b.hipR+b.hipL)*.5f,(b.knR+b.knL)*.5f,.80f); for(int q=-2;q<=2;q++) m.cap(b.pelvis+b.cz*(.122f-.006f*q*q)+b.cx*(q*.052f)+V{0,.09f,0},hem+b.cz*(.125f-.008f*q*q)+b.cx*(q*.060f),.026f,.028f,ex); m.group(0); m.cap(b.pelvis+b.cz*.128f-b.cx*.06f+V{0,.10f,0},b.pelvis+b.cz*.128f+b.cx*.06f+V{0,.10f,0},.018f,.018f,ex); m.cap(b.chest+b.cz*.088f+b.cy*.09f,b.chest+b.cz*.112f-b.cy*.12f,.010f,.010f,ex); }
  if(v==3){ m.group(.04f); m.skirt(b.pelvis+V{0,.05f,0},b.pelvis-V{0,.34f,0},.146f,.182f,coat); m.group(0); for(int q=-1;q<=1;q+=2) m.cap(b.chest+b.cy*.10f+b.cx*(q*.045f)+b.cz*.080f,b.chest-b.cy*.12f+b.cx*(q*.012f)+b.cz*.118f,.015f,.010f,coat); m.cap(b.chest+b.cy*.10f+b.cz*.078f,b.chest-b.cy*.06f+b.cz*.108f,.036f,.014f,ex); }
  if(v==4){ m.group(.03f); m.cap(b.neck-b.cz*.055f-b.cx*.07f-b.cy*.01f,b.neck-b.cz*.055f+b.cx*.07f-b.cy*.01f,.052f,.052f,coat); m.cap(b.pelvis+b.cz*.105f-b.cx*.08f+V{0,.10f,0},b.pelvis+b.cz*.105f+b.cx*.08f+V{0,.10f,0},.050f,.050f,coat); m.group(0); m.ell(b.chest-b.cy*.02f+b.cz*.112f,{.052f,.052f,.012f},ex,b.cx,b.cy,b.cz); }
  for(int q=0;q<2;q++){ V sh=q?b.shL:b.shR,e=q?b.elL:b.elR,h=q?b.haL:b.haR; m.group(.02f); m.cap(sh,e,.057f,.047f,coat); if(v==2){ m.cap(e,h,.034f,.024f,f.skin); m.cap(e,mix(e,h,.12f),.046f,.044f,coat); } else m.cap(e,mix(e,h,.93f),.046f,.036f,coat); hand(m,e,h,f.skin); }
  if(v==3){ V h=b.haR+norm(b.haR-b.elR)*.05f; m.group(0); m.cap(h,V{h.x-.01f,.01f,h.z+.07f},.012f,.010f,m.mat(0x5a3a22)); m.cap(h-V{0,0,.05f},h+V{0,.0f,.05f},.015f,.015f,m.mat(0x5a3a22)); }
  head(m,b,f,man); m.group(.025f);
  if(v==2){ m.ell(b.head+b.hy*.032f-b.hz*.022f,{.090f,.100f,.098f},hair,b.hx,b.hy,b.hz); for(int q=-1;q<=1;q+=2) m.cap(b.head+b.hy*.112f+b.hz*.038f,b.head+b.hx*(q*.074f)+b.hy*.040f+b.hz*.058f,.024f,.018f,hair); m.ell(b.head+b.hy*.115f-b.hz*.075f,{.050f,.046f,.050f},hair,b.hx,b.hy,b.hz); }
  if(v==3){ for(int q=-1;q<=1;q+=2) m.cap(b.head+b.hx*(q*.072f)+b.hy*.005f-b.hz*.015f,b.head+b.hx*(q*.050f)-b.hy*.02f-b.hz*.075f,.024f,.024f,hair); m.group(.012f); m.cap(b.head+b.hy*.068f-b.hz*.012f,b.head+b.hy*.082f-b.hz*.012f,.096f,.082f,ex); m.cap(b.head+b.hy*.058f+b.hz*.060f-b.hx*.045f,b.head+b.hy*.058f+b.hz*.060f+b.hx*.045f,.038f,.038f,ex); m.group(0); m.cap(b.head-b.hy*.040f+b.hz*.094f-b.hx*.024f,b.head-b.hy*.040f+b.hz*.094f+b.hx*.024f,.011f,.011f,hair); }
  if(v==4){ m.ell(b.head+b.hy*.045f-b.hz*.020f,{.090f,.092f,.094f},hair,b.hx,b.hy,b.hz); for(int q=0;q<7;q++){ float a=q*.9f; m.ell(b.head+b.hy*.100f+b.hx*(.055f*sinf(a))+b.hz*(.050f*cosf(a)-.01f),{.032f,.030f,.032f},hair,b.hx,b.hy,b.hz); } m.group(0); for(int q=-1;q<=1;q+=2){ m.ell(b.head+b.hx*(q*.094f)-b.hy*.002f,{.020f,.038f,.036f},ex,b.hx,b.hy,b.hz); m.cap(b.head+b.hx*(q*.098f)+b.hy*.03f,b.head+b.hx*(q*.070f)+b.hy*.112f,.010f,.010f,dark); } m.cap(b.head-b.hx*.070f+b.hy*.112f,b.head+b.hx*.070f+b.hy*.112f,.012f,.012f,dark); } }
// Dr. Mad as he wants to be seen: a long dark coat, a white collar, his red tie, silver hair combed back, and two thin rings of gold.
static void doctor(Model&m,const Pose&p){ Build bd=grown(.945f,.53f,.176f,.300f,.436f); Body b=solve(p,bd); Face f=face(m,0xe2c0a2,0x8a8e98,0xa86c60,0x2a6a54); int coat=m.mat(0x232838),coat2=m.mat(0x343b50),leg=m.mat(0x1c2029),sho=m.mat(0x120e0d),hair=m.mat(0xa8adb9),hair2=m.mat(0xd2d6de),shirt=m.mat(0xeef1f5),tie=m.mat(0x8a2438),gold=m.mat(0xd0a048);
  limb(m,b.hipR,b.knR,b.anR,.080f,.056f,.046f,leg,leg); limb(m,b.hipL,b.knL,b.anL,.080f,.056f,.046f,leg,leg); shoe(m,b.anR,b.knR,sho,.040f); shoe(m,b.anL,b.knL,sho,.040f);
  trunk(m,b,coat,.148f,.120f,.134f); m.group(.05f); m.skirt(b.pelvis+V{0,.06f,0},mix((b.hipR+b.hipL)*.5f,(b.knR+b.knL)*.5f,1.12f),.132f,.196f,coat);
  m.group(0); V c=b.chest+b.cz*.104f; m.cap(c+b.cy*.085f-b.cz*.020f,c-b.cy*.09f,.038f,.012f,shirt); m.cap(c+b.cy*.070f+b.cz*.006f,c-b.cy*.09f+b.cz*.010f,.012f,.016f,tie); for(int q=-1;q<=1;q+=2){ m.cap(c+b.cy*.115f+b.cx*(q*.050f)-b.cz*.030f,c-b.cy*.11f+b.cx*(q*.014f)+b.cz*.006f,.019f,.012f,coat2); m.ell(b.pelvis+b.cz*.138f+b.cx*(q*.045f)+V{0,.13f,0},{.010f,.010f,.007f},gold); }
  for(int q=0;q<2;q++){ V sh=q?b.shL:b.shR,e=q?b.elL:b.elR,h=q?b.haL:b.haR; m.group(.02f); m.cap(sh,e,.059f,.049f,coat); m.cap(e,mix(e,h,.90f),.047f,.038f,coat); m.group(0); m.cap(mix(e,h,.89f),mix(e,h,.96f),.035f,.034f,shirt); hand(m,e,h,f.skin); }
  head(m,b,f,true); m.group(.025f); m.ell(b.head+b.hy*.046f-b.hz*.026f,{.083f,.086f,.093f},hair,b.hx,b.hy,b.hz); for(int q=-2;q<=2;q++) m.cap(b.head+b.hx*(q*.027f)+b.hy*(.104f-.007f*q*q)+b.hz*.052f,b.head+b.hx*(q*.030f)+b.hy*(.085f-.006f*q*q)-b.hz*.070f,.020f,.024f,q&1?hair2:hair);
  m.group(0); for(int q=-1;q<=1;q+=2){ m.cap(b.head-b.hy*.038f+b.hz*.097f,b.head-b.hy*.045f+b.hx*(q*.028f)+b.hz*.090f,.010f,.006f,hair2); V e=b.head+b.hx*(q*.032f)+b.hy*.012f+b.hz*.100f; for(int k=0;k<10;k++){ const float a=k*PI/5,a2=a+PI/5; m.cap(e+b.hx*(.023f*cosf(a))+b.hy*(.021f*sinf(a)),e+b.hx*(.023f*cosf(a2))+b.hy*(.021f*sinf(a2)),.0032f,.0032f,gold); } } }
// The people of the street. There are two of them.
static void city(Model&m,const Pose&p,int v){ if(v>1){ folk(m,p,v); return; } Build bd=v?grown(.875f,.49f,.150f,.275f,.402f):grown(.935f,.53f,.188f,.300f,.432f); Body b=solve(p,bd); Face f=face(m,v?0xa8744e:0xd8a888,v?0x20140f:0x4a3424,v?0x8a3c38:0xb07868,0x2a1c14); int coat=m.mat(v?0x9c4a38:0x343c48),leg=m.mat(v?0x2c3e5a:0x2a303a),sho=m.mat(v?0xe4e2dc:0x1c1614),hair=m.mat(v?0x1e1412:0x4c3524),shirt=m.mat(v?0xe6dcc0:0xe4e8ee),thing=m.mat(v?0xd0a628:0x101216),scr=m.mat(0xa0d0f0,.7f),tie=m.mat(v?0xd0a628:0x6a2430);
  limb(m,b.hipR,b.knR,b.anR,v?.080f:.086f,v?.052f:.062f,v?.038f:.052f,leg,leg); limb(m,b.hipL,b.knL,b.anL,v?.080f:.086f,v?.052f:.062f,v?.038f:.052f,leg,leg); shoe(m,b.anR,b.knR,sho,v?.036f:.040f); shoe(m,b.anL,b.knL,sho,v?.036f:.040f);
  trunk(m,b,coat,v?.132f:.160f,v?.108f:.128f,v?.142f:.140f); m.group(.05f); m.skirt(b.pelvis+V{0,.05f,0},b.pelvis-V{0,v?.30f:.10f,0},v?.130f:.142f,v?.172f:.158f,coat);
  m.group(0); V c=b.chest+b.cz*(v?.092f:.112f); m.cap(c+b.cy*.075f-b.cz*.018f,c-b.cy*.10f,.034f,.012f,shirt); if(!v){ m.cap(c+b.cy*.06f+b.cz*.004f,c-b.cy*.10f+b.cz*.008f,.012f,.016f,tie); for(int q=-1;q<=1;q+=2) m.cap(c+b.cy*.10f+b.cx*(q*.045f)-b.cz*.03f,c-b.cy*.12f+b.cx*(q*.012f)+b.cz*.004f,.014f,.010f,coat); }
  for(int q=0;q<2;q++){ V sh=q?b.shL:b.shR,e=q?b.elL:b.elR,h=q?b.haL:b.haR; m.group(.02f); m.cap(sh,e,v?.054f:.062f,v?.044f:.052f,coat); m.cap(e,mix(e,h,.93f),v?.043f:.050f,v?.033f:.038f,coat); hand(m,e,h,f.skin); }
  if(!v){ V h=b.haR+norm(b.haR-b.elR)*.05f; m.group(0); m.box(h+V{.0f,.035f,.012f},{.037f,.074f,.005f},.005f,thing); m.box(h+V{0,.035f,.004f},{.032f,.066f,.004f},.003f,scr); } else { V h=b.haL-V{0,.06f,0}; m.group(0); m.box(h-V{0,.22f,0},{.050f,.11f,.15f},.025f,thing); m.cap(h-V{0,.12f,.09f},h+V{0,.01f,0},.007f,.007f,thing); m.cap(h-V{0,.12f,-.09f},h+V{0,.01f,0},.007f,.007f,thing); }
  head(m,b,f,!v); m.group(.025f); if(v){ m.ell(b.head+b.hy*.032f-b.hz*.022f,{.092f,.102f,.100f},hair,b.hx,b.hy,b.hz); m.cap(b.head+b.hy*.112f+b.hz*.040f,b.head+b.hx*.070f+b.hy*.050f+b.hz*.062f,.024f,.018f,hair); m.cap(b.head+b.hy*.112f+b.hz*.040f,b.head-b.hx*.074f+b.hy*.040f+b.hz*.058f,.024f,.018f,hair); m.cap(b.head-b.hz*.10f+b.hy*.03f,b.head-b.hz*(.155f+p.hair*.3f)-b.hy*.13f,.042f,.020f,hair); } else { m.ell(b.head+b.hy*.045f-b.hz*.022f,{.085f,.088f,.092f},hair,b.hx,b.hy,b.hz); m.cap(b.head+b.hy*.108f+b.hz*.045f-b.hx*.035f,b.head+b.hy*.098f+b.hz*.060f+b.hx*.045f,.024f,.017f,hair); } }
// A dog of no particular kind. Hands and feet are its four paws, headP how low it holds its head, open: it trots.
static void dog(Model&m,const Pose&p){ int fur=m.mat(0xb07c48),pale=m.mat(0xe8d8bc),dark=m.mat(0x2a201a),red=m.mat(0xb8342c),brass=m.mat(0xd0a848); const float a=p.ph*2*PI,k=p.open; const float up=.018f*k*fabsf(sinf(a)); V bk{0,.42f+up,-.20f},ch{0,.44f+up*.6f,.18f},nk{0,.56f+up*.6f,.30f},h{0,.67f+up*.6f-p.headP*.3f,.40f};
  m.group(.05f); m.cap(bk,ch,.098f,.118f,fur); m.ell(ch-V{0,.045f,-.02f},{.080f,.090f,.10f},pale); m.cap(ch,nk,.085f,.062f,fur); m.group(.02f);
  for(int q=0;q<4;q++){ const bool front=q<2; const float side=q&1?1.f:-1.f,ph=a+((q==0||q==3)?0:PI),sw=.15f*k*cosf(ph),li=.07f*k*std::max(0.f,-sinf(ph)); V t{side*.062f,(front?.40f:.38f)+up,front?.18f:-.20f},f{side*.062f,.028f+li,t.z+sw+(front?.0f:-.02f)},j=mix(t,f,.52f)+V{0,0,front?.018f:-.055f}; m.cap(t,j,front?.048f:.062f,.030f,fur); m.cap(j,f,.028f,.022f,fur); m.ell(f+V{0,-.006f,.022f},{.028f,.022f,.040f},pale); }
  m.group(.03f); m.ell(h,{.066f,.064f,.080f},fur); m.cap(h+V{0,-.018f,.06f},h+V{0,-.030f,.135f},.036f,.026f,pale); m.group(0); m.ell(h+V{0,-.016f,.160f},{.016f,.013f,.012f},dark); for(int q=-1;q<=1;q+=2){ m.ell(h+V{q*.034f,.018f,.066f},{.010f,.011f,.009f},dark); m.group(.01f); m.cap(h+V{q*.052f,.045f,-.01f},h+V{q*.082f,-.045f+.02f*k*sinf(a),.004f},.026f,.018f,fur); m.group(0); }
  m.cap(nk+V{0,-.01f,.01f},nk+V{0,.02f,-.015f},.074f,.070f,red); m.ell(nk+V{0,-.075f,.055f},{.014f,.014f,.010f},brass); m.group(.02f); V t0=bk+V{0,.05f,-.08f},t1=t0+V{.05f*sinf(a*(k>0?2:1)),.10f,-.09f},t2=t1+V{.07f*sinf(a*(k>0?2:1)),.09f,-.03f}; m.cap(t0,t1,.028f,.024f,fur); m.cap(t1,t2,.024f,.014f,pale); }
// Those who play in the street: 0 a woman with a guitar, 1 a man with a violin.
static void player(Model&m,const Pose&p,int v){ Build bd=v?grown(.93f,.52f,.180f,.300f,.430f):grown(.89f,.50f,.155f,.285f,.410f); Body b=solve(p,bd); Face f=face(m,v?0x9a6844:0xe6bc9c,v?0x1a1210:0x6a4a20,v?0x84443c:0xb45a5a,0x2a1c14); int coat=m.mat(v?0x2c3038:0x8a5a2c),leg=m.mat(v?0x20222a:0x34486a),sho=m.mat(v?0x141416:0x6a3a20),hair=m.mat(v?0x18120f:0xb8863c),hat=m.mat(v?0x3a3e48:0x3c5a48),shirt=m.mat(v?0xe4e0d8:0xd8d0bc),wood=m.mat(v?0x8a3c1c:0xc88a40),wood2=m.mat(v?0x3a1c10:0x5a3418),str=m.mat(0xe8e4d0,.10f),hole=m.mat(0x1a120c);
  limb(m,b.hipR,b.knR,b.anR,.080f,.055f,.044f,leg,leg); limb(m,b.hipL,b.knL,b.anL,.080f,.055f,.044f,leg,leg); shoe(m,b.anR,b.knR,sho,.038f); shoe(m,b.anL,b.knL,sho,.038f); trunk(m,b,coat,v?.150f:.130f,v?.130f:.108f,.138f); m.group(.03f); m.skirt(b.pelvis+V{0,.05f,0},b.pelvis-V{0,v?.30f:.12f,0},.140f,.166f,coat); m.group(0); m.cap(b.chest+b.cy*.09f+b.cz*.080f,b.chest-b.cy*.08f+b.cz*.108f,.034f,.014f,shirt);
  for(int q=0;q<2;q++){ V sh=q?b.shL:b.shR,e=q?b.elL:b.elR,h=q?b.haL:b.haR; m.group(.02f); m.cap(sh,e,.058f,.048f,coat); m.cap(e,mix(e,h,.93f),.046f,.036f,coat); hand(m,e,h,f.skin); }
  if(!v){ V c=b.pelvis+V{-.06f,.20f,.185f},n=norm(V{.62f,.30f,.0f}),o=c+n*.20f; m.group(.03f); m.ell(c-n*.10f,{.135f,.145f,.045f},wood); m.ell(c+n*.09f,{.105f,.112f,.043f},wood); m.group(0); m.cap(c+n*.15f+V{0,0,.030f},c+n*.58f+V{0,0,.030f},.022f,.018f,wood2); m.ell(c+n*.65f+V{0,0,.026f},{.034f,.040f,.014f},wood2); m.ell(c+n*.03f+V{0,0,.045f},{.038f,.038f,.006f},hole); m.cap(c-n*.12f+V{0,0,.050f},c+n*.58f+V{0,0,.054f},.007f,.006f,str); m.cap(o,b.shL+b.cz*.05f,.014f,.014f,wood2); }
  else { V c=b.shL+b.cz*.12f+V{.02f,.075f,0},n=norm(V{.30f,-.05f,.80f}); m.group(.02f); m.ell(c+n*.04f,{.075f,.030f,.085f},wood); m.ell(c+n*.15f,{.060f,.028f,.070f},wood); m.group(0); m.cap(c+n*.19f+V{0,.02f,0},c+n*.42f+V{0,.02f,0},.013f,.011f,wood2); V q=c+n*.12f+V{0,.050f,0},d=norm(q-b.haR); m.cap(b.haR,q+d*.16f,.0065f,.0055f,str); }
  head(m,b,f,v==1); m.group(.025f); if(v){ m.ell(b.head+b.hy*.040f-b.hz*.025f,{.088f,.090f,.094f},hair,b.hx,b.hy,b.hz); m.cap(b.head-b.hy*.075f+b.hz*.060f,b.head-b.hy*.105f+b.hz*.058f,.040f,.026f,hair); m.group(.01f); m.cap(b.head+b.hy*.082f,b.head+b.hy*.145f,.092f,.080f,hat); m.cap(b.head+b.hy*.075f-b.hz*.02f,b.head+b.hy*.078f+b.hz*.02f,.122f,.122f,hat); }
  else { m.ell(b.head+b.hy*.032f-b.hz*.022f,{.092f,.102f,.100f},hair,b.hx,b.hy,b.hz); for(int q=-1;q<=1;q+=2) m.cap(b.head+b.hx*(q*.080f)+b.hy*.03f+b.hz*.02f,b.head+b.hx*(q*.100f)-b.hy*.19f+b.hz*.03f,.034f,.018f,hair); m.group(.01f); m.ell(b.head+b.hy*.070f-b.hz*.018f,{.100f,.074f,.106f},hat,b.hx,b.hy,b.hz); } }
static void guitar(Model&m,const Pose&p){player(m,p,0);} static void violin(Model&m,const Pose&p){player(m,p,1);}
// Desiris without her chair: her body from the hips (at h) to the head (at t), her knees, her feet. Clare carries her; the water carries her.
static void lying(Model&m,const Pose&p,V hip,V chest,V headAt,V kn,V an,V up,V hR,V hL){ Face f=face(m,0xe8cfc4,0x9a8c7c,0xb0706c,0x4a6a80); int cl=m.mat(0xdde5ee),hair=m.mat(0xe4e2ea),hair2=m.mat(0xf4f2f6); V along=norm(headAt-chest),side=norm(cross(along,up)); up=norm(cross(side,along));
  m.group(.05f); m.ell(chest,{.112f,.088f,.150f},cl,side,up,along); m.cap(mix(hip,chest,.3f),mix(hip,chest,.7f),.098f,.100f,cl); m.ell(hip,{.128f,.100f,.115f},cl,side,up,along); for(int k=-1;k<=1;k+=2){ V o=side*(k*.066f); m.group(.03f); m.cap(hip+o,kn+o*.9f,.080f,.060f,cl); m.cap(kn+o*.9f,mix(kn,an,.35f)+o*.8f,.056f,.050f,cl); m.cap(mix(kn,an,.3f)+o*.8f,an+o*.7f,.042f,.030f,f.skin); m.cap(an+o*.7f,an+o*.7f+norm(an-kn)*.05f+up*.07f,.028f,.020f,f.skin); }
  for(int k=0;k<2;k++){ V sh=chest+along*.10f+side*(k?-.13f:.13f),h=k?hL:hR,e=mix(sh,h,.5f)-up*.04f; m.group(.02f); m.cap(sh,e,.052f,.042f,cl); m.cap(e,h,.034f,.022f,f.skin); m.cap(h,h+norm(h-e)*.08f,.022f,.011f,f.skin); }
  Body b; b.head=headAt; b.neck=chest+along*.17f; b.hy=along; b.hz=up; b.hx=cross(b.hy,b.hz); b.cy=along; b.cz=up; b.cx=b.hx; head(m,b,f,false); m.group(.03f); m.ell(headAt+along*.030f-up*.020f,{.090f,.103f,.098f},hair,b.hx,b.hy,b.hz);
  for(int k=0;k<7;k++){ const float u=k/3.f-1; V r=headAt+along*.05f+b.hx*(u*.07f)-up*.03f; if(p.open>.5f){ V d=norm(along*(1-.45f*u*u)+b.hx*(u*1.1f)); m.cap(r,r+d*(.20f+.03f*sinf(p.ph*2*PI+k))-up*.02f,.026f,.020f,k&1?hair:hair2); m.cap(r+d*.20f-up*.02f,r+d*.36f+b.hx*(.03f*sinf(p.ph*2*PI+k*1.7f))-up*.025f,.020f,.008f,k&1?hair:hair2); } else { m.cap(r,r+V{.01f*u,-.16f,.02f*u},.026f,.022f,k&1?hair:hair2); m.cap(r+V{.01f*u,-.16f,.02f*u},r+V{.03f*u+p.hair*.05f*sinf(p.ph*2*PI),-.33f,.03f*u},.022f,.010f,k&1?hair:hair2); } } }
static void carry(Model&m,const Pose&p){ gown(m,p); const float y=p.root.y; V h{.16f,.98f+y,.31f},c{-.18f,1.08f+y,.31f}; lying(m,p,h,c,{-.40f,1.22f+y,.27f},{.46f,1.10f+y,.34f},{.56f,.76f+y,.36f},V{-.12f,.45f,.90f},{-.04f,1.36f+y,.02f},{.06f,1.12f+y,.42f}); }
static void afloat(Model&m,const Pose&p){ const float w=.012f*sinf(p.ph*2*PI); lying(m,p,{.12f,.06f+w,0},{-.22f,.075f+w*1.3f,0},{-.50f,.10f+w*1.5f,0},{.52f,.05f-w,0},{.90f,.02f-w,0},{0,1,0},{-.10f+.03f*p.lean,.05f+w,.46f},{-.08f-.03f*p.lean,.05f-w,-.46f}); }
static void cityA(Model&m,const Pose&p){city(m,p,0);} static void cityB(Model&m,const Pose&p){city(m,p,1);} static void cityC(Model&m,const Pose&p){city(m,p,2);} static void cityD(Model&m,const Pose&p){city(m,p,3);} static void cityE(Model&m,const Pose&p){city(m,p,4);}
// ---------------------------------------------------------------- what fell off the loom: a boar as big as a cart, and the scraps that live in its seams
// They are modelled at the size they have in the game, in metres, and `shrink` brings them to the size of the sheet: the baker draws a sheet `scale` times
// larger and the game shows it `scale` times larger again, so one metre in the game is 1/scale² here.
static const float BOAR_S=1.45f,SCRAP_S=.62f;
struct Fr { V o,x{1,0,0},y{0,1,0},z{0,0,1}; float s=1; V at(V p)const{ return o+(x*p.x+y*p.y+z*p.z)*s; } V dir(V d)const{ return x*d.x+y*d.y+z*d.z; } };
static Fr frame(V o,float pitch,float roll,float yaw,float s=1){ auto R=[&](V v){ return rotY(rotZ(rotX(v,pitch),roll),yaw); }; Fr f; f.o=o; f.x=R({1,0,0}); f.y=R({0,1,0}); f.z=R({0,0,1}); f.s=s; return f; }
// a stiff part (a trunk, a head) is built at the origin, with all its stitches, and then set in its place: what is sewn on it never swims from one frame to the next
static void put(Model&m,const Model&t,const Fr&f){ int g0=m.grp+1; for(Prim q:t.p){ q.a=f.at(q.a); q.b=f.at(q.b); q.bc=f.at(q.bc); q.br*=f.s; q.r1*=f.s; q.r2*=f.s; q.rad=q.rad*f.s; q.k*=f.s; q.ex=f.dir(q.ex); q.ey=f.dir(q.ey); q.ez=f.dir(q.ez); q.grp+=g0; m.p.push_back(q); } m.grp=g0+t.grp; }
static void shrink(Model&m,float k){ for(Prim&q:m.p){ q.a=q.a*k; q.b=q.b*k; q.bc=q.bc*k; q.br*=k; q.r1*=k; q.r2*=k; q.rad=q.rad*k; q.k*=k; } }
static bool onto(const Model&t,V from,V d,V&hit,int*mat=0){ float s=0; for(int i=0;i<60&&s<4;i++){ float e=scene(t,from+d*s,mat); if(e<.004f){ hit=from+d*s; return true; } s+=e*.9f; } return false; }
// Basting: wherever two cloths meet on a trunk that lies along z, a pale stitch crosses the seam. Rings find the seams that run along it, lines those that run round it.
static void baste(Model&t,float z0,float z1,float yc,int rings,int lines,float half,float r,int thread){
  struct St { V a,b; }; vector<St> st; auto hit=[&](float an,float z,V&h,int&mt){ V c{0,yc,z},d{cosf(an),sinf(an),0}; if(!onto(t,c+d*1.6f,d*-1,h,&mt)) return false; h=h+d*(r*.55f); return true; };
  auto add=[&](V A,V B){ for(St&s:st) if(len((s.a+s.b)*.5f-(A+B)*.5f)<half*2.4f) return; st.push_back({A,B}); };
  for(int i=0;i<rings;i++){ float z=mixf(z0,z1,(i+.5f)/rings); int pm=-1; for(int j=0;j<=180;j++){ float an=j*2*PI/180; V h; int mt; if(!hit(an,z,h,mt)){ pm=-1; continue; } if(pm>=0&&mt!=pm){ float da=half/std::max(half,len(h-V{0,yc,z})); V A,B; int q; if(hit(an-PI/180-da,z,A,q)&&hit(an-PI/180+da,z,B,q)) add(A,B); } pm=mt; } }
  for(int i=0;i<lines;i++){ float an=(i+.5f)*2*PI/lines,dz=half*.3f; int pm=-1; for(float z=z0;z<=z1;z+=dz){ V h; int mt; if(!hit(an,z,h,mt)){ pm=-1; continue; } if(pm>=0&&mt!=pm){ V A,B; int q; if(hit(an,z-dz*.5f-half,A,q)&&hit(an,z-dz*.5f+half,B,q)) add(A,B); } pm=mt; } }
  t.group(0); for(St&s:st) t.cap(s.a,s.b,r,r,thread); }
// The pose of a thing on four hooves. ph: the cycle; open: the gallop; root, lean, roll, twist: the body; headP, headY: the head, down and aside;
// hR hL fR fL: what each hoof does besides (front right, front left, hind right, hind left; x aside, y up, z forward); glow: the eyes; cape: the needles (1 bristling, -1 laid flat);
// hair: how far the seams have come apart; wd.x: how flat it lies; wd.y: how limp the legs hang from it; wd.z: the jaw
static Pose hoofed(){ Pose p; p.hR=p.hL=p.fR=p.fL=p.wd=V{0,0,0}; return p; }
static void hoofLeg(Model&m,const Fr&f,V hl,V o,float limp,float l1,float l2,float r,bool front,int thigh,int shin,int hoof,int thread){
  V hip=f.at(hl),fw=norm(V{f.z.x,0,f.z.z}),sd=norm(V{f.x.x,0,f.x.z}); V fW=V{hip.x,r,hip.z}+sd*o.x+fw*o.z+V{0,o.y,0},fB=f.at(hl+V{o.x,-(l1+l2)*.92f+o.y,o.z}); V an=mix(fW,fB,limp); an.y=std::max(an.y,r);
  V kn=ik(hip,an,l1,l2,f.dir({0,.1f,front?1.f:-1.f})); m.group(r*.4f); m.cap(hip,kn,r*2.15f,r*1.38f,thigh); m.cap(kn,an,r*1.26f,r,shin);
  V u=norm(kn-an),X=limp>.5f?f.x:sd,Z=limp>.5f?f.z:fw,Y=cross(Z,X),e1=norm(cross(u,Z)),e2=cross(u,e1); m.group(0); if(thread>=0) for(int j=0;j<6;j++){ V d=e1*cosf(j*PI/3+.5f)+e2*sinf(j*PI/3+.5f); V c=kn-u*(r*.25f)+d*(r*1.36f); m.cap(c+u*(r*.55f),c-u*(r*.55f),r*.17f,r*.17f,thread); }
  m.group(r*.08f); for(int q=-1;q<=1;q+=2) m.ell(an+X*(q*r*.54f)+Z*(r*.55f)-Y*(r*.36f),{r*.60f,r*.62f,r*1.18f},hoof,X,Y,Z); }
// The boar. A hump of a shoulder, a low heavy head, four tusks, six eyes that are slits, needles and pins for bristles; and a seam that has burst along its flank.
static void boar(Model&m,const Pose&p){
  int plum=m.mat(0x4c2452),night=m.mat(0x1e2238),blood=m.mat(0x6e1e26),dusk=m.mat(0x5e3a66),sock=m.mat(0x15131f),bone=m.mat(0xe6dcc2),stuff=m.mat(0xe4d8c0),hole=m.mat(0x0c0810),eye=m.mat(0xff7a1e,clampf(.30f+.42f*p.glow,0,1),true),
      steel=m.mat(0xc4ccd8,.12f),red=m.mat(0xc8202e),teal=m.mat(0x2f8f8a),tusk=m.mat(0xf4ecd6,.06f),horn=m.mat(0x8c7b74),nose=m.mat(0x7a3a44),peep=m.mat(0xffa030,clampf(.45f+.35f*p.glow,0,1),true);
  float a=p.ph*2*PI,g=p.open,br=sinf(a)*(1-g),flat=p.wd.x,limp=p.wd.y,burst=p.hair,fx=1-.74f*flat,ap=.12f*burst,bob=-.11f*g*sinf(a),pit=.11f*g*cosf(a+.6f);
  Fr f=frame(p.root+V{0,1.08f+.018f*br+bob,-.22f},p.lean+pit,p.roll,p.twist,1+.02f*br);
  Model t; t.group(.10f); t.ell({0,-.09f,-.20f},{.50f*fx,.43f,.70f},plum); t.ell({0,.06f,.34f+ap},{.54f*fx,.58f,.50f},night); t.ell({0,.34f,.16f+ap},{.33f*fx,.32f,.52f},night,{1,0,0},{0,1,.22f},{0,-.22f,1}); t.ell({0,-.13f,-.72f-ap},{.45f*fx,.40f,.44f},blood); t.ell({0,-.22f,-.10f},{.43f*fx,.28f,.60f},dusk);
  auto at=[&](float an,float z,V&P,V&n){ n=V{cosf(an),sinf(an),0}; return onto(t,V{0,-.02f,z}+n*1.6f,n*-1,P); };
  { static const float PA[10][5]={{PI-.85f,-.22f,.25f,.19f,2},{PI+.45f,.44f,.21f,.17f,0},{PI-.25f,-.82f,.19f,.18f,1},{PI-.50f,.50f,.20f,.17f,3},{PI+1.0f,.02f,.19f,.15f,2},{.55f,-.28f,.26f,.20f,3},{-.20f,.44f,.22f,.18f,2},{.30f,-.80f,.19f,.18f,0},{.95f,.42f,.20f,.16f,0},{-.9f,-.2f,.2f,.15f,1}};
    int hide[4]={plum,night,blood,dusk}; for(int i=0;i<10;i++){ V P,n; if(!at(PA[i][0],PA[i][1],P,n)) continue; float d0=PA[i][3]*PA[i][3]*.75f; t.group(0); t.ell(P-n*d0,{PA[i][2],PA[i][3]*mixf(1,fx,.5f),d0+.035f},hide[(int)PA[i][4]],{0,0,1},cross(n,{0,0,1}),n); } }
  baste(t,-1.14f-ap,.82f+ap,-.02f,10,12,.055f,.017f,bone);
  { float an=PI+.10f; static const float GZ[4]={-.62f,-.40f,-.16f,.06f},GH[4]={.10f,.17f,.17f,.10f}; t.group(0); for(int i=0;i<4;i++){ V P,n; if(at(an,GZ[i],P,n)) t.ell(P-n*.03f,{.17f,GH[i],.085f},hole,{0,0,1},cross(n,{0,0,1}),n); }     // the seam that burst
    static const float SZ[5]={-.60f,-.40f,-.50f,.06f,-.26f},SR[5]={.13f,.17f,.14f,.07f,.10f},SA[5]={.20f,.30f,.66f,.22f,.36f},SO[5]={.45f,.50f,.75f,.4f,.5f}; t.group(.05f); for(int i=0;i<5;i++){ V Q,q; if(at(an+SA[i],SZ[i],Q,q)){ float r=SR[i]*(1+.4f*burst); t.ell(Q+q*(r*SO[i]),{r*mixf(1,fx,.6f),r*.9f,r},stuff); } }
    for(int i=0;i<2;i++){ V Q,q; if(at(an+(i?.07f:-.08f),i?.0f:-.22f,Q,q)){ V e=norm(V{0,i?.30f:-.22f,1}),ex=norm(e-q*dot(e,q)); float L=i?.050f:.078f; t.group(0); t.ell(Q+q*.068f,{L,L*.38f,.020f},peep,ex,cross(q,ex),q); } }      // somebody lives in there
    t.group(.02f); for(int i=0;i<6;i++){ V Q,q; if(at(an-.33f+.05f*(i&1),-.76f+.19f*i,Q,q)) t.cap(Q,Q+q*.10f+V{0,.02f,0},.058f,.016f,i&1?plum:dusk); } for(int i=0;i<2;i++){ V Q,q; if(at(an+.30f,-.12f+.17f*i,Q,q)) t.cap(Q,Q+q*.09f-V{0,.04f,0},.05f,.016f,dusk); }
    t.group(0); for(int i=0;i<2;i++){ V Q,q; if(at(an-.30f,-.06f+.14f*i,Q,q)) t.cap(Q+q*.09f,Q+q*.11f+V{0,-.15f-.05f*i,.03f*sinf(a+i)},.014f,.012f,bone); } }
  if(burst>.02f){ static const float BA[8][2]={{PI/2+.5f,.05f},{PI-.9f,-.45f},{PI+.9f,.10f},{PI-.2f,.60f},{.4f,-.2f},{PI/2-.3f,-.45f},{PI+1.3f,-.40f},{PI-.5f,-.95f}}; t.group(.06f); for(int i=0;i<8;i++){ float r=.17f*clampf(burst*1.6f-i*.1f,0,1); V Q,q; if(r>.02f&&at(BA[i][0],BA[i][1],Q,q)) t.ell(Q+q*(r*.3f*fx),{r*mixf(1,fx,.7f),r,r},stuff); } }
  { int pin[3]={red,stuff,teal}; float bk=.62f-.52f*p.cape+.20f*g,sp=.10f+.24f*std::max(0.f,p.cape); t.group(0); for(int i=0;i<13;i++){ bool mid=i<11; float z=mid?.78f-.17f*i:.50f,x=mid?(i&1?.03f:-.03f):(i&1?.24f:-.24f); V P; if(!onto(t,{x*fx,2.6f,z},{0,-1,0},P)) continue;      // the crest
      float sd=(i&1?1:-1)*(mid?sp*(1+.5f*sinf(i*12.9f)):sp+.45f),L=(mid?.28f+.30f*expf(-(z-.25f)*(z-.25f)/.2f)+.05f*sinf(i*7.3f):.26f)*(1+.22f*std::max(0.f,p.cape)); V d=norm(V{sinf(sd),cosf(sd)*cosf(bk),-sinf(bk)}); t.cap(P-d*.06f,P+d*L,.016f,.007f,steel);
      if(i%3!=1) t.ell(P+d*(L+.02f),{.040f,.040f,.040f},pin[i%3]); else if(mid&&i%2){ V T=P+d*L; curve(t,T,T+V{.06f*sinf(a+i),-.10f,-.14f-.06f*g},T+V{.10f*sinf(a+i+1),-.40f+.25f*g,-.22f-.12f*g},.014f,.012f,red,4); } } }
  { V T{0,.14f,-1.16f-ap}; t.group(.02f); t.cap({0,.08f,-1.08f-ap},T,.07f,.035f,blood); t.group(0); for(int j=0;j<5;j++){ V d=norm(V{(j-2)*.30f+.15f*sinf(a+j),.30f-.22f*abs(j-2)-.3f*(1-g),-1}); t.cap(T,T+d*(.30f-.03f*abs(j-2)),.018f,.011f,j&1?red:bone); } }
  put(m,t,f);
  { static const V HIP[4]={{-.36f,-.26f,.42f},{.36f,-.26f,.42f},{-.31f,-.22f,-.72f},{.31f,-.22f,-.72f}}; const V*off[4]={&p.hR,&p.hL,&p.fR,&p.fL}; int th[4]={blood,plum,night,dusk},sh[4]={dusk,sock,plum,sock};
    for(int k=0;k<4;k++){ bool front=k<2; float ph=a+(front?0:PI*.85f)+(k&1?.45f:0); V h=HIP[k]; h.x*=fx; h.z+=front?ap:-ap; hoofLeg(m,f,h,*off[k]+V{0,g*std::max(0.f,cosf(ph))*.36f,g*sinf(ph)*(front?.55f:.52f)},limp,.43f,.43f,.11f,front,th[k],sh[k],horn,bone); } }
  static const V LOW[7]={{0,-.30f,.92f},{-.46f,-.36f,.74f},{.46f,-.36f,.74f},{-.42f,.24f,.86f},{.42f,.24f,.86f},{-.38f,0,.05f},{.38f,0,.05f}}; Fr hf; float hp=p.lean+pit*.3f+p.headP;      // a head never goes through the ground: it comes to rest on it
  for(int it=0;;it++){ hf=frame(f.at({0,-.05f,.66f+ap}),hp,p.roll,p.twist+p.headY,f.s); hf.o=hf.o+hf.dir({0,-.06f,.33f}); float lo=1; for(const V&c:LOW) lo=std::min(lo,hf.at({c.x*mixf(1,.4f,flat),c.y,c.z}).y); if(lo>=.03f) break; if(it<20&&fabsf(p.roll)<.5f) hp-=.04f; else { hf.o.y+=.03f-lo; break; } }
  m.group(.08f); m.cap(f.at({0,-.02f,.48f+ap}),hf.at({0,.02f,-.10f}),.46f*(1-.6f*flat),.38f*(1-.6f*flat),plum);
  Model h; h.group(.07f); h.ell({0,0,0},{.36f*fx,.34f,.38f},night); h.ell({0,.14f,.18f},{.33f*fx,.17f,.26f},night); h.ell({0,-.05f,.42f},{.24f*fx,.21f,.32f},blood); h.ell({0,-.10f,.70f},{.18f*fx,.16f,.24f},blood); for(int s=-1;s<=1;s+=2) h.ell({s*.25f*fx,-.12f,.10f},{.16f*fx,.22f,.24f},plum);
  h.group(.03f); h.ell({0,-.27f,.40f},{.19f*fx,.10f,.40f},sock); h.group(0); h.ell({0,-.11f,.93f},{.17f*fx,.15f,.05f},nose); for(int s=-1;s<=1;s+=2) h.ell({s*.065f*fx,-.10f,.97f},{.032f,.048f,.02f},hole);
  for(int s=-1;s<=1;s+=2){ for(int i=0;i<3;i++){ V c{0,-.04f-.03f*i,.20f+.21f*i},n=norm(V{s*(.66f-.05f*i),.75f,.0f}),P; if(!onto(h,c+n,n*-1,P)) continue; float L=.115f-.015f*i; V e=norm(V{-s*.85f,-.25f,.50f}),ex=norm(e-n*dot(e,n)),ey=cross(n,ex);
      h.group(0); h.ell(P-n*.012f,{L*1.38f,.068f,.035f},hole,ex,ey,n); h.ell(P+n*.016f,{L,.036f*clampf(p.glow*1.1f,.30f,1.2f),.026f},eye,ex,ey,n); }
    h.group(.02f); h.cap({s*.27f*fx,.24f,-.12f},{s*.52f*fx,.46f,-.30f},.13f,.03f,plum);
    float tx=s*mixf(1,.4f,flat); h.group(0); curve(h,{tx*.17f,-.25f,.58f},{tx*.46f,-.32f,.74f},{tx*.42f,.24f,.82f},.075f,.014f,tusk,6); curve(h,{tx*.19f,-.25f,.32f},{tx*.40f,-.30f,.40f},{tx*.38f,.04f,.46f},.050f,.012f,tusk,5); }
  h.group(0); for(int j=0;j<5;j++){ V P; if(onto(h,{0,1.5f,-.10f+.19f*j},{0,-1,0},P)) h.cap(P+V{-.055f,.010f,0},P+V{.055f,.010f,0},.016f,.016f,bone); }
  put(m,h,hf); shrink(m,1/(BOAR_S*BOAR_S)); }
// The scraps: what falls out of the boar. A lump on four stubs, one eye, two little tusks, and the pins it was pinned with.
static void scrap(Model&m,const Pose&p){
  int plum=m.mat(0x4c2452),night=m.mat(0x1e2238),blood=m.mat(0x6e1e26),dusk=m.mat(0x5e3a66),sock=m.mat(0x15131f),bone=m.mat(0xe6dcc2),stuff=m.mat(0xe4d8c0),hole=m.mat(0x0c0810),eye=m.mat(0xff7a1e,clampf(.30f+.42f*p.glow,0,1),true),
      steel=m.mat(0xc4ccd8,.12f),red=m.mat(0xc8202e),teal=m.mat(0x2f8f8a),tusk=m.mat(0xf4ecd6,.06f),horn=m.mat(0x8c7b74),maw=m.mat(0x8a1622);
  float a=p.ph*2*PI,g=p.open,br=sinf(a)*(1-g),flat=p.wd.x,limp=p.wd.y,burst=p.hair,jaw=p.wd.z*.75f,fy=1-.80f*flat,fw=1+.30f*flat,hop=.07f*g*fabsf(sinf(a));
  Fr f=frame(p.root+V{0,.235f*mixf(1,.22f,flat)+.008f*br+hop,0},p.lean+.16f*g*sinf(a*2),p.roll,p.twist+.14f*g*cosf(a),1+.035f*br);
  Model t; t.group(.05f); t.ell({0,0,-.01f},{.17f*fw,.155f*fy,.21f*fw},plum); t.ell({0,.01f*fy,-.13f*fw},{.155f*fw,.15f*fy,.14f*fw},blood); t.ell({0,0,.13f*fw},{.165f*fw,.15f*fy,.15f*fw},night);
  auto at=[&](float an,float z,V&P,V&n){ n=V{cosf(an),sinf(an),0}; return onto(t,V{0,0,z}+n*1.6f,n*-1,P); };
  { static const float PA[3][5]={{PI-.5f,-.03f,.085f,.075f,3},{.7f,-.10f,.08f,.07f,1},{PI/2+.1f,.13f,.07f,.06f,2}}; int hide[4]={plum,night,blood,dusk}; for(int i=0;i<3;i++){ V P,n; if(!at(PA[i][0],PA[i][1]*fw,P,n)) continue; float d0=PA[i][3]*PA[i][3]*2.2f; t.group(0); t.ell(P-n*d0,{PA[i][2],PA[i][3],d0+.012f},hide[(int)PA[i][4]],{0,0,1},cross(n,{0,0,1}),n); } }
  baste(t,-.26f*fw,.27f*fw,0,6,8,.024f,.0075f,bone);
  if(burst>.02f){ static const float BA[6][2]={{PI/2+.6f,.02f},{PI-.3f,-.12f},{.3f,.05f},{PI/2-.5f,-.15f},{PI+.5f,.10f},{-.4f,-.08f}}; t.group(.03f); for(int i=0;i<6;i++){ float r=.085f*clampf(burst*1.6f-i*.12f,0,1); V Q,q; if(r>.01f&&at(BA[i][0],BA[i][1],Q,q)) t.ell(Q+q*(r*.4f),{r,r*mixf(1,fy,.6f),r},stuff); } }
  { V hg{0,-.050f*fy,.10f*fw},ey=rotX({0,1,0},jaw),ez=rotX({0,0,1},jaw),c=hg+ey*-.030f+ez*.10f; if(jaw>.05f){ t.group(0); t.ell(hg+V{0,-.02f,.09f},{.10f,.02f+.06f*jaw,.09f},maw); } t.group(.01f); t.ell(c,{.118f*fw,.042f,.118f},sock,{1,0,0},ey,ez);      // an underbite
    for(int s=-1;s<=1;s+=2){ V A=c+V{s*.078f,0,0}+ey*.02f+ez*.075f; t.group(0); curve(t,A,A+V{s*.035f,0,0}+ey*.04f+ez*.035f,A+V{s*.028f,0,0}+ey*.125f+ez*.030f,.024f,.007f,tusk,4); } }
  for(int j=-1;j<=1;j++){ float an=j*.58f; V d{sinf(an),0,cosf(an)},c{0,.048f*fy,.11f*fw},P; if(!onto(t,c+d,d*-1,P)) continue; t.group(0); t.ell(P-d*.008f,{.070f,.036f*mixf(1,fy,.5f),.03f},hole,{cosf(an),0,-sinf(an)},{0,1,0},d); t.ell(P+d*.006f,{.058f,(.023f-.005f*abs(j))*mixf(1,fy,.5f),.026f},eye,{cosf(an),0,-sinf(an)},{0,1,0},d); }      // one eye
  t.group(0); for(int s=-1;s<=1;s+=2){ t.cap({s*.135f*fw,.118f*fy,.185f*fw},{s*.02f,.082f*fy,.275f*fw},.020f,.016f,sock); t.cap({s*.10f*fw,.11f*fy,.04f},{s*.185f*fw,.20f*fy,-.02f},.042f,.010f,plum); }
  { int pin[3]={red,stuff,teal}; static const float PZ[3]={.03f,-.08f,-.17f},PX[3]={.03f,-.04f,.02f},PL[3]={.17f,.22f,.15f}; float bk=.30f-.25f*p.cape; t.group(0); for(int i=0;i<3;i++){ V P; if(!onto(t,{PX[i],1,PZ[i]*fw},{0,-1,0},P)) continue; float sd=(i&1?-1:1)*(.30f+.2f*std::max(0.f,p.cape)); V d=p.cape<-.5f?norm(V{i&1?-1.f:1.f,.12f,-.35f*i}):norm(V{sinf(sd),cosf(sd)*cosf(bk),-sinf(bk)}); t.cap(P-d*.03f,P+d*PL[i],.0090f,.0050f,steel); t.ell(P+d*(PL[i]+.012f),{.024f,.024f,.024f},pin[i]); } }
  { V T{0,.03f*fy,-.265f*fw}; t.group(0); for(int j=-1;j<=1;j++){ V d=norm(V{j*.45f+.2f*sinf(a+j),.35f-.2f*abs(j),-1}); t.cap(T,T+d*.10f,.0085f,.006f,j?bone:red); } }
  put(m,t,f);
  { static const V HIP[4]={{-.10f,-.07f,.11f},{.10f,-.07f,.11f},{-.10f,-.07f,-.13f},{.10f,-.07f,-.13f}}; const V*off[4]={&p.hR,&p.hL,&p.fR,&p.fL}; int th[4]={blood,plum,night,dusk};
    for(int k=0;k<4;k++){ float ph=a+(k==0||k==3?0:PI); V h=HIP[k]; h.x*=fw; h.y*=fy; h.z*=fw; hoofLeg(m,f,h,*off[k]+V{0,g*std::max(0.f,cosf(ph))*.08f,g*sinf(ph)*.12f},limp,.075f,.075f,.034f,k<2,th[k],sock,horn,-1); } }
  if(flat>.3f){ m.group(0); for(int i=0;i<5;i++){ float an=i*1.26f+.4f,r=.055f*flat; m.ell(p.root+V{cosf(an)*(.30f+.05f*(i&1)),r*.6f,sinf(an)*(.30f+.05f*(i&1))},{r,r*.7f,r},stuff); } }      // what it was full of
  shrink(m,1/(SCRAP_S*SCRAP_S)); }
// The Half-Sleeper: a child's bear, sewn again and again until it was as big as a barn door, and a second head was sewn on, from another bear. One head sleeps while the other fights.
// Her pose is a hoofed() one (hR hL fR fL are paws; what follows is hers): headP: how far she has sunk into the mud she stands in; hair: the seams; wd.x: how flat she lies; wd.y: how limp;
// nR nL: each neck (x: how high it is held, y: how long it stretches, z: how far it is turned aside); mR mL: each head (x: 0 asleep .. 1 awake, y: the jaw, z: what glows and swells in the throat); tR tL: each head's own pitch, turn and tilt
static const float BEAR_S=1.45f;
struct BearCloth { int umber,moss1,night,wine,sock,bone,stuff,hole,eye,steel,red,teal,fang,pad,belly,nose,maw,leaf,leaf2,petal,petal2,mud,dye; };
static void bearLeg(Model&m,const Fr&f,V hl,V o,float limp,float l1,float l2,float r,bool front,int s,int thigh,int shin,int paw,int pad,const BearCloth&c,bool label,float sway,float claw){
  V hip=f.at(hl),fw=norm(V{f.z.x,0,f.z.z}),sd=norm(V{f.x.x,0,f.x.z}); V fW=V{hip.x,r*1.05f,hip.z}+sd*o.x+fw*o.z+V{0,o.y,0},fB=f.at(hl+V{o.x,-(l1+l2)*.9f+o.y,o.z}); V an=mix(fW,fB,limp); if(o.y>=0) an.y=std::max(an.y,r*1.05f);
  float up=front?clampf((o.y-.25f)/.8f,0,1)*(1-limp):0; V kn=ik(hip,an,l1,l2,front?f.dir({s*(.25f+.9f*up),.1f,-1}):f.dir({s*.35f,.1f,1})); m.group(r*.6f); m.cap(hip,kn,r*2.0f,r*1.30f,thigh); m.cap(kn,an,r*1.28f,r*1.05f,shin);
  V u=norm(an-kn),e1=norm(cross(u,fabsf(u.z)<.8f?V{0,0,1}:V{1,0,0})),e2=cross(u,e1); m.group(0); for(int j=0;j<7;j++){ V d=e1*cosf(j*2*PI/7+.5f)+e2*sinf(j*2*PI/7+.5f),q=kn+u*(r*.30f)+d*(r*1.30f); m.cap(q-u*(r*.42f),q+u*(r*.42f),r*.12f,r*.12f,c.bone); }
  // the paw: flat on the ground, or carried on with the forearm, its palm to the enemy
  V Z=norm(mix(fw,u,up)),y0=norm(mix(V{0,1,0},fw*-1+V{0,.35f,0},up)),Y=norm(y0-Z*dot(y0,Z)),X=cross(Y,Z); V C=an+Z*(r*.45f)-Y*(r*.12f);
  m.group(r*.25f); m.ell(C,{r*1.22f,r*.86f,r*1.35f},paw,X,Y,Z); for(int q=0;q<4;q++){ float t=(q-1.5f)/1.5f; m.ell(C+X*(t*r*.88f)+Z*(r*(1.12f-.18f*t*t))-Y*(r*.22f),{r*.40f,r*.46f,r*.50f},paw,X,Y,Z); }
  m.group(0); for(int q=0;q<4;q++){ float t=(q-1.5f)/1.5f; V A=C+X*(t*r*.92f)+Z*(r*(1.42f-.18f*t*t))-Y*(r*.12f),B=A+(Z*.62f+Y*.22f+X*(t*.14f))*r*claw,E=A+(Z*1.12f-Y*.42f+X*(t*.22f))*r*claw; curve(m,A,B,E,r*.15f,r*.045f,c.fang,4); }
  m.ell(C-Y*(r*.50f)-Z*(r*.10f),{r*.80f,r*.46f,r*.80f},pad,X,Y,Z); for(int q=0;q<4;q++){ float t=(q-1.5f)/1.5f; m.ell(C+X*(t*r*.86f)+Z*(r*(1.10f-.18f*t*t))-Y*(r*.52f),{r*.24f,r*.24f,r*.28f},pad,X,Y,Z); }
  if(pad==c.pad){ m.ell(C-Y*(r*.70f)-Z*(r*.05f)+X*(r*.10f),{r*.42f,r*.32f,r*.34f},c.stuff,X,Y,Z); for(int j=0;j<9;j++){ float t=j*2*PI/9; V d=X*cosf(t)+Z*sinf(t),q=C-Y*(r*.74f)-Z*(r*.10f)+d*(r*.66f); m.cap(q-d*(r*.14f),q+d*(r*.16f)+Y*(r*.06f),r*.065f,r*.065f,c.bone); } }     // the worn one: a child held her by it
  if(label){ V A=mix(kn,an,.42f)+X*(s*r*1.12f); V D=norm(V{0,-1,0}+X*(s*.10f)+Z*(.18f*sway)),Lx=norm(Z-D*dot(Z,D)),Ln=cross(Lx,D); V B=A+D*.07f; m.cap(A-D*.05f,B,.014f,.014f,c.bone); m.box(B+D*.07f,{.085f,.065f,.006f},.006f,c.bone,Lx,D,Ln); for(int k=-1;k<=1;k+=2) m.box(B+D*(.045f+.025f*(k+1)),{k<0?.055f:.035f,.010f,.016f},.003f,k<0?c.red:c.night,Lx,D,Ln); } }
// One of her heads, built looking along +z. s: -1 the one on her right, 1 the one on her left.
static void bearHead(Model&h,int s,V k,float glow,int fur,int fur2,int mask,const BearCloth&c,int throat){
  float up=clampf(k.x,0,1),j=k.y,sw=k.z,bite=clampf(std::max(up,j*2),.02f,1); h.group(.07f); h.ell({0,.03f,-.04f},{.37f,.33f,.33f},fur); h.ell({0,.13f,.13f},{.29f,.14f,.20f},fur); for(int q=-1;q<=1;q+=2) h.ell({q*(.24f+.05f*sw),-.10f,.05f},{.17f+.06f*sw,.21f+.05f*sw,.24f},fur2);
  h.ell({0,-.05f,.34f},{.185f,.135f,.27f},mask);
  h.group(0); h.ell({0,.035f,.585f},{.105f,.075f,.060f},c.nose); for(int q=-1;q<=1;q+=2) h.ell({q*.055f,.022f,.630f},{.026f,.024f,.02f},c.hole);
  // round ears, laid back; one of them has been bitten and darned
  for(int q=-1;q<=1;q+=2){ bool torn=q==s; V e{q*.30f,.30f,-.10f},n=norm(V{q*.35f,.10f,1}),X=norm(cross(V{0,1,0},n)),Y=cross(n,X); float r=torn?.145f:.165f; h.group(.03f); h.ell(e,{r,r,.070f},torn?fur2:fur,X,Y,n); h.group(0); h.ell(e+n*.040f-Y*.015f,{r*.62f,r*.62f,.045f},c.sock,X,Y,n); if(torn) for(int i=0;i<2;i++){ V A=e+X*(q*r*(.70f-.30f*i))+Y*(r*(.45f+.28f*i)); h.cap(A-X*(q*.040f)-Y*.02f+n*.055f,A+X*(q*.040f)+Y*.02f+n*.055f,.012f,.012f,c.bone); } }
  // the jaw
  V hg{0,-.12f,.10f},ey=rotX({0,1,0},j),ez=rotX({0,0,1},j),jc=hg+ey*-.055f+ez*.22f; h.group(0); if(j>.04f){ h.ell(hg+rotX({0,-.01f,.17f},j*.5f),{.125f,.04f+.13f*j,.20f},c.maw,{1,0,0},rotX({0,1,0},j*.5f),rotX({0,0,1},j*.5f)); if(sw>.02f) h.ell(hg+rotX({0,-.005f,.15f},j*.5f),{.122f,.03f+.150f*j,.262f},throat,{1,0,0},rotX({0,1,0},j*.5f),rotX({0,0,1},j*.5f)); }
  h.group(.05f); h.ell(jc,{.150f,.065f,.27f},fur2,{1,0,0},ey,ez); h.ell(hg+ey*-.07f,{.19f,.11f,.18f},fur2,{1,0,0},ey,ez); h.group(0); h.ell(jc+ey*.030f+ez*.03f,{.115f,.050f,.225f},c.maw,{1,0,0},ey,ez);
  for(int q=-1;q<=1;q+=2){ V A{q*.120f,-.115f,.47f}; curve(h,A,A+V{q*.030f,-.08f,.050f}*bite,A+V{q*.012f,-.20f,.030f}*bite,.036f,.008f,c.fang,4); for(int i=0;i<3;i++){ V T{q*.040f,-.150f,.565f}; if(i) T={q*.142f,-.115f,.47f-.095f*i}; h.cap(T,T+V{0,-.075f*bite,0},.024f,.006f,c.fang); }
    if(bite>.4f){ V L=jc+ey*.03f+ez*.215f+V{q*.080f,0,0}; curve(h,L,L+V{q*.030f,0,0}+ey*(.06f*bite)+ez*.03f,L+V{q*.018f,0,0}+ey*(.145f*bite)+ez*.02f,.030f,.007f,c.fang,4); for(int i=0;i<2;i++){ V T=jc+ey*.03f+ez*(.12f-.09f*i)+V{q*.115f,0,0}; h.cap(T,T+ey*(.075f*bite),.020f,.006f,c.fang); } } }
  // somebody lengthened her smile, and somebody else closed it again
  for(int q=-1;q<=1;q+=2){ V pr,Q; for(int i=0;i<=6;i++){ float t=i/6.f; V d=norm(V{q*mixf(.42f,1.0f,t),mixf(-.34f,.02f,t*t),mixf(.80f,.34f,t)}); if(!onto(h,V{0,0,.10f}+d,d*-1,Q)){ pr=V{}; continue; } Q=Q+d*.004f; if(i&&len(pr)>.01f){ h.group(0); h.cap(pr,Q,.024f,.022f,c.hole); if((i&1)&&up>.3f){ V u=norm(Q-pr),o=norm(cross(u,d)),M=mix(pr,Q,.5f)+d*.020f; h.cap(M-o*.055f,M+o*.055f,.0135f,.0135f,c.bone); } } pr=Q; } }
  // the eyes: a slit under a heavy brow, or a lid sewn down
  for(int q=-1;q<=1;q+=2){ V d=up>.3f?norm(V{q*.52f,.30f,.80f}):norm(V{q*.56f,.60f,.66f}),P; if(!onto(h,V{0,.02f,.06f}+d,d*-1,P)) continue; V e=norm(V{-q*.80f,-.40f,.42f}),ex=norm(e-d*dot(e,d)),ey2=cross(d,ex); if(ey2.y<0) ey2=ey2*-1;
    if(up>.3f){ float o=clampf((up-.2f)/.5f,.35f,1)*clampf(glow,.40f,1.25f); h.group(0); h.ell(P-d*.015f,{.150f,.078f,.045f},c.hole,ex,ey2,d); h.ell(P+d*.018f,{.112f,.036f*o,.028f},c.eye,ex,ey2,d); V b0=P+ey2*.075f-ex*.15f+d*.005f,b1=P+ey2*.050f+ex*.15f+d*.030f; h.group(.02f); h.cap(b0,b1,.052f,.044f,fur); }
    else { V fx=norm(V{-q*.80f,0,.42f}),gx=norm(fx-d*dot(fx,d)),gy=cross(d,gx); if(gy.y<0) gy=gy*-1; h.group(0); h.ell(P-d*.03f,{.150f,.120f,.080f},s<0?c.umber:c.moss1,gx,gy,d); V A=P-gx*.15f+gy*.015f+d*.022f,B=P+gx*.15f+gy*.015f+d*.022f; curve(h,A,P-gy*.12f+d*.078f,B,.027f,.027f,c.hole,6); for(int i=-1;i<=1;i++){ V Q=P+gx*(i*.082f)-gy*(.050f-.030f*i*i)+d*(.082f-.020f*i*i); h.cap(Q+gy*.044f-d*.006f,Q-gy*.044f-d*.006f,.0100f,.0100f,c.bone); } } }
  h.group(0); for(int i=0;i<4;i++){ V P; if(onto(h,{0,1.5f,-.18f+.14f*i},{0,-1,0},P)) h.cap(P+V{-.055f,.008f,0},P+V{.055f,.008f,0},.016f,.016f,c.bone); } }
static void bear(Model&m,const Pose&p){
  BearCloth c; c.umber=m.mat(0x54302e); c.moss1=m.mat(0x1f4440); c.night=m.mat(0x1e2238); c.wine=m.mat(0x5c1c30); c.sock=m.mat(0x17131f); c.bone=m.mat(0xe6dcc2); c.stuff=m.mat(0xe4d8c0); c.hole=m.mat(0x0c0810); c.eye=m.mat(0xff7a1e,clampf(.30f+.42f*p.glow,0,1),true); c.steel=m.mat(0xc4ccd8,.12f); c.red=m.mat(0xc8202e); c.teal=m.mat(0x2f8f8a);
  c.fang=m.mat(0xf4ecd6,.06f); c.pad=m.mat(0xb07a78); c.belly=m.mat(0xa07a64); c.nose=m.mat(0x1c1218); c.maw=m.mat(0x7a1420); int thR=m.mat(0xff6a2a,clampf(p.mR.z*1.1f,0,1)),thL=m.mat(0xff6a2a,clampf(p.mL.z*1.1f,0,1)); c.leaf=m.mat(0x3a4f2c); c.leaf2=m.mat(0x22382a); c.petal=m.mat(0x74183c); c.petal2=m.mat(0x3c2660); c.mud=m.mat(0x3e3028); c.dye=m.mat(0x1b3e4c); int dusk=m.mat(0x46304e),soot=m.mat(0x38201f),worn=m.mat(0x7c5a48),worn2=m.mat(0x5e5048),pine=m.mat(0x142c2c);
  float a=p.ph*2*PI,g=p.open,br=sinf(a)*(1-g),flat=p.wd.x,limp=p.wd.y,burst=p.hair,sink=p.headP,sw=std::max(p.mR.z,p.mL.z),fx=1+.12f*flat,fy=1-.28f*flat,bob=.035f*g*sinf(a*2),sway=.05f*g*sinf(a);
  Fr f=frame(p.root+V{sway,.99f+.012f*br+bob,-.18f},p.lean+.02f*g*cosf(a*2),p.roll+.05f*g*sinf(a),p.twist+.05f*g*cosf(a),1+.018f*br);
  Model t; t.group(.12f); t.ell({0,-.03f*fy,-.12f},{.62f*fx,.54f*fy,.74f},c.umber); t.ell({0,.03f*fy,.38f},{(.63f+.05f*sw)*fx,(.56f+.07f*sw)*fy,.46f+.05f*sw},c.night); t.ell({0,.34f*fy,.24f},{.38f*fx,.30f*fy,.44f},c.moss1); t.ell({0,.0f,-.62f},{.60f*fx,.57f*fy,.50f},c.moss1);
  auto at=[&](float an,float z,V&P,V&n){ n=V{cosf(an),sinf(an),0}; return onto(t,V{0,0,z}+n*1.8f,n*-1,P); };
  { static const float PA[9][5]={{PI-.75f,-.30f,.27f,.21f,3},{PI+.30f,.36f,.21f,.20f,1},{PI-.35f,-.80f,.20f,.20f,0},{PI-.45f,.46f,.19f,.17f,4},{.55f,-.25f,.28f,.22f,4},{-.10f,.40f,.23f,.20f,3},{.45f,-.78f,.20f,.20f,2},{1.05f,-.62f,.17f,.17f,3},{PI/2+.35f,-.88f,.17f,.15f,0}}; int hide[5]={c.umber,c.moss1,c.night,c.wine,dusk};
    for(int i=0;i<9;i++){ V P,n; if(!at(PA[i][0],PA[i][1],P,n)) continue; float d0=PA[i][3]*PA[i][3]*.75f; t.group(0); t.ell(P-n*d0,{PA[i][2],PA[i][3],d0+.035f},hide[(int)PA[i][4]],{0,0,1},cross(n,{0,0,1}),n); } }
  baste(t,-.98f,.80f,0,7,8,.052f,.0155f,c.bone);
  { V P; if(onto(t,{0,-2,-.10f},{0,1,0},P)){ t.group(0); t.ell(P+V{0,.17f,0},{.42f,.21f,.50f},c.belly); for(int i=0;i<20;i++){ float an=i*2*PI/20,cx=cosf(an),cz=sinf(an); V A,B; if(onto(t,{cx*.33f,-2,-.10f+cz*.41f},{0,1,0},A)&&onto(t,{cx*.45f,-2,-.10f+cz*.54f},{0,1,0},B)) t.cap(A-V{0,.012f,0},B-V{0,.012f,0},.018f,.018f,c.red); }      // the belly of the toy
      static const float SX[4]={-.10f,.02f,.13f,.05f}; for(int i=0;i<4;i++){ V A; if(onto(t,{SX[i],-2,-.28f+.11f*i},{0,1,0},A)) t.cap(A+V{-.05f,-.008f,.02f},A+V{.05f,-.008f,-.02f},.015f,.015f,c.sock); } } }
  { float an=PI+.02f; static const float GZ[3]={-.60f,-.42f,-.24f},GH[3]={.12f,.19f,.12f}; t.group(0); for(int i=0;i<3;i++){ V P,n; if(at(an+.10f*i,GZ[i],P,n)) t.ell(P-n*.03f,{.14f,GH[i],.08f},c.hole,{0,0,1},cross(n,{0,0,1}),n); }      // where the garden has taken root
    static const float SZ[6]={-.56f,-.40f,-.50f,-.27f,-.36f,-.44f},SR[6]={.085f,.115f,.10f,.075f,.085f,.07f},SA[6]={.14f,.26f,.46f,.34f,.52f,.72f}; t.group(.012f); for(int i=0;i<6;i++){ V Q,q; if(at(an+SA[i],SZ[i],Q,q)){ float r=SR[i]*(1+.4f*burst); t.ell(Q+q*(r*.55f),{r,r*.9f,r},c.stuff); } }
    t.group(0); for(int i=0;i<7;i++){ V Q,q; if(at(an-.22f+.04f*(i&1),-.70f+.09f*i,Q,q)) curve(t,Q,Q+q*.10f+V{0,.03f,0},Q+q*.13f+V{0,-.12f-.05f*(i&1),0},.030f,.010f,i&1?c.leaf:c.leaf2,3); } }
  for(int i=0;i<2;i++){ static const float RP[2][5]={{-.24f,.14f,.22f,.18f,0},{.20f,-.14f,.23f,.20f,1}}; V P; V d=norm(V{RP[i][0]*1.4f,RP[i][1]*1.4f,-1}); if(!onto(t,V{0,0,-.62f}+d*1.6f,d*-1,P)) continue; V X=norm(cross({0,1,0},d)),Y=cross(d,X); float R=RP[i][2]; t.group(0); t.ell(P-d*(R*R*.8f),{R,RP[i][3],R*R*.8f+.035f},i?c.night:c.wine,X,Y,d);      // what she sat on for years
    for(int j=0;j<7;j++){ float an=j*2*PI/7; V o=X*(cosf(an)*R)+Y*(sinf(an)*RP[i][3]),A,B; if(onto(t,P+o*.80f+d,d*-1,A)&&onto(t,P+o*1.22f+d,d*-1,B)) t.cap(A+d*.008f,B+d*.008f,.016f,.016f,c.bone); } }
  if(burst>.02f){ static const float BA[7][2]={{PI/2+.6f,.05f},{PI-.7f,-.45f},{PI+.6f,.10f},{PI-.2f,.55f},{.5f,-.2f},{PI/2-.4f,-.45f},{.2f,.4f}}; t.group(.06f); for(int i=0;i<7;i++){ float r=.15f*clampf(burst*1.6f-i*.1f,0,1); V Q,q; if(r>.02f&&at(BA[i][0],BA[i][1],Q,q)) t.ell(Q+q*(r*.3f),{r,r,r},c.stuff); } }
  { static const float MO[11][3]={{-.02f,.46f,.13f},{.14f,.32f,.11f},{-.16f,.26f,.14f},{.04f,.10f,.15f},{.26f,.02f,.10f},{-.04f,-.24f,.13f},{-.26f,-.36f,.12f},{.18f,-.44f,.14f},{-.02f,-.60f,.13f},{-.42f,.02f,.09f},{.44f,-.20f,.10f}}; Model bare=t;      // moss, blade of thread by blade of thread
    t.group(.05f); for(int i=0;i<11;i++){ V P; if(onto(bare,{MO[i][0],2.6f,MO[i][1]},{0,-1,0},P)) t.ell(P,{MO[i][2]*1.15f,MO[i][2]*.50f,MO[i][2]*1.1f},i%3?c.leaf:c.leaf2); }
    t.group(0); for(int i=0;i<34;i++){ float x=.42f*sinf(i*2.4f)*(.4f+.6f*fabsf(sinf(i*1.3f))),z=mixf(.62f,-.86f,i/33.f); V P; if(!onto(bare,{x,2.6f,z},{0,-1,0},P)) continue; V d=norm(V{x*1.1f+.25f*sinf(i*5.1f),1,-.35f+.3f*sinf(i*3.7f)}); float L=.15f+.07f*sinf(i*7.7f); t.cap(P,P+d*L,.022f,.008f,i&1?c.leaf:c.leaf2); }
    for(int i=0;i<8;i++){ float sd=i&1?1:-1,z=.30f-.17f*i; V P,n; if(!at(PI/2-sd*1.05f,z,P,n)) continue; V T=P+n*.02f; curve(t,T,T+V{sd*.12f,-.10f,0},T+V{sd*(.10f+.02f*sinf(a+i)),-.30f-.05f*sinf(i*3.f),.02f},.030f,.012f,i%3?c.leaf2:c.leaf,4); }
    static const float FL[5][4]={{.04f,.34f,.38f,0},{-.26f,.10f,.30f,1},{.24f,-.14f,.34f,0},{-.12f,-.40f,.36f,0},{.10f,-.66f,.28f,1}}; for(int i=0;i<5;i++){ V P; if(!onto(bare,{FL[i][0],2.6f,FL[i][1]},{0,-1,0},P)) continue; V n=norm(V{FL[i][0]*1.2f+.05f*sinf(a+i),.75f,.55f*(i&1?-1:1)}),T=P+V{FL[i][0]*.35f+.02f*sinf(a+i),FL[i][2]*(1-.3f*flat),0},X=norm(cross(V{0,0,1},n)),Y=cross(n,X); curve(t,P,mix(P,T,.6f)+V{-.03f,0,0},T,.014f,.012f,c.leaf2,3);
      for(int q=0;q<5;q++){ float an=q*2*PI/5+i; V d=X*cosf(an)+Y*sinf(an); t.ell(T+d*.070f+n*.012f,{.060f,.042f,.018f},FL[i][3]>.5f?c.petal2:c.petal,norm(d+n*.25f),cross(n,d),n); } t.ell(T+n*.025f,{.032f,.032f,.026f},c.sock,X,Y,n); }
    int pin[3]={c.red,c.stuff,c.teal}; static const float PN[4][2]={{.30f,.30f},{-.32f,-.10f},{.30f,-.34f},{-.06f,-.80f}}; for(int i=0;i<4;i++){ V P; if(!onto(bare,{PN[i][0],2.6f,PN[i][1]},{0,-1,0},P)) continue; V d=norm(V{PN[i][0]*1.4f,1,-.5f}); float L=.34f+.05f*sinf(i*4.f); t.cap(P-d*.05f,P+d*L,.015f,.007f,c.steel); t.ell(P+d*(L+.02f),{.040f,.040f,.040f},pin[i%3]); } }
  { V T{0,.10f*fy,-1.10f}; t.group(.03f); t.ell(T,{.17f,.17f,.15f},c.umber); }
  put(m,t,f);
  { static const V HIP[4]={{-.44f,-.20f,.36f},{.44f,-.20f,.36f},{-.38f,-.18f,-.58f},{.38f,-.18f,-.58f}}; const V*off[4]={&p.hR,&p.hL,&p.fR,&p.fL}; int th[4]={c.wine,c.umber,c.umber,c.night},sh[4]={c.umber,c.moss1,c.night,c.wine};
    for(int k=0;k<4;k++){ bool front=k<2; float ph=a+(k==0?0:k==1?PI:k==2?PI*1.5f:PI*.5f); V h=HIP[k]; h.x*=fx; h.y*=fy; bearLeg(m,f,h,*off[k]+V{0,g*std::max(0.f,cosf(ph))*.20f,g*sinf(ph)*.30f},limp,front?.46f:.42f,front?.44f:.40f,front?.160f:.150f,front,k&1?1:-1,th[k],sh[k],c.dye,k==1?c.pad:c.sock,c,k==0,sinf(a),(front?1.f:.6f)*(1-.65f*flat));
      if(front&&sink>.02f){ V hp=f.at(h),fw=norm(V{f.z.x,0,f.z.z}),sd=norm(V{f.x.x,0,f.x.z}),q=V{hp.x,0,hp.z}+sd*off[k]->x+fw*(off[k]->z+.15f); m.group(.06f); m.ell(q,{.36f*sink,.13f*sink,.42f*sink},c.mud); for(int i=0;i<7;i++){ float an=i*.9f+k; m.ell(q+V{cosf(an)*.29f*sink,.03f,sinf(an)*.36f*sink},{.10f,.07f+.03f*(i&1),.10f},c.mud); } } } }
  for(int s=-1;s<=1;s+=2){ const V&n=s<0?p.nR:p.nL,&k=s<0?p.mR:p.mL,&q=s<0?p.tR:p.tL; int fur=s<0?c.umber:c.moss1,fur2=s<0?soot:pine,mask=s<0?worn:worn2; float az=p.twist+s*.42f+n.z,el=n.x; V d{sinf(az)*cosf(el),sinf(el),cosf(az)*cosf(el)},A=f.at({s*.29f*fx,.12f*fy,.50f}),H=A+d*(.60f+n.y);
    float hp=q.x; Fr hf; for(int it=0;;it++){ hf=frame(H,hp,q.z,p.twist+s*.14f+q.y,.96f); float lo=1; static const V LOW[5]={{0,-.26f,.45f},{-.26f,-.28f,.05f},{.26f,-.28f,.05f},{0,-.02f,.62f},{0,-.30f,-.1f}}; for(const V&l:LOW) lo=std::min(lo,hf.at(l).y); if(lo>=.02f||it>40) break; H.y+=.03f; }
    V N=hf.at({0,-.02f,-.10f}); m.group(.10f); float r0=.37f,r1=.29f+.09f*k.z; m.cap(A,mix(A,N,.55f),r0,(r0+r1)*.5f+.06f*k.z,fur); m.cap(mix(A,N,.55f),N,(r0+r1)*.5f+.06f*k.z,r1,fur);
    V u=norm(N-A),e1=norm(cross(u,{0,1,0})),e2=cross(e1,u); m.group(0); for(int j=0;j<14;j++){ float an=j*2*PI/14; V o=e1*cosf(an)+e2*sinf(an),C=A+u*.20f+o*(r0*.965f+.02f); m.cap(C-u*.060f+(j&1?e1:e2)*.02f,C+u*.060f,.019f,.019f,c.bone); }      // both heads were sewn on
    Model h; bearHead(h,s,k,p.glow,fur,fur2,mask,c,s<0?thR:thL); put(m,h,hf); }
  shrink(m,1/(BEAR_S*BEAR_S)); }
struct Style { V restR{-.24f,.66f,.10f},restL{.24f,.68f,.06f}; V wd{-.15f,-.55f,.55f}; float hipDrop=0,stride=.30f,cape=.25f,hair=.2f,scale=1; float hs=1; };
static Pose rest(const Style&s){ Pose p; p.hR=s.restR;p.hL=s.restL;p.wd=s.wd;p.cape=s.cape;p.hair=s.hair; p.fR={-.10f,0,-.04f};p.fL={.10f,0,.05f}; return p; }
static Clip idle(const Style&s,int n){ Clip c{"idle",{}}; for(int i=0;i<n;i++){ float t=i/(float)n; Pose p=rest(s); float w=sinf(t*2*PI); p.root.y=-.012f+.010f*w; p.hR.y+=.012f*w; p.hL.y+=.012f*w; p.ph=t; p.cape+=.06f*sinf(t*2*PI+1); c.f.push_back(p);} return c; }
static Clip run(const Style&s,int n,float lean,float capeB,bool carry){ Clip c{"run",{}}; for(int i=0;i<n;i++){ float t=i/(float)n,a=t*2*PI; Pose p=rest(s); float k=s.stride;
    p.fR={-.07f,std::max(0.f,-sinf(a))*.24f*s.hs,k*cosf(a)}; p.fL={.07f,std::max(0.f,sinf(a))*.24f*s.hs,-k*cosf(a)};
    p.root.y=-.035f+.035f*fabsf(sinf(a)); p.lean=lean; p.twist=.22f*cosf(a);
    V hf=s.restL; p.hL={hf.x+.02f,hf.y+.10f+.05f*fabsf(cosf(a)),.22f*cosf(a)+.06f}; if(carry) p.hR=s.restR+V{0,.04f+.02f*sinf(a*2),-.08f*cosf(a)}; else p.hR={-hf.x-.02f,hf.y+.10f+.05f*fabsf(cosf(a)),-.22f*cosf(a)+.06f};
    p.cape=capeB; p.hair=capeB*.95f; p.ph=t; c.f.push_back(p);} return c; }
// How people walk, in the other world: one foot always on the ground, the leg that carries is straight, the arms hang and swing. `hold`: hands stay where they are (a telephone, two handles).
static Clip walk(const Style&s,const char*name,int n,float arm,bool holdR,bool holdL){ Clip c{name,{}}; for(int i=0;i<n;i++){ float t=i/(float)n; Pose p=rest(s); float k=s.stride;
    auto foot=[&](float u){ u-=floorf(u); if(u<.5f) return V{0,0,k*(1-4*u)}; float q=(u-.5f)*2; return V{0,.085f*sinf(PI*q)*(1.15f-.3f*q),k*(-1+2*(q*q*(3-2*q)))}; };   // half of the time it carries, half of the time it goes forward
    V r=foot(t),l=foot(t+.5f); p.fR=V{-.075f,0,0}+r; p.fL=V{.075f,0,0}+l; float a=(t+.0f)*2*PI; p.root.y=-.022f-.016f*cosf(2*a); p.root.x=.012f*sinf(a); p.lean=.035f; p.twist=.10f*cosf(a); p.roll=.0f;
    if(!holdR){ p.hR.z=s.restR.z-arm*cosf(a); p.hR.y=s.restR.y+.04f*fabsf(cosf(a)); } if(!holdL){ p.hL.z=s.restL.z+arm*cosf(a); p.hL.y=s.restL.y+.04f*fabsf(cosf(a)); } p.ph=t; p.hair=s.hair+.04f*sinf(2*a); c.f.push_back(p);} return c; }
// The hips as high as the legs allow: nobody stands with bent knees.
static Clip tall(Clip c,float hip,float leg){ const float L=2*leg*.996f; for(Pose&p:c.f){ auto need=[&](V f,float x){ float dx=f.x-x; return f.y+.09f+sqrtf(std::max(.01f,L*L-f.z*f.z-dx*dx))-hip; }; float y=std::min(need(p.fR,-.075f),need(p.fL,.075f)); p.hR.y+=.0f; p.root.y=y; } return c; }
static Clip keys(const char*n,vector<Pose> k,vector<int> cnt){ Clip c{n,{}}; for(size_t i=0;i<k.size();i++){ int m=i<cnt.size()?cnt[i]:1; for(int j=0;j<m;j++){ float t=j/(float)m; c.f.push_back(i+1<k.size()&&j>0?lerp(k[i],k[i+1],t):k[i]); c.f.back().ph=(float)c.f.size()*.21f; } } return c; }

struct Actor { string name; Dress dress; vector<Clip> clips; float scale=1; };

static vector<Actor> cast(){
  vector<Actor> out; Actor empty;
  { Style s; s.wd={-.35f,-.62f,-.35f}; s.restR={-.25f,.64f,.02f}; s.cape=.22f; s.hair=.16f; Pose r=rest(s);
    Pose a1=r; a1.twist=-.75f;a1.lean=.06f;a1.hR={-.30f,.98f,-.16f};a1.hL={.10f,.86f,.26f};a1.wd={-.8f,.35f,-.6f};a1.fR={-.12f,0,-.18f};a1.fL={.10f,0,.22f};a1.cape=.35f;
    Pose a2=a1; a2.twist=.25f;a2.lean=.22f;a2.hR={-.10f,.86f,.46f};a2.hL={.28f,.72f,-.08f};a2.wd={-.35f,.05f,1};a2.fL={.10f,0,.32f};a2.cape=.8f;a2.hair=.7f;a2.root.z=.06f;
    Pose a3=a2; a3.twist=.85f;a3.hR={.30f,.80f,.30f};a3.wd={1,-.08f,.25f};a3.hL={.24f,.70f,-.22f};a3.cape=1.0f;a3.hair=.9f;
    Pose a4=a3; a4.twist=.65f;a4.lean=.12f;a4.hR={.26f,.72f,.26f};a4.wd={.9f,-.35f,-.05f};a4.cape=.5f;a4.hair=.4f;
    Pose b1=a3; b1.twist=.95f;b1.lean=.05f;b1.hR={.26f,1.02f,.10f};b1.wd={.7f,.5f,-.5f};b1.fR={-.10f,0,.14f};b1.fL={.12f,0,-.14f};
    Pose b2=b1; b2.twist=.0f;b2.lean=.25f;b2.hR={-.02f,.84f,.48f};b2.wd={.2f,.0f,1};b2.fR={-.10f,0,.32f};b2.root.z=.06f;b2.cape=.8f;b2.hair=.7f;
    Pose b3=b2; b3.twist=-.75f;b3.hR={-.44f,.80f,.18f};b3.wd={-1,.0f,.1f};b3.hL={.26f,.76f,.12f};b3.cape=1.0f;b3.hair=.95f;
    Pose b4=b3; b4.twist=-.4f;b4.lean=.1f;b4.hR={-.38f,.70f,.06f};b4.wd={-.8f,-.45f,-.2f};b4.cape=.45f;b4.hair=.4f;
    Pose d=r; d.lean=.75f;d.root={0,-.20f,0};d.hR={-.30f,.62f,-.34f};d.hL={.24f,.60f,-.28f};d.wd={-.25f,.15f,-1};d.fR={-.08f,.05f,-.42f};d.fL={.09f,0,.26f};d.cape=1.55f;d.hair=1.5f;d.headP=-.35f; Pose d2=d; d2.fR={-.08f,0,.22f};d2.fL={.09f,.10f,-.40f};
    Pose h=r; h.lean=-.35f;h.root={0,-.05f,-.04f};h.hR={-.42f,.86f,.10f};h.hL={.40f,.92f,.14f};h.headP=-.3f;h.wd={-.7f,.5f,.2f};h.cape=.0f;h.hair=-.1f;h.fL={.12f,.06f,.16f}; Pose h2=h; h2.lean=-.2f;
    Pose k=r; k.root={0,-.36f,0};k.lean=.35f;k.headP=.45f;k.fR={-.12f,.0f,-.36f};k.fL={.12f,0,.18f};k.hR={-.22f,.46f,.34f};k.hL={.14f,.40f,.28f};k.wd={.12f,-.95f,.15f};k.cape=.3f; Pose k2=k; k2.root.y=-.42f;k2.lean=.5f;k2.headP=.6f;
    Pose st=r; st.hR={-.16f,.86f,.24f};st.wd={.05f,1,.10f};st.hL={.10f,.80f,.24f}; // blade held upright before the face
    Pose fly=h; fly.root={0,.02f,-.10f};fly.lean=-.95f;fly.headP=-.10f;fly.fR={-.12f,.42f,.52f};fly.fL={.12f,.30f,.60f};fly.hR={-.46f,1.00f,.16f};fly.hL={.44f,1.02f,.22f};fly.wd={-.7f,.6f,.3f};fly.cape=-.2f;fly.hair=-.5f;                      // off her feet, backwards
    Pose lie=fly; lie.root={0,-.60f,-.10f};lie.lean=-1.42f;lie.headP=.12f;lie.fR={-.13f,.05f,.62f};lie.fL={.14f,.22f,.44f};lie.hR={-.52f,.70f,-.34f};lie.hL={.50f,.69f,-.22f};lie.wd={-1,.05f,-.2f};lie.cape=0;lie.hair=0;                                     // on her back
    Pose sit=lie; sit.root={0,-.60f,-.06f};sit.lean=-.45f;sit.headP=.30f;sit.fR={-.13f,.03f,.50f};sit.fL={.13f,.03f,.36f};sit.hR={-.34f,.68f,-.32f};sit.hL={.30f,.68f,-.30f};sit.wd={-.8f,-.05f,.5f};sit.cape=.1f;sit.hair=.1f; Pose up=k; up.root.y=-.30f;up.lean=.45f;
    Clip fall=keys("fall",{fly,lie,sit,up},{1,1,1,1});
    out.push_back({"clare",clare,{idle(s,6),run(s,8,.24f,.85f,true),keys("slash",{a1,a2,a3,a4},{1,2,1,1}),keys("slash2",{b1,b2,b3,b4},{1,2,1,1}),keys("dash",{d,d2},{1,1}),keys("hurt",{h,h2},{1,1}),keys("kneel",{lerp(r,k,.5f),k,k2},{1,1,1}),keys("vow",{lerp(r,st,.6f),st},{1,1}),fall}});
    { Pose dn=d,dm=d2; dn.hR={-.30f,.66f,-.30f}; dm.hR={-.32f,.70f,-.10f}; empty={"bare",bare,{idle(s,6),run(s,8,.24f,.85f,true),keys("dash",{dn,dm},{1,1})}}; }
    out.push_back({"shadow",shadow,{idle(s,6),run(s,8,.2f,.6f,true),keys("slash",{a1,a2,a3,a4},{1,2,1,1}),keys("vow",{lerp(r,st,.6f),st},{1,1})}}); }
  auto soldier=[&](const char*n,Dress dr,Style s,vector<Pose> wu,vector<Pose> hit,float sc,float stride){ s.stride=stride; Pose r=rest(s); Pose h=r;h.lean=-.4f;h.headP=-.3f;h.hR=h.hR+V{-.12f,.12f,0};h.hL=h.hL+V{.14f,.16f,0};h.glow=.45f;h.root.z=-.05f;
    Pose f1=r;f1.root={0,-.38f,-.02f};f1.lean=.3f;f1.headP=.5f;f1.fR={-.12f,0,-.36f};f1.fL={.12f,0,.14f};f1.glow=.7f;f1.hR={-.24f,.36f,.18f};f1.hL={.24f,.36f,.18f}; Pose f2=f1;f2.root.y=-.60f;f2.lean=1.15f;f2.glow=.25f;f2.hR={-.26f,.10f,.42f};f2.hL={.26f,.08f,.40f};f2.fL={.12f,0,-.30f}; Pose f3=f2;f3.root.y=-.66f;f3.lean=1.42f;f3.glow=0;
    vector<int> cw(wu.size(),1); if(wu.size()==2) cw={3,1}; vector<Pose> rec{hit.back(),r};
    out.push_back({n,dr,{idle(s,4),run(s,8,.16f,.5f,true),keys("windup",wu,cw),keys("strike",hit,{1,1,1}),keys("recover",{hit.back(),r},{3}),keys("hurt",{h},{1}),keys("die",{h,f1,f2,f3},{1,1,1,1})},sc}); };
  { Style s; s.restR={-.28f,.64f,.12f};s.wd={-.1f,.35f,.8f}; Pose r=rest(s); Pose w=r;w.twist=-.7f;w.lean=-.05f;w.hR={-.34f,1.22f,-.14f};w.hL={.18f,.90f,.30f};w.wd={-.2f,.8f,-.6f};w.fL={.1f,0,.24f};w.fR={-.12f,0,-.2f}; Pose a=r;a.twist=.3f;a.lean=.42f;a.hR={-.04f,.72f,.50f};a.wd={.1f,-.25f,1};a.hL={.32f,.72f,-.2f};a.fL={.1f,0,.40f};a.fR={-.12f,0,-.3f}; Pose a2=a;a2.twist=.7f;a2.hR={.12f,.54f,.44f};a2.wd={.4f,-.6f,.7f}; soldier("guard",guard,s,{lerp(r,w,.5f),w},{a,a2},1,.28f); }
  { Style s; s.restR={-.25f,.72f,.06f};s.restL={.12f,.80f,.26f};s.wd={.15f,.25f,1}; Pose r=rest(s); Pose w=r;w.twist=-.9f;w.lean=.10f;w.hR={-.30f,.86f,-.34f};w.hL={.10f,.88f,.18f};w.wd={.12f,.02f,1};w.fL={.1f,0,.30f};w.fR={-.12f,0,-.3f};w.root.y=-.08f; Pose a=r;a.twist=.35f;a.lean=.5f;a.hR={-.06f,.80f,.50f};a.hL={.10f,.76f,.40f};a.wd={.02f,-.05f,1};a.fL={.1f,0,.46f};a.fR={-.12f,.02f,-.42f};a.root.y=-.10f; soldier("lancer",lancer,s,{lerp(r,w,.5f),w},{a,a},1,.34f); }
  { Style s; s.restR={-.22f,.70f,.10f};s.restL={.26f,.74f,.20f};s.wd={0,0,1}; Pose r=rest(s); Pose w=r;w.twist=-1.05f;w.hL={.04f,.98f,.50f};w.hR={-.10f,1.0f,-.10f};w.open=1;w.fL={.08f,0,.2f};w.fR={-.1f,0,-.2f}; Pose a=w;a.open=0;a.hR={-.24f,1.02f,-.22f}; Pose a2=a;a2.hL={.10f,.90f,.44f}; soldier("archer",archer,s,{lerp(r,w,.5f),w},{a,a2},1,.26f); }
  { Style s; s.restR={-.36f,.66f,.12f};s.restL={.36f,.66f,.08f};s.wd={-.1f,.5f,.6f}; Pose r=rest(s); Pose w=r;w.lean=-.25f;w.hR={-.16f,1.45f,-.10f};w.hL={.14f,1.40f,-.05f};w.wd={0,.55f,-.8f};w.fL={.16f,0,.2f};w.fR={-.18f,0,-.12f}; Pose a=r;a.lean=.65f;a.hR={-.08f,.50f,.52f};a.hL={.10f,.52f,.48f};a.wd={0,-.55f,.8f};a.fL={.16f,0,.34f};a.fR={-.18f,0,-.24f};a.root.y=-.12f; soldier("brute",brute,s,{lerp(r,w,.5f),w},{a,a},1.22f,.24f); }
  { Style s; s.restR={-.12f,.92f,.24f};s.restL={.12f,.96f,.24f};s.cape=0; Pose r=rest(s); soldier("hiri",hiri,s,{r},{r},1.08f,.26f);
    { vector<Clip>&c=out.back().clips; vector<Clip> keep; for(Clip&q:c) if(q.name!="windup"&&q.name!="strike"&&q.name!="recover"&&q.name!="die") keep.push_back(q); c=keep; }   // she never strikes: she waves. One arm for each servant (Director::conducts), and it comes down when his fist does
    auto mirror=[](Pose q){ std::swap(q.hR,q.hL); q.hR.x*=-1; q.hL.x*=-1; std::swap(q.fR,q.fL); q.fR.x*=-1; q.fL.x*=-1; q.twist*=-1; q.roll*=-1; q.headY*=-1; return q; };
    Pose g0=r;g0.twist=-.55f;g0.lean=.12f;g0.hR={-.46f,.72f,-.16f};g0.hL={.16f,1.04f,.36f};g0.fR={-.13f,0,-.14f};g0.fL={.11f,0,.16f}; Pose g1=g0;g1.twist=-.45f;g1.lean=-.06f;g1.hR={-.66f,1.24f,.0f};g1.hL={.30f,.98f,.30f};
    Pose g2=g1;g2.twist=-.30f;g2.lean=-.22f;g2.headP=-.25f;g2.hR={-.26f,1.72f,-.12f};g2.hL={.54f,.84f,.16f}; Pose g3=g2;g3.twist=.30f;g3.lean=.16f;g3.headP=.0f;g3.hR={-.14f,1.40f,.48f};g3.hL={.56f,.94f,-.10f};
    Pose g4=g3;g4.twist=.60f;g4.lean=.46f;g4.headP=.10f;g4.root.y=-.09f;g4.hR={.0f,.56f,.60f};g4.hL={.50f,1.10f,-.30f};g4.fL={.12f,0,.26f};g4.fR={-.13f,0,-.26f}; Pose g5=lerp(g4,r,.55f);
    out.back().clips.push_back(keys("armr",{g0,g1,g2,g3,g4,g5},{1,1,1,1,1,1})); out.back().clips.push_back(keys("arml",{mirror(g0),mirror(g1),mirror(g2),mirror(g3),mirror(g4),mirror(g5)},{1,1,1,1,1,1}));
    Pose co=r;co.root.y=-.30f;co.lean=.4f;co.headP=-.35f;co.hR={-.14f,.86f,.34f};co.hL={.16f,.88f,.34f};co.fR={-.12f,0,-.3f};co.fL={.12f,0,.2f}; out.back().clips.push_back(keys("cower",{co,lerp(co,r,.1f)},{1,1})); Pose pr=r;pr.hR={-.025f,1.10f,.27f};pr.hL={.025f,1.10f,.27f};pr.headP=.12f; Pose wi=r;wi.hR={-.56f,1.34f,.06f};wi.hL={.56f,1.34f,.06f};wi.lean=-.14f;wi.headP=-.22f; out.back().clips.push_back(keys("cast",{pr,wi},{1,1})); }
  { Style s; s.restR={-.25f,.62f,.10f};s.restL={.25f,.64f,.08f};s.wd={1,0,.25f};s.cape=.15f;s.hair=0;s.stride=.30f; Pose r=rest(s); r.open=.25f; Pose w=r;w.twist=-.5f;w.lean=-.12f;w.hR={-.30f,1.34f,-.02f};w.hL={.30f,.96f,.34f};w.wd={0,-.25f,1};w.open=1;w.hair=.6f;w.fL={.1f,0,.24f};w.fR={-.12f,0,-.22f};
    Pose a=r;a.twist=.4f;a.lean=.62f;a.root.y=-.14f;a.hR={-.06f,.50f,.66f};a.hL={.26f,.66f,.10f};a.wd={0,-1,.2f};a.open=1;a.fL={.1f,0,.36f};a.fR={-.12f,0,-.36f};a.cape=1.0f;
    Pose loom=r;loom.lean=.05f;loom.headP=.20f;loom.hR={-.46f,1.32f,.16f};loom.hL={.46f,1.32f,.16f};loom.wd={0,-.15f,1};loom.open=1;loom.hair=.8f; Pose loom2=loom;loom2.root.y=-.015f;loom2.hR.y-=.02f;loom2.hL.y-=.02f;loom2.open=.85f;
    Pose h=r;h.lean=-.30f;h.headP=-.35f;h.hR={-.54f,1.22f,.06f};h.hL={.54f,1.26f,.02f};h.wd={0,0,1};h.open=1;h.hair=.5f;h.root.z=-.05f;h.fL={.12f,.05f,.14f};
    // the fall. A hand is measured from the root, which goes down: g() puts it at a height above the ground
    auto g=[](Pose q,float y,float x,float z,float y2,float z2){ q.hR={-x,y-q.root.y,z-q.root.z}; q.hL={x*.95f,y2-q.root.y,z2-q.root.z}; q.hair=0; return q; };
    Pose f1=r;f1.root={0,-.18f,0};f1.lean=.10f;f1.headP=.25f;f1.wd={.3f,-.4f,1};f1.open=.7f;f1=g(f1,.80f,.44f,.22f,.88f,.18f); Pose f2=r;f2.root={0,-.44f,.02f};f2.lean=.14f;f2.headP=.50f;f2.fR={-.11f,0,-.40f};f2.fL={.11f,0,-.36f};f2.wd={1,0,.3f};f2.open=.3f;f2=g(f2,.42f,.32f,.14f,.44f,.12f); Pose f3=f2;f3.lean=.26f;f3.headP=.62f;f3.root.y=-.45f;f3=g(f3,.38f,.31f,.20f,.40f,.18f);
    Pose f4=f2;f4.lean=.75f;f4.root={0,-.50f,-.06f};f4.fR={-.11f,0,-.50f};f4.fL={.11f,0,-.46f};f4.wd={0,-1,.2f};f4.open=.8f;f4.cape=.7f;f4=g(f4,.16f,.32f,.56f,.20f,.50f); Pose f5=f4;f5.lean=1.20f;f5.root={0,-.62f,-.14f};f5.headP=.35f;f5.fR={-.11f,.02f,-.72f};f5.fL={.12f,.04f,-.68f};f5.cape=.9f;f5=g(f5,.09f,.36f,.80f,.09f,.62f);
    Pose f6=f5;f6.lean=1.48f;f6.root={0,-.69f,-.18f};f6.headP=.05f;f6.fR={-.12f,.0f,-.86f};f6.fL={.13f,.0f,-.82f};f6.open=1;f6.cape=.5f;f6=g(f6,.06f,.36f,.78f,.06f,.56f); Pose f7=f6;f7.open=.45f;f7.root.y=-.70f;f7.cape=.35f;f7=g(f7,.06f,.36f,.78f,.06f,.56f);
    Clip id=idle(s,4),ru=run(s,8,.20f,.6f,false); for(Pose&q:id.f) q.open=.25f; for(Pose&q:ru.f){ q.open=.5f; q.hair=0; } vector<Pose> rec{a,r};
    out.push_back({"helper",helper,{id,ru,keys("windup",{lerp(r,w,.5f),w},{3,1}),keys("strike",{a,a},{1,1}),keys("recover",rec,{3}),keys("hurt",{h},{1}),keys("die",{h,f1,f2,f3,f4,f5,f6,f7},{1,1,1,1,1,1,1,1}),keys("loom",{loom,loom2},{1,1})},1.26f}); }
  { Style s; s.restR={-.26f,.80f,.10f};s.restL={.26f,.80f,.10f};s.wd={-.3f,-.3f,.8f};s.cape=.5f;s.hs=1.3f; Pose r=rest(s);r.root.y=-.06f;r.lean=.15f; Pose w=r;w.root.y=-.30f;w.lean=.7f;w.hR={-.34f,.52f,-.30f};w.hL={.34f,.52f,-.30f};w.wd={-.3f,.1f,-1};w.fR={-.1f,0,-.35f};w.fL={.1f,0,.2f};w.headP=-.4f; Pose a=w;a.root.y=-.22f;a.lean=1.0f;a.hR={-.30f,.80f,.45f};a.hL={.30f,.80f,.45f};a.wd={-.4f,0,1};a.fR={-.08f,.12f,-.62f};a.fL={.08f,.06f,-.40f};a.cape=1.6f;a.headP=-.7f; soldier("spirolo",spirolo,s,{lerp(r,w,.5f),w},{a,a},1.05f,.52f); }
  { Style s; s.restR={-.20f,.82f,.14f};s.restL={.20f,.86f,.14f};s.cape=.15f;s.hair=.08f; Pose r=rest(s); Pose w=r;w.hR={-.34f,1.18f,.10f};w.hL={.34f,1.18f,.10f};w.lean=-.08f; Pose a=r;a.hR={-.10f,1.12f,.50f};a.hL={.26f,.84f,.06f};a.lean=.08f;a.twist=.3f;a.cape=.5f;a.hair=.4f; s.stride=.14f; soldier("desiris",desiris,s,{lerp(r,w,.5f),w},{a,a},1.02f,.14f); Pose k=r;k.root={0,-.40f,0};k.lean=.38f;k.headP=.25f;k.fR={-.10f,0,-.34f};k.fL={.10f,0,.16f};k.hR={-.20f,.34f,.36f};k.hL={.22f,.44f,.20f}; out.back().clips.push_back(keys("kneel",{k},{1})); Pose up=r;up.hR={-.20f,1.72f,.04f};up.hL={.16f,.98f,.22f};up.lean=-.06f;up.headP=-.16f;up.cape=.5f;up.hair=.35f; Pose th=r;th.hR={-.06f,1.16f,.56f};th.hL={.46f,1.10f,-.10f};th.lean=.12f;th.twist=.25f;th.cape=.9f;th.hair=.7f; out.back().clips.push_back(keys("cast",{up,th},{1,1}));
    Pose q0=r;q0.hR={-.20f,.62f,.06f};q0.hL={.20f,.64f,.04f};q0.headP=.04f; Pose q2=q0;q2.twist=.70f;q2.lean=-.06f;q2.hR={.20f,1.78f,.34f};q2.cape=.35f;q2.hair=.2f; Pose q1=lerp(q0,q2,.5f);q1.hR={-.06f,1.30f,.52f}; Pose q3=q0;q3.twist=-.30f;q3.lean=.10f;q3.hR={-.24f,1.38f,.56f};q3.cape=.9f;q3.hair=.8f; Pose q4=q3;q4.twist=-1.00f;q4.lean=.04f;q4.hR={-.66f,1.34f,.10f};q4.cape=1.1f;q4.hair=1.0f; Pose q5=q0;q5.twist=-.30f;q5.hR={-.34f,.92f,.20f};q5.headP=.12f;   // the slap, with the BACK of her hand (the user's word): it goes up to her other shoulder, stays, flies open, and she looks down at what is left
    out.back().clips.push_back(keys("slap",{q1,q2,q3,q4,q5},{1,1,1,1,1})); { Clip* dead=nullptr; for(Clip&q:out.back().clips) if(q.name=="die") dead=&q;   /* nobody ever kills her: most of those poses go to her walk. Two are left: thrown off her feet, then on her back. The first pose of "recover" was the blow itself, and is not needed */
      Pose fly=r;fly.root={0,.02f,-.10f};fly.lean=-.95f;fly.headP=-.10f;fly.fR={-.12f,.42f,.52f};fly.fL={.12f,.30f,.60f};fly.hR={-.50f,1.10f,.30f};fly.hL={.48f,1.14f,.36f};fly.cape=-.2f;fly.hair=-.5f;
      Pose lie=fly;lie.root={0,-.60f,-.10f};lie.lean=-1.42f;lie.headP=.12f;lie.fR={-.13f,.05f,.62f};lie.fL={.14f,.16f,.50f};lie.hR={-.52f,.70f,-.34f};lie.hL={.50f,.69f,-.22f};lie.cape=0;lie.hair=0;
      dead->f={fly,lie}; for(Clip&q:out.back().clips) if(q.name=="recover") q.f.erase(q.f.begin()); }
    Clip sw=run(s,6,.02f,.0f,true); sw.name="walk"; for(Pose&q:sw.f){ q.hR=q0.hR; q.hL=q0.hL; q.twist*=.4f; } out.back().clips.push_back(sw); }
  for(int i=0;i<2;i++){ Pose r; r.hR={-.40f,.18f,.10f}; r.hL={.40f,.18f,.10f}; r.fR={-.09f,-.4f,0}; r.fL={.09f,-.4f,0}; r.open=.10f; r.lean=.06f; r.headP=-.16f;   // two steps of the walk: the weight goes over, the arms swing
    Pose a=r; a.roll=.13f; a.twist=.22f; a.headY=-.12f; a.root.y=-.03f; a.hR={-.42f,.30f,.26f}; a.hL={.40f,.14f,-.08f}; Pose u=r; u.root.y=.045f; Pose b=r; b.roll=-.13f; b.twist=-.22f; b.headY=.12f; b.root.y=-.03f; b.hL={.42f,.30f,.26f}; b.hR={-.40f,.14f,-.08f}; Clip w=keys("walk",{a,u,b,u,a},{5,5,5,5}); w.f.resize(20);
    Pose l=r; l.open=.55f; l.headP=-.24f; l.lean=.02f; l.hR={-.16f,.34f,.26f}; Pose l2=l; l2.open=1; l2.headP=-.42f; l2.root.y=.03f; l2.lean=-.06f; l2.roll=.05f; Pose l3=l2; l3.open=.7f; l3.headP=-.32f; l3.root.y=0; l3.roll=-.04f;
    Pose up=r; up.lean=-.14f; up.twist=-.34f; up.hR={-.36f,.98f,-.02f}; up.open=.45f; up.headP=-.10f; Pose dn=r; dn.lean=.40f; dn.twist=.42f; dn.hR={-.06f,.16f,.56f}; dn.open=1; dn.headP=-.40f;
    out.push_back({i?"giantb":"giantr",i?Dress(giantB):Dress(giantR),{w,keys("giggle",{l,l2,l3,l2,l},{2,2,2,1}),keys("reach",{lerp(r,up,.3f),up,lerp(up,dn,.6f),dn},{2,1,2,1})},1.80f}); }
  for(int i=0;i<2;i++){ Style s; s.restR={-.16f,.54f,.18f};s.restL={.16f,.54f,.18f};s.cape=0;s.hs=.6f; Pose r=rest(s); Pose w=r;w.hR={-.20f,.92f,.10f};w.hL={.20f,.92f,.10f};w.lean=-.15f; Pose a=r;a.hR={-.10f,.62f,.40f};a.hL={.10f,.62f,.40f};a.lean=.35f; soldier(i?"dollb":"dollr",i?Dress(dollB):Dress(dollR),s,{lerp(r,w,.5f),w},{a,a},1,.16f); Pose g=r;g.hR={-.03f,.70f,.22f};g.headP=.15f;g.root.y=-.02f; Pose g2=g;g2.root.y=.015f;g2.headP=.28f;g2.headY=.2f; Pose pt=r;pt.hR={-.10f,.72f,.40f}; out.back().clips.push_back(keys("giggle",{g,g2},{1,1})); out.back().clips.push_back(keys("point",{pt},{1})); Pose cl=r;cl.hR={-.40f,.98f,.06f};cl.hL={.40f,.98f,.06f};cl.lean=-.10f;cl.headP=-.10f; out.back().clips.push_back(keys("cast",{cl},{1})); }
  { Style s; s.restR={-.24f,.74f,.10f};s.restL={.22f,.80f,.18f};s.cape=.3f; Pose r=rest(s); Pose w=r;w.hR={-.36f,1.22f,.10f};w.hL={.30f,1.0f,.20f};w.lean=-.1f;w.twist=-.4f; Pose a=r;a.hR={-.06f,.96f,.52f};a.hL={.30f,.72f,-.1f};a.lean=.25f;a.twist=.5f;a.cape=1; soldier("amblico",amblico,s,{lerp(r,w,.5f),w},{a,a},1.02f,.30f); Pose ey=r;ey.hR={-.05f,1.44f,.20f};ey.hL={.26f,.90f,.20f};ey.headP=.08f; Pose op=r;op.hR={-.54f,1.30f,.12f};op.hL={.54f,1.30f,.12f};op.lean=-.16f;op.headP=-.18f;op.cape=.8f; out.back().clips.push_back(keys("cast",{ey,op},{1,1})); }
  { Style s; s.restR={-.30f,.76f,.12f};s.restL={.30f,.78f,.06f};s.wd={-.12f,-.75f,.35f};s.cape=.2f; Pose r=rest(s); Pose w=r;w.twist=-.75f;w.hR={-.36f,1.30f,-.12f};w.hL={.18f,.96f,.30f};w.wd={-.2f,.9f,-.45f};w.fL={.1f,0,.24f};w.fR={-.12f,0,-.2f}; Pose a=r;a.twist=.4f;a.lean=.35f;a.hR={-.02f,.88f,.54f};a.wd={.1f,-.12f,1};a.hL={.34f,.80f,-.2f};a.fL={.1f,0,.42f};a.fR={-.12f,0,-.3f};a.cape=1; Pose a2=a;a2.twist=.9f;a2.hR={.22f,.70f,.42f};a2.wd={.8f,-.4f,.5f}; soldier("king",king,s,{lerp(r,w,.5f),w},{a,a2},1.10f,.28f); Pose k=r;k.root={0,-.42f,0};k.lean=.28f;k.headP=.1f;k.fR={-.12f,0,-.4f};k.fL={.12f,0,.2f};k.hR={-.24f,.46f,.34f};k.wd={0,-.9f,.1f}; out.back().clips.push_back(keys("kneel",{k},{1})); Pose te=r;te.hL={.13f,1.46f,.12f};te.headP=.06f;te.hR={-.30f,.72f,.10f}; Pose ca=r;ca.hL={.06f,1.18f,.50f};ca.hR={-.34f,.76f,-.06f};ca.twist=-.3f; out.back().clips.push_back(keys("cast",{te,ca},{1,1})); }
  int vi=0; for(Dress d:{Dress(villA),Dress(villB),Dress(villC)}){ Style s; float k=vi==2?.66f:1; s.restR={-.22f*k,.86f*k,.26f*k};s.restL={.22f,.66f*k,.08f}; out.push_back({string("vill")+char('a'+vi),d,{idle(s,4)}}); vi++; }
  { Style s; s.restR={-.30f,.84f,.16f};s.restL={.28f,.92f,.20f};s.wd={-.35f,-.45f,.75f}; Pose r=rest(s); vector<Pose> id; for(int i=0;i<4;i++){ Pose q=r; q.ph=i/4.f*.5f; q.hR.y+=(i&1)?.035f:0; q.hL.y+=(i&1)?0:.035f; q.headY=(i&2)?.10f:-.10f; id.push_back(q); }
    Pose w=r;w.twist=-.55f;w.lean=-.10f;w.hR={-.38f,1.18f,-.20f};w.hL={.14f,1.02f,.34f};w.wd={.1f,.05f,1}; Pose a=r;a.twist=.35f;a.lean=.45f;a.root.z=.08f;a.hR={-.06f,.96f,.60f};a.wd={.03f,-.05f,1};a.hL={.36f,.90f,-.24f}; Pose st=r;st.lean=-.22f;st.headP=-.25f;st.hR={-.50f,.78f,-.02f};st.hL={.50f,.80f,-.02f};st.wd={-.9f,-.25f,.2f};st.open=1; Pose h=st;h.lean=-.45f;h.headP=-.45f; Pose h0=lerp(r,st,.5f);
    Pose d1=st;d1.lean=.35f;d1.headP=.5f;d1.hR={-.34f,.44f,.20f};d1.hL={.34f,.44f,.20f}; Pose d2=d1;d2.lean=.95f;d2.root.y=-.12f;d2.headP=.9f;d2.open=.6f; Pose d3=d2;d3.lean=1.35f;d3.root.y=-.22f;d3.open=0; vector<Pose> op; for(int i=0;i<4;i++){ Pose q=st; q.lean+=(i&1)*.03f; q.ph=i*.25f; op.push_back(q); }
    out.push_back({"seam",seam,{keys("idle",id,{1,1,1,1}),keys("windup",{lerp(r,w,.35f),lerp(r,w,.7f),w,w},{1,1,1,1}),keys("strike",{a,a},{1,1}),keys("recover",{a,lerp(a,r,.4f),lerp(a,r,.8f),r},{1,1,1,1}),keys("hurt",{h},{1}),keys("open",op,{1,1,1,1}),keys("die",{h,d1,d2,d3},{1,1,1,1})},1.16f}); }
  auto gait=[](const char*n,int k,float move){ Clip c{n,{}}; for(int i=0;i<k;i++){ Pose p; p.ph=i/(float)k; p.open=move; c.f.push_back(p); } return c; };
  out.push_back({"moth",moth,{gait("idle",4,0),gait("run",4,1)}}); out.push_back({"knot",knot,{gait("idle",4,0),gait("run",4,1)}}); out.push_back({"hare",hare,{gait("idle",4,0),gait("run",6,1)}}); out.push_back({"stag",stag,{gait("idle",4,0)},.88f}); out.push_back({"whale",whale,{gait("idle",6,1)}}); { auto still=[](const char*n,vector<std::array<float,3>> k){ Clip c{n,{}}; for(size_t i=0;i<k.size();i++){ Pose p; p.ph=i/(float)std::max<size_t>(2,k.size()); p.headP=k[i][0]; p.headY=k[i][1]; p.roll=k[i][2]; p.glow=1+k[i][0]; c.f.push_back(p); } return c; };
    out.push_back({"cat",cat,{gait("idle",4,0),gait("run",4,1),still("windup",{{.35f,0,0},{.8f,0,0},{1,0,0},{1,0,0}}),still("strike",{{1,0,0},{.7f,0,0}}),still("recover",{{0,.6f,0},{0,1,0},{0,1,0},{0,1,0}}),still("hurt",{{0,0,1}})}}); }
  { Style s; s.restR={-.13f,.70f,.27f};s.restL={.13f,.72f,.27f};s.stride=.24f;s.cape=.30f;s.hair=.20f; Clip w=run(s,6,.02f,.0f,true); for(Pose&q:w.f){ q.hR=s.restR; q.hL=s.restL; q.twist*=.3f; } Style al=s; al.restR={-.25f,.62f,.02f};al.restL={.25f,.62f,.02f};al.cape=.34f;al.hair=.24f;al.stride=.30f; Clip a4=idle(al,4),st=run(al,6,.10f,.62f,false); a4.name="alone"; st.name="stride";       // his arms are empty: the cat has gone for a walk
    Pose c0=rest(al); c0.hR={-.32f,1.18f,.24f};c0.hL={.16f,.80f,.16f};c0.open=.6f; Pose c1=c0; c1.hR={-.37f,1.64f,.12f};c1.hL={.10f,.84f,.20f};c1.lean=-.06f;c1.headP=-.06f;c1.cape=.55f;c1.hair=.45f;c1.open=1; Pose c2=c1; c2.hR.y=1.66f;c2.cape=.70f;c2.hair=.58f;      // he shuts his eyes and lifts one finger
    Pose bk=rest(al); bk.lean=.16f;bk.root={0,-.07f,0};bk.fR={-.11f,.02f,.34f};bk.fL={.11f,.05f,-.34f};bk.hR={-.36f,.86f,.22f};bk.hL={.34f,.70f,-.06f};bk.cape=-.35f;bk.hair=-.35f; Pose bk2=bk; bk2.fR.z=.10f;bk2.fL.z=-.14f;bk2.root.y=-.04f;      // he draws back, facing her: cape and hair come forward
    Pose h0=rest(al); h0.hR={-.17f,.92f,.32f};h0.hL={.17f,.90f,.32f};h0.headP=.30f;h0.lean=.04f;h0.cape=.16f;h0.hair=.10f; Pose h1=h0; h1.hR={-.12f,1.06f,.37f};h1.hL={.12f,1.04f,.37f};h1.headP=.52f;h1.lean=.10f; Pose h2=h1; h2.hR.y=1.045f;h2.hL.y=1.055f;h2.headP=.56f;      // after the fight he looks at his own two hands
    Pose k0=h1; k0.root={0,-.20f,0};k0.lean=.22f;k0.fR={-.11f,0,-.20f};k0.fL={.11f,0,.12f};k0.hR.y=.86f;k0.hL.y=.84f; Pose k1=h1; k1.root={0,-.42f,0};k1.lean=.26f;k1.headP=.62f;k1.fR={-.12f,0,-.36f};k1.fL={.12f,0,-.30f};k1.hR={-.17f,.50f,.36f};k1.hL={.17f,.48f,.36f};k1.cape=.05f;k1.hair=.05f;      // and his knees give way
    out.push_back({"man",manMan,{idle(s,4),w,keys("cast",{c0,c1,c2},{1,1,1}),a4,st,keys("back",{bk,bk2},{1,1}),keys("hands",{h0,h1,h2},{1,1,1}),keys("knees",{k0,k1},{1,1})}}); } out.push_back({"snail",snail,{gait("idle",4,0)}});
  { Style s; s.restR={-.20f,.72f,.14f};s.restL={.20f,.72f,.14f};s.hair=.10f; out.push_back({"skiv",skivana,{idle(s,4)}}); } { Style s; s.restR={-.28f,.66f,.06f};s.restL={.28f,.68f,.08f}; out.push_back({"father",father,{idle(s,4)}}); }
  { Style s; s.restR={-.205f,.775f,.045f};s.restL={.205f,.775f,.045f};s.hair=.10f;s.stride=.30f; Style h=s; h.restR={-.20f,.99f,.32f};h.restL={.20f,.99f,.32f}; Clip w=walk(s,"run",8,.17f,false,false),q=walk(h,"push",8,0,true,true),o=idle(h,4); o.name="hold"; for(Pose&p:q.f){ p.lean=.10f; p.twist*=.3f; } for(Pose&p:o.f) p.lean=.05f; for(Clip*z:{&w,&o,&q}) *z=tall(*z,.875f,.402f); const float BED=.70f,HIP=.875f;   // how she wakes: on her back, up on her elbows, seated; on the edge of the bed; her legs give way; on the floor; up again
    Pose l=rest(s); l.open=1; l.root={0,BED+.02f-HIP,-.02f}; l.lean=-1.46f; l.headP=.42f; l.fR={-.08f,BED-.04f,.74f}; l.fL={.08f,BED-.04f,.74f}; l.hR={-.24f,.90f,-.10f}; l.hL={.22f,.90f,-.08f}; l.hair=0;
    Pose l2=l; l2.headP=.62f; l2.lean=-1.40f; Pose e1=l; e1.lean=-.72f; e1.headP=.40f; e1.hR={-.26f,.90f,-.34f}; e1.hL={.24f,.90f,-.32f}; Pose e2=l; e2.lean=-.06f; e2.headP=.22f; e2.hR={-.20f,.96f,.26f}; e2.hL={.24f,.89f,-.20f}; e2.hair=.05f; Pose e3=e2; e3.headY=.9f; e3.headP=.05f;
    Pose g=rest(s); g.root={0,BED-HIP,-.10f}; g.lean=.12f; g.headP=.35f; g.fR={-.10f,.06f,.36f}; g.fL={.11f,.04f,.32f}; g.hR={-.27f,.92f,.06f}; g.hL={.27f,.92f,.06f}; Pose g2=g; g2.root.z=.02f; g2.lean=.36f; g2.headP=.45f; g2.fR={-.10f,0,.30f}; g2.fL={.12f,0,.22f};
    Pose u=rest(s); u.root={.02f,-.10f,.22f}; u.lean=.30f; u.headP=.10f; u.fR={-.10f,0,.30f}; u.fL={.12f,0,.10f}; u.hR={-.42f,1.00f,.10f}; u.hL={.44f,1.04f,.02f}; Pose v=u; v.root={.03f,-.40f,.36f}; v.lean=.80f; v.headP=-.25f; v.fR={-.12f,0,.20f}; v.fL={.12f,.04f,-.06f}; v.hR={-.24f,.94f,.62f}; v.hL={.24f,.98f,.60f}; v.hair=-.4f;
    Pose f0=rest(s); f0.root={0,.17f-HIP,.42f}; f0.lean=1.36f; f0.headP=.05f; f0.fR={-.11f,.02f,-.36f}; f0.fL={.12f,.02f,-.30f}; f0.hR={-.30f,.72f,.62f}; f0.hL={.28f,.72f,.66f}; f0.hair=.1f; Pose f1=f0; f1.root={0,.40f-HIP,.36f}; f1.lean=1.02f; f1.headP=-.20f; f1.fR={-.11f,.02f,-.06f}; f1.fL={.12f,.02f,-.04f}; f1.hR={-.20f,.52f,.52f}; f1.hL={.20f,.52f,.54f};
    Pose k=rest(s); k.root={0,.46f-HIP,.30f}; k.lean=.26f; k.headP=.42f; k.fR={-.11f,.02f,-.08f}; k.fL={.11f,0,.46f}; k.hR={-.20f,.76f,.26f}; k.hL={.13f,.98f,.28f};
    out.push_back({"gown",gown,{tall(idle(s,4),.875f,.402f),w,o,q,keys("abed",{l},{1}),keys("situp",{l2,e1,e2,e3},{1,1,1,1}),keys("edge",{g,g2},{1,1}),keys("slip",{u,v,f0},{1,1,1}),keys("rise",{f1,k},{1,1})}}); }
  { Style s; s.restR={-.11f,.70f,.26f};s.restL={.11f,.70f,.28f};s.hair=.10f; Clip c=idle(s,4); Pose f=rest(s); f.open=1;f.lean=.30f;f.headP=.40f;f.hR={-.30f,.05f,.22f};f.hL={.22f,.24f,.40f}; Pose em=rest(s); em.open=.3f; Pose f2=f;f2.headP=.52f;f2.lean=.36f; out.push_back({"wheel",wheel,{c,keys("floor",{f,f2},{1,1}),keys("empty",{em},{1}),[&]{ Style k; k.restR={-.13f,.765f,.43f};k.restL={.13f,.765f,.43f};k.hair=.10f; Clip o=idle(k,4); static const float R[4][3]={{-.02f,-.012f,0},{.05f,.050f,-.01f},{.02f,-.012f,.01f},{-.06f,.044f,0}},L[4][3]={{-.04f,.046f,0},{.02f,-.012f,0},{.05f,.040f,.01f},{0,-.012f,0}}; for(int i=0;i<4;i++){ Pose&q=o.f[i]; q.hR=k.restR+V{R[i][0],R[i][1],R[i][2]}; q.hL=k.restL+V{L[i][0],L[i][1],L[i][2]}; q.headP=.24f+.05f*(i&1); q.headY=(i-1.5f)*.05f; q.lean=.08f; q.roll=.02f*(i&1?1:-1); } o.name="play"; return o; }()}}); }
  { Style s; s.restR={-.26f,.92f,.20f};s.restL={.10f,.88f,.24f}; Pose r=rest(s); Pose w=r;w.hR={-.40f,1.36f,-.06f};w.hL={.30f,1.0f,.24f};w.lean=-.16f;w.twist=-.6f; Pose a=r;a.hR={-.02f,1.02f,.54f};a.hL={.32f,.80f,-.10f};a.lean=.28f;a.twist=.5f; s.stride=.24f; Pose h=r;h.lean=-.4f;h.hR=h.hR+V{-.12f,.12f,0};h.hL=h.hL+V{.14f,.16f,0}; Pose f1=r;f1.root={0,-.38f,-.02f};f1.lean=.3f;f1.headP=.5f;f1.fR={-.12f,0,-.36f};f1.fL={.12f,0,.14f};f1.hR={-.24f,.36f,.18f};f1.hL={.24f,.36f,.18f}; Pose f2=f1;f2.root.y=-.66f;f2.lean=1.42f;f2.hR={-.26f,.10f,.42f};f2.hL={.26f,.08f,.40f};f2.fL={.12f,0,-.30f};
    out.push_back({"mad",mad,{idle(s,2),run(s,6,.16f,.5f,true),keys("windup",{lerp(r,w,.5f),w},{1,1}),keys("strike",{a},{1}),keys("recover",{a,r},{2}),keys("hurt",{h},{1}),keys("die",{h,f1,f2},{1,1,1})},1.06f});
    // he loses his head: both arms in the air, one way, the other way; both hands in his hair; then he hammers on his buttons
    Pose p1=r;p1.hR={-.46f,1.62f,.10f};p1.hL={.38f,1.74f,.02f};p1.lean=-.16f;p1.twist=-.45f;p1.headY=-.5f;p1.headP=-.20f;p1.hair=.9f; Pose p2=p1;p2.hR={-.36f,1.76f,.02f};p2.hL={.48f,1.58f,.12f};p2.twist=.45f;p2.headY=.5f;
    Pose p3=r;p3.hR={-.20f,1.52f,.10f};p3.hL={.20f,1.52f,.10f};p3.lean=.12f;p3.headP=.25f;p3.hair=.5f; Pose p4=r;p4.hR={-.16f,.78f,.50f};p4.hL={.20f,1.24f,.40f};p4.lean=.34f;p4.headP=.25f;p4.hair=.6f; Pose p5=p4;p5.hR={-.20f,1.24f,.40f};p5.hL={.16f,.78f,.50f};
    out.back().clips.push_back(keys("panic",{p1,p2,p1,p2,p3,p3,p4,p5,p4,p5},{1,1,1,1,1,1,1,1,1,1})); }
  { static const char*const NAME[5]={"citya","cityb","cityc","cityd","citye"}; static const Dress WHO[5]={cityA,cityB,cityC,cityD,cityE}; static const V HR[5]={{-.12f,1.14f,.30f},{-.215f,.775f,.03f},{-.20f,.775f,.05f},{-.25f,.84f,.12f},{-.13f,.92f,.17f}},HL[5]={{.25f,.80f,.03f},{.215f,.80f,.03f},{.20f,.775f,.05f},{.22f,.79f,.03f},{.13f,.92f,.17f}}; static const float STEP[5]={.36f,.31f,.29f,.21f,.31f};      // the boy keeps his hands in his pocket
    for(int v=0;v<5;v++){ Style s; s.restR=HR[v];s.restL=HL[v];s.stride=STEP[v]; s.hair=.1f; Clip w=walk(s,"run",8,v==3?.10f:.19f,v==0||v==3||v==4,v==4); if(v==3) for(Pose&q:w.f){ q.lean=.12f; q.hR.z+=.05f*cosf(q.ph*2*PI); } Clip i=idle(s,2); if(v==3) for(Pose&q:i.f) q.lean=.09f; static const float HIP[5]={.935f,.875f,.875f,.885f,.90f},LEG[5]={.432f,.402f,.402f,.407f,.414f}; out.push_back({NAME[v],WHO[v],{tall(i,HIP[v],LEG[v]),tall(w,HIP[v],LEG[v])}}); } }
  // the boar and its scraps (keep them last: the order of the sheets is the order of SheetId)
  { auto turn=[](const char*n,int k,Pose b){ Clip c{n,{}}; for(int i=0;i<k;i++){ b.ph=i/(float)k; c.f.push_back(b); } return c; };
    Pose r=hoofed(); r.headP=.32f; Pose g=r; g.open=1; g.headP=.24f; g.cape=.2f;
    Pose w0=r; w0.lean=.06f;w0.root={0,-.04f,-.05f};w0.headP=.50f;w0.hR={0,.36f,.36f};w0.cape=.35f;w0.glow=1.3f; Pose w1=w0; w1.lean=.09f;w1.headP=.60f;w1.hR={0,.04f,-.30f};w1.cape=.6f;w1.glow=1.6f;
    Pose w2=w1; w2.lean=.11f;w2.root={0,-.07f,-.09f};w2.headP=.66f;w2.hR={0,.38f,.36f};w2.cape=.85f;w2.glow=1.9f; Pose w3=w2; w3.lean=.13f;w3.root={0,-.09f,-.12f};w3.headP=.72f;w3.hR={0,.04f,-.34f};w3.cape=1;w3.glow=2.2f;
    Pose s0=r; s0.lean=.10f;s0.root={0,-.10f,0};s0.headP=.62f;s0.hR={0,.26f,.50f};s0.hL={0,.20f,.40f};s0.fR={0,.06f,-.45f};s0.fL={0,.10f,-.52f};s0.cape=1;s0.glow=2.2f;
    Pose s1=s0; s1.lean=.05f;s1.root={0,-.17f,0};s1.headP=.72f;s1.hR={-.04f,.40f,.82f};s1.hL={.04f,.34f,.74f};s1.fR={0,.26f,-.80f};s1.fL={0,.32f,-.72f};
    Pose c0=r; c0.lean=.20f;c0.root={0,-.10f,0};c0.headP=.95f;c0.hR={-.14f,0,.10f};c0.hL={.14f,0,.10f};c0.fR={-.12f,0,-.08f};c0.fL={.12f,0,-.08f};c0.glow=.4f;c0.cape=-.3f;
    Pose c1=c0; c1.root={-.10f,-.08f,0};c1.roll=-.07f;c1.twist=.07f;c1.headY=-.25f; Pose c2=c0; c2.root={.10f,-.08f,.0f};c2.roll=.07f;c2.twist=-.07f;c2.headY=.25f;c2.glow=.6f; Pose c3=r; c3.lean=.08f;c3.root={0,-.03f,0};c3.headP=.62f;c3.glow=.8f;
    Pose h=r; h.lean=.40f;h.root={0,-.34f,-.20f};h.headP=.42f;h.headY=-.60f;h.hR={-.10f,0,-.10f};h.hL={.12f,0,-.20f};h.fR={-.08f,0,.05f};h.fL={.08f,0,.0f};h.glow=.35f;h.cape=-.5f;
    Pose d0=h; d0.roll=-.25f;d0.root={0,-.30f,-.20f};d0.hair=.25f;d0.glow=.2f; Pose d1=d0; d1.roll=-.90f;d1.lean=.12f;d1.root={.10f,-.45f,-.15f};d1.hair=.6f;d1.wd={.15f,.7f,0};d1.glow=.1f;d1.headP=.4f;d1.headY=-.4f;d1.hR={.20f,.10f,.05f};d1.fR={.20f,.10f,-.05f};
    Pose d2=d1; d2.roll=-1.50f;d2.lean=.0f;d2.root={.12f,-.73f,.10f};d2.hair=.9f;d2.wd={.5f,1,0};d2.glow=0;d2.cape=-1;d2.headP=.2f;d2.headY=-.5f;d2.hR={.30f,.20f,.10f};d2.fR={.30f,.20f,-.10f};d2.hL={0,.25f,.15f};d2.fL={0,.25f,-.15f}; Pose d3=d2; d3.root={.12f,-.92f,.15f};d3.hair=1;d3.wd={1,1,0};
    out.push_back({"boar",boar,{turn("idle",4,r),turn("run",8,g),keys("windup",{w0,w1,w2,w3},{1,1,1,1}),keys("strike",{s0,s1},{1,1}),keys("recover",{c0,c1,c2,c3},{1,1,1,1}),keys("hurt",{h},{1}),keys("die",{d0,d1,d2,d3},{1,1,1,1})},BOAR_S});
    Pose q=hoofed(); Pose qr=q; qr.open=1;
    Pose u0=q; u0.root={0,-.02f,-.02f};u0.lean=.10f;u0.glow=1.3f;u0.cape=.3f;u0.wd.x=.08f; Pose u1=u0; u1.root={0,-.03f,-.04f};u1.lean=.16f;u1.twist=.18f;u1.glow=1.6f;u1.cape=.6f;u1.wd.x=.14f; Pose u2=u1; u2.root={0,-.03f,-.05f};u2.lean=.20f;u2.twist=-.18f;u2.glow=1.9f;u2.cape=.8f;u2.wd.x=.20f; Pose u3=u2; u3.root={0,-.03f,-.06f};u3.lean=.24f;u3.twist=0;u3.glow=2.2f;u3.cape=1;u3.wd.x=.26f;
    Pose v0=q; v0.root={0,.14f,.08f};v0.lean=-.35f;v0.wd={0,0,.7f};v0.hR={0,.02f,.07f};v0.hL={0,.02f,.07f};v0.fR={0,.05f,-.10f};v0.fL={0,.05f,-.10f};v0.wd.y=.6f;v0.glow=2.2f;v0.cape=1; Pose v1=v0; v1.root={0,.24f,.20f};v1.lean=-.10f;v1.wd={0,.9f,1};v1.hR={0,.06f,.10f};v1.hL={0,.06f,.10f};v1.fR={0,.07f,-.12f};v1.fL={0,.07f,-.12f};
    Pose x0=q; x0.root={0,-.07f,.05f};x0.lean=.20f;x0.hR={-.07f,0,.05f};x0.hL={.07f,0,.05f};x0.fR={-.07f,0,-.05f};x0.fL={.07f,0,-.05f};x0.glow=.5f; Pose x1=x0; x1.root={0,.03f,.02f};x1.lean=-.10f;x1.twist=.25f; Pose x2=q; x2.root={0,-.03f,0};x2.twist=-.25f;x2.glow=.7f; Pose x3=q; x3.twist=.10f;x3.glow=.9f;
    Pose y=q; y.roll=3.0f;y.root={0,.03f,0};y.wd={0,1,.5f};y.hR={-.03f,.02f,.04f};y.hL={.05f,-.02f,.02f};y.fR={-.05f,-.01f,-.04f};y.fL={.03f,.03f,-.02f};y.glow=.3f;y.cape=-1;
    Pose z0=q; z0.root={0,.02f,0};z0.hair=.35f;z0.glow=2.2f;z0.wd={0,0,1}; Pose z1=z0; z1.hair=1;z1.wd={.25f,0,1};z1.glow=1;z1.hR={-.06f,0,.04f};z1.hL={.06f,0,.04f};z1.fR={-.06f,0,-.04f};z1.fL={.06f,0,-.04f}; Pose z2=z1; z2.wd={.7f,0,.3f};z2.hair=.8f;z2.glow=.2f;z2.cape=-1;z2.hR={-.11f,0,.07f};z2.hL={.11f,0,.07f};z2.fR={-.11f,0,-.07f};z2.fL={.11f,0,-.07f}; Pose z3=z2; z3.wd={1,0,0};z3.hair=.55f;z3.glow=0;
    out.push_back({"scrap",scrap,{turn("idle",4,q),turn("run",4,qr),keys("windup",{u0,u1,u2,u3},{1,1,1,1}),keys("strike",{v0,v1},{1,1}),keys("recover",{x0,x1,x2,x3},{1,1,1,1}),keys("hurt",{y},{1}),keys("die",{z0,z1,z2,z3},{1,1,1,1})},SCRAP_S}); }
  out.push_back(empty);   // Clare without her sword
  // the bear with two heads (last of all: the order of the sheets is the order of SheetId)
  { auto turn=[](const char*n,int k,Pose b){ Clip c{n,{}}; for(int i=0;i<k;i++){ b.ph=i/(float)k; c.f.push_back(b); } return c; };
    const V AWAKE{1.0f,.02f,0},NOD{-.38f,.14f,.02f},SLEEP{0,.26f,0},DOZE{.34f,.04f,.20f};      // a neck held up or let go; a head that sleeps, and how it hangs
    Pose r=hoofed(); r.nR=AWAKE;r.mR={1,.32f,0};r.tR={.12f,0,0}; r.nL=NOD;r.mL=SLEEP;r.tL=DOZE;
    Pose g=r; g.open=1;g.nR.x=.75f;g.tR.x=.18f;
    Pose w0=r; w0.lean=-.40f;w0.root={0,.18f,-.12f};w0.hR={-.04f,.30f,.18f};w0.hL={.04f,.20f,.16f};w0.nR.x=.85f;w0.nL={-.30f,-.06f,.05f};w0.glow=1.3f;w0.mR.y=.35f;
    Pose w1=w0; w1.lean=-.90f;w1.root={0,.40f,-.18f};w1.hR={-.14f,1.35f,.44f};w1.hL={.14f,1.20f,.44f};w1.nR.x=1.1f;w1.nL={-.10f,-.10f,.10f};w1.glow=1.6f;w1.mR.y=.5f;
    Pose w2=w1; w2.lean=-1.16f;w2.root={0,.50f,-.20f};w2.hR={-.50f,2.18f,.26f};w2.hL={.44f,2.10f,.34f};w2.nR.x=1.05f;w2.glow=1.9f;w2.mR.y=.7f;w2.tR.x=.05f; Pose w3=w2; w3.lean=-1.24f;w3.root={0,.53f,-.22f};w3.hR={-.56f,2.58f,.06f};w3.hL={.52f,2.36f,.14f};w3.glow=2.2f;w3.mR.y=.85f;w3.tR.x=.0f;
    Pose s0=w3; s0.lean=-.50f;s0.root={0,.22f,.05f};s0.hR={-.10f,1.15f,.80f};s0.hL={.10f,1.10f,.80f};s0.nR={.45f,.05f,0};s0.tR.x=.20f;s0.nL={-.30f,0,.05f}; Pose s1=r; s1.lean=.28f;s1.root={0,-.17f,.12f};s1.hR={-.08f,0,.56f};s1.hL={.08f,0,.56f};s1.nR={.10f,.10f,0};s1.tR.x=.25f;s1.mR.y=.80f;s1.nL={-.50f,0,.10f};s1.glow=2.2f;
    Pose c0=r; c0.headP=1;c0.lean=.26f;c0.root={0,-.18f,.04f};c0.hR={-.04f,-.12f,.46f};c0.hL={.04f,-.12f,.46f};c0.nR={-.42f,0,.05f};c0.tR={.45f,0,-.10f};c0.mR={.62f,.35f,0};c0.nL={-.62f,0,.10f};c0.glow=.35f;
    Pose c1=c0; c1.root={-.08f,-.12f,-.14f};c1.lean=.20f;c1.roll=-.06f;c1.hR.z=.62f;c1.hL.z=.62f;c1.nR={-.30f,0,-.10f};c1.tR={.38f,-.20f,-.16f}; Pose c2=c0; c2.root={.08f,-.14f,-.16f};c2.lean=.21f;c2.roll=.06f;c2.hR.z=.64f;c2.hL.z=.64f;c2.tR={.40f,.22f,.10f};c2.glow=.5f; Pose c3=r; c3.headP=.5f;c3.lean=.06f;c3.root={0,-.05f,-.06f};c3.hR={0,.10f,.24f};c3.hL={0,0,.20f};c3.nR={.15f,0,0};c3.tR.x=.25f;c3.glow=.7f;
    Pose i0=r; i0.mR={.40f,.18f,0};i0.nR={-.10f,0,-.04f};i0.tR={.45f,-.05f,-.10f};i0.nL={.30f,0,0};i0.mL={.9f,.15f,.15f};i0.tL={.10f,0,0};i0.glow=1.3f; Pose i1=i0; i1.mR=SLEEP;i1.nR={-.42f,.10f,-.02f};i1.tR={.36f,-.04f,-.20f};i1.nL={.95f,.02f,0};i1.mL={1,.40f,.6f};i1.tL={-.20f,0,0};i1.lean=-.05f;i1.root={0,0,-.08f};i1.glow=1.7f; Pose i2=i1; i2.nR.x=-.48f;i2.nL={1.20f,.05f,0};i2.mL={1,.62f,1};i2.tL={-.42f,0,0};i2.lean=-.10f;i2.root={0,.02f,-.14f};i2.glow=2.2f;
    Pose x0=i2; x0.lean=.10f;x0.root={0,-.05f,.08f};x0.nL={.20f,.18f,-.18f};x0.mL={1,1.0f,.9f};x0.tL={-.28f,-.10f,0}; Pose x1=x0; x1.nL={.12f,.22f,-.18f};x1.mL={1,1.1f,.7f};x1.tL={-.24f,-.10f,0};x1.lean=.13f;
    Pose h=r; h.lean=-.22f;h.root={0,.02f,-.16f};h.nR={.90f,0,-.30f};h.tR={-.45f,-.35f,-.30f};h.mR={.6f,.55f,0};h.nL={-.10f,.05f,.30f};h.tL={.10f,.20f,.38f};h.glow=.45f;h.hR={-.08f,.18f,.16f};
    Pose d0=h; d0.lean=.05f;d0.root={0,-.12f,-.12f};d0.hR={-.14f,0,.12f};d0.hL={.12f,0,.10f};d0.hair=.2f;d0.nR={.20f,0,-.10f};d0.tR={.25f,-.15f,-.20f};d0.mR={.5f,.35f,0};d0.nL=NOD;d0.tL=DOZE;d0.glow=.25f;
    Pose d1=d0; d1.lean=.22f;d1.root={0,-.36f,-.20f};d1.hR={-.20f,0,.42f};d1.hL={.20f,0,.42f};d1.fR={-.10f,0,.10f};d1.fL={.10f,0,.10f};d1.hair=.35f;d1.nR={-.25f,0,-.05f};d1.tR={.40f,-.10f,-.15f};d1.mR={.42f,.25f,0};d1.nL={-.50f,0,0};d1.wd.x=.3f;d1.glow=.1f;
    Pose d2=d1; d2.lean=.06f;d2.root={0,-.52f,-.28f};d2.hR={-.16f,0,.60f};d2.hL={.16f,0,.60f};d2.fR={-.28f,0,.34f};d2.fL={.28f,0,.34f};d2.hair=.4f;d2.wd.x=.7f;d2.nR={-.30f,.04f,.12f};d2.tR={.14f,.10f,.10f};d2.mR={0,.16f,0};d2.nL={-.30f,.04f,-.12f};d2.tL={.14f,-.10f,-.10f};d2.mL={0,.16f,0};d2.glow=0; Pose d3=d2; d3.root={0,-.60f,-.30f};d3.lean=.02f;d3.wd.x=1;d3.nR={-.22f,.04f,.18f};d3.nL={-.22f,.04f,-.18f};d3.tR={.02f,.12f,.18f};d3.tL={.02f,-.12f,-.18f};d3.mR={0,.0f,0};d3.mL={0,.0f,0};d3.hR.x=-.26f;d3.hL.x=.26f;
    out.push_back({"bear",bear,{turn("idle",4,r),turn("run",8,g),keys("windup",{w0,w1,w2,w3},{1,1,1,1}),keys("strike",{s0,s1},{1,1}),keys("recover",{c0,c1,c2,c3},{1,1,1,1}),keys("inhale",{i0,i1,i2},{1,1,1}),keys("exhale",{x0,x1},{1,1}),keys("hurt",{h},{1}),keys("die",{d0,d1,d2,d3},{1,1,1,1})},BEAR_S}); }
  // whoever waits between two chapters: her hands together, one of them open towards what she offers, both open, and her bow
  { Style s; s.restR={-.045f,.98f,.27f};s.restL={.045f,1.02f,.27f};s.cape=0;s.hair=.05f; Pose r=rest(s); r.headP=.06f; Pose sr=r; sr.hR={-.72f,1.22f,.24f};sr.hL={.07f,1.02f,.25f};sr.open=1;sr.twist=-.10f;sr.headY=-.30f;sr.roll=.03f; Pose sl=r; sl.hL={.72f,1.22f,.24f};sl.hR={-.07f,1.02f,.25f};sl.open=1;sl.twist=.10f;sl.headY=.30f;sl.roll=-.03f;
    Pose bo=r; bo.hR={-.62f,1.16f,.36f};bo.hL={.62f,1.16f,.36f};bo.open=1;bo.headP=.14f; Pose bw=r; bw.lean=.42f;bw.headP=.42f;bw.hR={-.05f,.92f,.40f};bw.hL={.05f,.96f,.40f};bw.root.z=-.05f;bw.hair=.2f;
    Pose u0=r; u0.hR={-.17f,1.60f,.10f};u0.hL={.17f,1.60f,.10f};u0.headP=.16f; Pose u1=u0; u1.cape=1;u1.hR={-.13f,1.30f,.24f};u1.hL={.13f,1.30f,.24f};u1.headP=.10f; Pose f0=r; f0.cape=1;f0.headP=-.02f; Pose f1=f0; f1.root.y=-.008f;f1.hair=.12f; Pose g0=f0; g0.lean=.05f;g0.hair=.25f; Pose g1=g0; g1.root.y=.02f;g1.hair=.35f;
    out.push_back({"mercer",mercer,{idle(s,4),keys("showr",{lerp(r,sr,.5f),sr},{1,1}),keys("showl",{lerp(r,sl,.5f),sl},{1,1}),keys("offer",{lerp(r,bo,.5f),bo},{1,1}),keys("bow",{lerp(r,bw,.5f),bw},{1,1}),keys("untie",{u0,u0,u1},{1,1,1}),keys("free",{f0,f1},{1,1}),keys("run",{g0,g1},{1,1})},1.04f}); }
  // the White City, farther on: a dog, two who play for coins, Clare with Desiris in her arms, and Desiris in the sea
  { Clip i{"idle",{}},r{"run",{}}; for(int k=0;k<4;k++){ Pose q; q.ph=k/4.f; q.headP=.03f*sinf(q.ph*2*PI); i.f.push_back(q); } for(int k=0;k<8;k++){ Pose q; q.ph=k/8.f; q.open=1; r.f.push_back(q); } out.push_back({"dog",dog,{i,r},1.12f}); }
  { Style s; s.restR={-.10f,.98f,.30f};s.restL={.30f,1.20f,.24f};s.hair=.05f; Clip c=idle(s,4); static const float ST[4]={.06f,-.05f,.05f,-.06f}; for(int k=0;k<4;k++){ c.f[k].hR.y+=ST[k]; c.f[k].hR.x+=ST[k]*.3f; c.f[k].hL.x+=(k&1?.05f:0); c.f[k].headP=.22f+.04f*(k&1); c.f[k].headY=.25f; c.f[k].fL={.13f,0,.10f}; } out.push_back({"busker",guitar,{tall(c,.89f,.410f)}}); }
  { Style s; s.restR={-.10f,1.42f,.42f};s.restL={.30f,1.44f,.50f}; Clip c=idle(s,4); static const V BO[4]={{-.22f,.02f,.02f},{-.06f,.00f,.0f},{.06f,-.02f,-.02f},{-.06f,.02f,.0f}}; for(int k=0;k<4;k++){ c.f[k].hR=c.f[k].hR+BO[k]; c.f[k].headY=.45f; c.f[k].headP=.18f; c.f[k].roll=.03f*(k&1?1:-1); c.f[k].twist=.05f*(k-1.5f); } out.push_back({"fiddle",violin,{tall(c,.93f,.430f)}}); }
  { Style s; s.restR={-.26f,1.02f,.40f};s.restL={.30f,1.00f,.40f};s.hair=.08f;s.stride=.20f; Clip w=walk(s,"run",8,0,true,true),o=idle(s,4); for(Pose&q:w.f){ q.lean=-.06f; q.twist*=.25f; } for(Pose&q:o.f) q.lean=-.07f; out.push_back({"carry",carry,{tall(o,.875f,.402f),tall(w,.875f,.402f)}}); }
  { Clip c{"idle",{}}; for(int k=0;k<4;k++){ Pose q; q.ph=k/4.f; q.open=1; q.lean=sinf(q.ph*2*PI); c.f.push_back(q); } out.push_back({"afloat",afloat,{c}}); }
  // the doctor of chapter 6 and 7: his hands one on the other in front of him; `reach` holds one out, palm up
  { Style s; s.restR={-.035f,.93f,.235f};s.restL={.045f,.925f,.225f};s.hair=.04f;s.stride=.30f; Clip i=idle(s,4),w=walk(s,"run",8,.05f,true,true); Pose r=rest(s),o=r; o.hR={-.16f,1.12f,.50f};o.lean=.10f;o.headP=.12f; Pose o2=o; o2.hR={-.16f,1.14f,.52f};o2.lean=.12f; Pose n=r; n.headP=.34f;n.lean=.05f;
    out.push_back({"doctor",doctor,{tall(i,.945f,.436f),tall(w,.945f,.436f),tall(keys("reach",{lerp(r,o,.5f),o,o2},{1,1,1}),.945f,.436f),tall(keys("bow",{n},{1}),.945f,.436f)}}); }
  return out;
}

// ---------------------------------------------------------------- rendering
static const int CW=128,CH=112,COLS=16,SS=2,FINE=2; static const float DIST=20; static const float PX=.0262f; static const float FOOT=20; static const float PITCH=.42f;
struct Nrm { unsigned char n[2]; };
static void renderCell(const Model&m,float yaw,float scale,unsigned char*idx,Nrm*nrm){
  const int W=CW*FINE,H=CH*FINE; const float px=PX/FINE,foot=FOOT*FINE;
  V fwd=norm(V{0,-sinf(PITCH),-cosf(PITCH)}),right{1,0,0},up=cross(right,fwd); // camera looks along fwd
  auto toM=[&](V p){ return rotY(p,-yaw)*(1/scale); }; auto dirM=[&](V p){ return rotY(p,-yaw); };
  vector<float> depth(W*H,1e9f),em(W*H,0); vector<int> mat(W*H,-1); vector<V> vn(W*H);
  for(int y=0;y<H;y++) for(int x=0;x<W;x++){
    { float sx=(x+.5f-W*.5f)*px,sy=((H-1-y)+.5f-foot)*px; V om=toM(right*sx+up*(sy*cosf(PITCH))-fwd*4.f),dm=dirM(fwd); float t=0,mn=1e9; for(int i=0;i<60&&t<8/scale;i++){ float d=scene(m,om+dm*t,0); mn=std::min(mn,d); if(d<(scale>1.3f?px/scale:px))break; t+=d*.95f; } if(mn>px*1.6f/scale) continue; }
    int hits=0; int votes[64]={0}; V nsum; float zsum=0;
    for(int s=0;s<SS*SS;s++){ float sx=(x+(s%SS+.5f)/SS-W*.5f)*px, sy=((H-1-y)+(s/SS+.5f)/SS-foot)*px;
      // The sprite plane is upright; stretch by 1/cos so a head-on quad shows true height.
      V o=right*sx+up*(sy*cosf(PITCH))-fwd*4.f; V om=toM(o),dm=dirM(fwd); float t=0; bool hit=false; int mt=0; float tmax=8/scale;
      for(int i=0;i<70&&t<tmax;i++){ float d=scene(m,om+dm*t,&mt); if(d<.0025f){hit=true;break;} t+=d*.9f; }
      if(hit){ hits++; if(mt<64)votes[mt]++; zsum+=t; V p=om+dm*t; const float e=.006f; V n{scene(m,p+V{e,0,0},0)-scene(m,p-V{e,0,0},0),scene(m,p+V{0,e,0},0)-scene(m,p-V{0,e,0},0),scene(m,p+V{0,0,e},0)-scene(m,p-V{0,0,e},0)}; nsum=nsum+rotY(norm(n),yaw); } }
    if(hits*2<SS*SS) continue; int bm=0; for(int i=1;i<64;i++) if(votes[i]>votes[bm]) bm=i; int k=y*W+x;
    V n=norm(nsum); vn[k]=V{dot(n,right),dot(n,up),-dot(n,fwd)}; if(m.mats[bm].soft) vn[k]=norm(mix(vn[k],V{0,.38f,.92f},.65f)); // faces stay readable under a fringe
    depth[k]=zsum/hits; mat[k]=bm; em[k]=m.mats[bm].emit; }
  // Ink: a thin dark line where something passes in front (the outer edge has its cord). Outside: how far the figure is.
  for(int y=0;y<H;y++) for(int x=0;x<W;x++){ int k=y*W+x; if(mat[k]>=0){ int ink=0; if(em[k]<.35f) for(int d=1;d<=FINE;d++) for(int q=0;q<4;q++){ int a=x+(q==0)*d-(q==1)*d,b=y+(q==2)*d-(q==3)*d; if(a<0||b<0||a>=W||b>=H) continue; float d1=depth[b*W+a]; if(d1<1e8f&&depth[k]-d1>.07f) ink=m.mats[mat[k]].soft?1:2; } idx[k]=(unsigned char)(1+mat[k]*3+ink); continue; }
    const int R=4; float best=1e9; for(int b=std::max(0,y-R);b<=std::min(H-1,y+R);b++) for(int a=std::max(0,x-R);a<=std::min(W-1,x+R);a++) if(mat[b*W+a]>=0) best=std::min(best,sqrtf(float((a-x)*(a-x)+(b-y)*(b-y)))-.5f); idx[k]=best<R?(unsigned char)(128+(int)(best*4+.5f)*(int)(DIST/4)):0; }
  vector<V> c(CW*CH); vector<float> e(CW*CH,0); vector<char> on(CW*CH,0);
  for(int y=0;y<CH;y++) for(int x=0;x<CW;x++){ V s; int n=0; float g=0; for(int j=0;j<FINE*FINE;j++){ int k=(y*FINE+j/FINE)*W+x*FINE+j%FINE; if(mat[k]>=0){ s=s+vn[k]; g+=em[k]; n++; } } if(n){ c[y*CW+x]=norm(s); e[y*CW+x]=g/n; on[y*CW+x]=1; } }
  for(int pass=0;pass<3;pass++){ vector<char> o2=on; for(int y=0;y<CH;y++) for(int x=0;x<CW;x++) if(!on[y*CW+x]){ V s; float g=0; int n=0; for(int b=-1;b<=1;b++) for(int a=-1;a<=1;a++){ int u=x+a,v=y+b; if(u<0||v<0||u>=CW||v>=CH||!on[v*CW+u]) continue; s=s+c[v*CW+u]; g+=e[v*CW+u]; n++; } if(n){ c[y*CW+x]=norm(s); e[y*CW+x]=g/n; o2[y*CW+x]=1; } } on=o2; }
  auto q4=[](float v){ return (int)(clampf(v,0,1)*15+.5f); }; auto q3=[](float v){ return std::min(15,(int)(clampf(v,0,1)*7.5f+.5f)*2); };   // the card keeps four bits; the relief is content with three, and the download is a fifth smaller
  for(int k=0;k<CW*CH;k++) nrm[k]=on[k]?Nrm{{(unsigned char)(q3(c[k].x*.5f+.5f)*16+q3(c[k].y*.5f+.5f)),(unsigned char)(17*q4(e[k]))}}:Nrm{{0x88,0}};
}

const int MOST_FRAMES=38;   // 12 rows of 16 cells, 5 directions a pose
int main(int argc,char**argv){
  string outDir=argc>1?argv[1]:"art/solstice"; string only=argc>2?argv[2]:"",some=argc>3?","+string(argv[3])+",":"";   // bake <folder> [sheets] [frames, "0,13,27"]: only these, while one is being modelled
  int threads=std::max(1u,std::thread::hardware_concurrency());
  vector<Actor> all=cast(); string idx="// sprite_index.h — GENERATED by tools/bake/bake.cpp. Do not edit.\n#pragma once\nnamespace sol {\nstruct ClipDef { const char* name; int first, count; };\nstruct SheetDef { const char* name; int frames; float scale; int nclips; ClipDef clips[12]; };\n";
  char buf[512]; snprintf(buf,sizeof buf,"static const int CELL_W=%d, CELL_H=%d, SHEET_COLS=%d, SHEET_DIRS=5;\nstatic const float CELL_PX=%.5ff, CELL_FOOT=%.1ff;\nstatic const SheetDef SHEETS[] = {\n",CW,CH,COLS,PX,FOOT); idx+=buf; string pal="};\n// the colours of each sheet, by material (0xRRGGBB)\nstatic const unsigned int SHEET_PAL[][42] = {\n"; snprintf(buf,sizeof buf,"static const int CELL_FINE=%d; static const float CELL_DIST=%.1ff;\n",FINE,DIST); idx.insert(idx.find("static const SheetDef"),buf);
  string en="enum SheetId {";
  for(Actor&a:all){ int frames=0; string cl; for(Clip&c:a.clips){ snprintf(buf,sizeof buf,"{\"%s\",%d,%d},",c.name.c_str(),frames,(int)c.f.size()); cl+=buf; frames+=(int)c.f.size(); }
    if(frames>MOST_FRAMES){ fprintf(stderr,"%s: %d poses, the game keeps only %d of a sheet (LAYER_H in gfx.cpp)\n",a.name.c_str(),frames,MOST_FRAMES); return 1; }
    snprintf(buf,sizeof buf,"  {\"%s\",%d,%.2ff,%d,{",a.name.c_str(),frames,a.scale,(int)a.clips.size()); idx+=string(buf)+cl+"}},\n"; string U=a.name; for(char&ch:U)ch=toupper(ch); en+=" SH_"+U+","; { Model m; a.dress(m,a.clips[0].f[0]); if(m.mats.size()>42){ fprintf(stderr,"%s: too many colours\n",a.name.c_str()); return 1; } pal+="  {"; for(Mat&q:m.mats){ snprintf(buf,sizeof buf,"0x%02x%02x%02x,",q.r,q.g,q.b); pal+=buf; } pal+="},\n"; }
    if(a.name=="dollb"||a.name=="giantb") continue;   // the same drawing as her sister: the game reads dollr for both (gfxNeedSheet)
    if(!only.empty()&&only.find(a.name)==string::npos) continue;
    int cells=frames*5,rows=(cells+COLS-1)/COLS; int W=CW*COLS,H=rows*CH,FW=W*FINE; vector<unsigned char> C(FW*H*FINE),N(W*H*2,0x88);
    vector<const Pose*> ps; for(Clip&c:a.clips) for(Pose&p:c.f) ps.push_back(&p);
    std::atomic<int> next{0}; vector<std::thread> th; for(int t=0;t<threads;t++) th.emplace_back([&]{ vector<unsigned char> ci(CW*CH*FINE*FINE); vector<Nrm> cn(CW*CH); int i; while((i=next++)<cells){ int f=i/5,d=i%5; if(!some.empty()&&some.find(","+std::to_string(f)+",")==string::npos) continue; Model m; a.dress(m,*ps[f]); renderCell(m,d*PI/4,a.scale,ci.data(),cn.data()); int cx=(i%COLS)*CW,cy=(i/COLS)*CH;
      for(int y=0;y<CH;y++) for(int x=0;x<CW;x++) memcpy(&N[((cy+y)*W+cx+x)*2],cn[y*CW+x].n,2); for(int y=0;y<CH*FINE;y++) memcpy(&C[(cy*FINE+y)*FW+cx*FINE],&ci[y*CW*FINE],CW*FINE); } }); for(auto&t:th)t.join();
    stbi_write_png((outDir+"/"+a.name+"_c.png").c_str(),FW,H*FINE,1,C.data(),FW); stbi_write_png((outDir+"/"+a.name+"_n.png").c_str(),W,H,2,N.data(),W*2); printf("%s: %d frames, %dx%d\n",a.name.c_str(),frames,FW,H*FINE); fflush(stdout); }
  idx+=pal+"};\n"+en+" SH_COUNT };\n}\n"; FILE*f=fopen("src/solstice/sprite_index.h","w"); fputs(idx.c_str(),f); fclose(f); return 0; }
