// bake.cpp — turns signed-distance-field characters into pixel-art sprite sheets.
//
// Each character is a small skeleton (two-bone IK limbs) dressed in rounded
// primitives. Every animation frame is ray-marched from five directions (the
// other three are mirrored at draw time) into a CELL_W x CELL_H cell, as
//   <name>_c.png  colour, alpha = coverage
//   <name>_n.png  view-space normal in RGB, alpha = emission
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
};
static Pose lerp(const Pose&a,const Pose&b,float t){ Pose o; 
  #define L(f) o.f=mix(a.f,b.f,t)
  #define F(f) o.f=mixf(a.f,b.f,t)
  L(root);F(lean);F(twist);F(roll);F(headP);F(headY);L(hR);L(hL);L(fR);L(fL);L(wd);F(cape);F(hair);F(ph);F(glow);F(open); return o; }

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
  m.group(0); for(int s=-1;s<=1;s+=2) m.ell(b.head+b.hx*(s*R*w)+b.hy*(R*y)+b.hz*(R*.86f),{.022f*sz,.034f*sz,.03f},eye,b.hx,b.hy,b.hz); }
static void sword(Model&m,V h,V d,float L,int blade,int guard,float w=.026f){
  V side=norm(cross(d,V{0,1,.01f})); m.group(0); V up=norm(cross(side,d));
  m.box(h+d*(L*.5f+.09f),{L*.5f,w,.010f},.006f,blade,d,up,side); m.box(h+d*.075f,{.016f,.07f,.022f},.008f,guard,d,up,side); m.cap(h-d*.09f,h+d*.06f,.02f,.02f,guard); }

// ---------------------------------------------------------------- characters
typedef std::function<void(Model&,const Pose&)> Dress;

static void clare(Model&m,const Pose&p){ Build bd; Body b=solve(p,bd);
  int skin=m.mat(0xf6cfae,0,true),dress=m.mat(0xf2ead8),gold=m.mat(0xe8b04a),boot=m.mat(0x4a2f2a),cloak=m.mat(0x24407e),trim=m.mat(0xe8b04a),hair=m.mat(0xc8361f),hair2=m.mat(0xe4572a),eye=m.mat(0x2a2a66,0,true),glove=m.mat(0x2b3f74),legm=m.mat(0xcfc6d6),blade=m.mat(0xdff4ff,p.glow*.85f);
  legs(m,b,legm,boot,.058f);
  m.group(.05f); m.cap(b.pelvis+V{0,.10f,0},b.chest,.095f,.125f,dress); m.skirt(b.pelvis+V{0,.06f,0},mix((b.hipR+b.hipL)*.5f,(b.knR+b.knL)*.5f,.72f)-b.cz*.02f,.10f,.205f,dress);
  m.group(0); m.cap(b.pelvis+V{0,.085f,0}+b.cx*-.03f,b.pelvis+V{0,.085f,0}+b.cx*.03f,.108f,.108f,gold);
  arms(m,b,dress,glove,glove,.046f);
  m.group(.05f); strands(m,b,p,b.chest+b.cy*.06f-b.cz*.09f,.15f,6,.78f,.055f,.075f,p.cape,.12f,cloak,trim,.28f,.07f);
  m.group(.03f); m.cap(b.shR+b.cy*.005f-b.cz*.02f,b.shL+b.cy*.005f-b.cz*.02f,.070f,.070f,cloak); m.ell(b.chest+b.cy*.06f+b.cz*.12f,{.032f,.032f,.02f},gold,b.cx,b.cy,b.cz);
  m.group(.02f); m.cap(b.neck-b.cy*.02f,b.head,.05f,.05f,skin); m.ell(b.head,{.150f,.158f,.150f},skin,b.hx,b.hy,b.hz);
  eyes(m,b,.155f,eye,.38f,-.12f);
  m.group(.035f); m.ell(b.head+b.hy*.035f-b.hz*.035f,{.182f,.175f,.168f},hair,b.hx,b.hy,b.hz);
  for(int i=-2;i<=2;i++) m.ell(b.head+b.hx*(i*.062f)+b.hy*(.112f-abs(i)*.012f)+b.hz*(.118f-abs(i)*.022f),{.045f,.052f,.04f},i&1?hair2:hair,b.hx,b.hy,b.hz);
  for(int s=-1;s<=1;s+=2) m.cap(b.head+b.hx*(s*.15f)+b.hy*.03f+b.hz*.05f,b.head+b.hx*(s*.155f)-b.hy*.17f+b.hz*.03f,.04f,.02f,hair2);
  { Pose q=p; Body c=b; c.cx=b.hx;c.cz=b.hz; m.group(.05f); strands(m,c,q,b.head-b.hz*.15f+b.hy*.06f,.07f,3,.80f,.08f,.028f,p.hair,.16f,hair,hair2,.12f,.02f);} 
  m.group(0); m.ell(b.head+b.hy*.075f-b.hz*.17f,{.06f,.04f,.05f},gold,b.hx,b.hy,b.hz);
  sword(m,b.haR,b.wd,.82f,blade,gold);
}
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
static void helper(Model&m,const Pose&p){ Build bd; bd.hip=.60f;bd.spine=.36f;bd.leg=.32f;bd.arm=.27f; Body b=solve(p,bd);
  int wrap=m.mat(0x9aa4b4),wrap2=m.mat(0x5c6678),dark=m.mat(0x22242e),sash=m.mat(0xe06a1c),eye=m.mat(0xfff0b0,.9f);
  legs(m,b,wrap2,wrap,.055f); m.group(.04f); m.cap(b.pelvis,b.chest,.095f,.125f,wrap); m.group(0); m.cap(b.pelvis+V{0,.05f,0}-b.cx*.03f,b.pelvis+V{0,.05f,0}+b.cx*.03f,.108f,.108f,sash);
  arms(m,b,wrap,wrap2,wrap,.05f); m.group(.03f); strands(m,b,p,b.pelvis-b.cz*.1f+V{0,.05f,0},.03f,2,.4f,.035f,.02f,p.cape,.2f,sash,-1,.2f,.02f);
  m.group(.02f); m.ell(b.head,{.145f,.15f,.145f},wrap,b.hx,b.hy,b.hz); m.group(0); m.ell(b.head+b.hy*.01f+b.hz*.03f,{.135f,.035f,.128f},dark,b.hx,b.hy,b.hz); eyes(m,b,.15f,eye,.36f,.06f,.8f);
  for(int s=0;s<2;s++){ V h=s?b.haL:b.haR; m.ell(h,{.075f,.075f,.075f},wrap);} }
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
static void villA(Model&m,const Pose&p){villager(m,p,0);} static void villB(Model&m,const Pose&p){villager(m,p,1);} static void villC(Model&m,const Pose&p){villager(m,p,2);}
// The hooded figure of the dream: Clare's own outline with the light taken out.
static void shadow(Model&m,const Pose&p){ Build bd; Body b=solve(p,bd); int blk=m.mat(0x0c0a16),edge=m.mat(0x1c1a34),blade=m.mat(0xdff4ff,.9f);
  legs(m,b,blk,blk,.058f); m.group(.06f); m.cap(b.pelvis+V{0,.05f,0},b.chest,.12f,.14f,blk); m.skirt(b.pelvis,mix((b.hipR+b.hipL)*.5f,(b.anR+b.anL)*.5f,.7f),.12f,.2f,blk); arms(m,b,blk,blk,blk,.05f); m.group(.05f); strands(m,b,p,b.chest+b.cy*.06f-b.cz*.09f,.15f,6,.82f,.06f,.08f,p.cape,.12f,blk,edge,.28f,.07f);
  m.group(.04f); m.ell(b.head+b.hy*.01f,{.17f,.18f,.17f},blk,b.hx,b.hy,b.hz); m.cap(b.head+b.hy*.1f,b.head+b.hy*.12f-b.hz*.2f,.12f,.04f,edge); sword(m,b.haR,b.wd,.82f,blade,edge); }

// The Seamstress: a sewing machine in the shape of a woman. A spool of thread for a
// skirt, a pincushion for a hat, a needle for an arm, a wound spring for a heart.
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
struct Style { V restR{-.24f,.66f,.10f},restL{.24f,.68f,.06f}; V wd{-.15f,-.55f,.55f}; float hipDrop=0,stride=.30f,cape=.25f,hair=.2f,scale=1; float hs=1; };
static Pose rest(const Style&s){ Pose p; p.hR=s.restR;p.hL=s.restL;p.wd=s.wd;p.cape=s.cape;p.hair=s.hair; p.fR={-.10f,0,-.04f};p.fL={.10f,0,.05f}; return p; }
static Clip idle(const Style&s,int n){ Clip c{"idle",{}}; for(int i=0;i<n;i++){ float t=i/(float)n; Pose p=rest(s); float w=sinf(t*2*PI); p.root.y=-.012f+.010f*w; p.hR.y+=.012f*w; p.hL.y+=.012f*w; p.ph=t; p.cape+=.06f*sinf(t*2*PI+1); c.f.push_back(p);} return c; }
static Clip run(const Style&s,int n,float lean,float capeB,bool carry){ Clip c{"run",{}}; for(int i=0;i<n;i++){ float t=i/(float)n,a=t*2*PI; Pose p=rest(s); float k=s.stride;
    p.fR={-.07f,std::max(0.f,-sinf(a))*.24f*s.hs,k*cosf(a)}; p.fL={.07f,std::max(0.f,sinf(a))*.24f*s.hs,-k*cosf(a)};
    p.root.y=-.035f+.035f*fabsf(sinf(a)); p.lean=lean; p.twist=.22f*cosf(a);
    V hf=s.restL; p.hL={hf.x+.02f,hf.y+.10f+.05f*fabsf(cosf(a)),.22f*cosf(a)+.06f}; if(carry) p.hR=s.restR+V{0,.04f+.02f*sinf(a*2),-.08f*cosf(a)}; else p.hR={-hf.x-.02f,hf.y+.10f+.05f*fabsf(cosf(a)),-.22f*cosf(a)+.06f};
    p.cape=capeB; p.hair=capeB*.95f; p.ph=t; c.f.push_back(p);} return c; }
static Clip keys(const char*n,vector<Pose> k,vector<int> cnt){ Clip c{n,{}}; for(size_t i=0;i<k.size();i++){ int m=i<cnt.size()?cnt[i]:1; for(int j=0;j<m;j++){ float t=j/(float)m; c.f.push_back(i+1<k.size()&&j>0?lerp(k[i],k[i+1],t):k[i]); c.f.back().ph=(float)c.f.size()*.21f; } } return c; }

struct Actor { string name; Dress dress; vector<Clip> clips; float scale=1; };

static vector<Actor> cast(){
  vector<Actor> out;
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
    out.push_back({"clare",clare,{idle(s,6),run(s,8,.24f,.85f,true),keys("slash",{a1,a2,a3,a4},{1,2,1,1}),keys("slash2",{b1,b2,b3,b4},{1,2,1,1}),keys("dash",{d,d2},{1,1}),keys("hurt",{h,h2},{1,1}),keys("kneel",{lerp(r,k,.5f),k,k2},{1,1,1}),keys("vow",{lerp(r,st,.6f),st},{1,1})}});
    out.push_back({"shadow",shadow,{idle(s,6),run(s,8,.2f,.6f,true),keys("slash",{a1,a2,a3,a4},{1,2,1,1}),keys("vow",{lerp(r,st,.6f),st},{1,1})}}); }
  auto soldier=[&](const char*n,Dress dr,Style s,vector<Pose> wu,vector<Pose> hit,float sc,float stride){ s.stride=stride; Pose r=rest(s); Pose h=r;h.lean=-.4f;h.headP=-.3f;h.hR=h.hR+V{-.12f,.12f,0};h.hL=h.hL+V{.14f,.16f,0};h.glow=.45f;h.root.z=-.05f;
    Pose f1=r;f1.root={0,-.38f,-.02f};f1.lean=.3f;f1.headP=.5f;f1.fR={-.12f,0,-.36f};f1.fL={.12f,0,.14f};f1.glow=.7f;f1.hR={-.24f,.36f,.18f};f1.hL={.24f,.36f,.18f}; Pose f2=f1;f2.root.y=-.60f;f2.lean=1.15f;f2.glow=.25f;f2.hR={-.26f,.10f,.42f};f2.hL={.26f,.08f,.40f};f2.fL={.12f,0,-.30f}; Pose f3=f2;f3.root.y=-.66f;f3.lean=1.42f;f3.glow=0;
    vector<int> cw(wu.size(),1); if(wu.size()==2) cw={3,1}; vector<Pose> rec{hit.back(),r};
    out.push_back({n,dr,{idle(s,4),run(s,8,.16f,.5f,true),keys("windup",wu,cw),keys("strike",hit,{1,1,1}),keys("recover",{hit.back(),r},{3}),keys("hurt",{h},{1}),keys("die",{h,f1,f2,f3},{1,1,1,1})},sc}); };
  { Style s; s.restR={-.28f,.64f,.12f};s.wd={-.1f,.35f,.8f}; Pose r=rest(s); Pose w=r;w.twist=-.7f;w.lean=-.05f;w.hR={-.34f,1.22f,-.14f};w.hL={.18f,.90f,.30f};w.wd={-.2f,.8f,-.6f};w.fL={.1f,0,.24f};w.fR={-.12f,0,-.2f}; Pose a=r;a.twist=.3f;a.lean=.42f;a.hR={-.04f,.72f,.50f};a.wd={.1f,-.25f,1};a.hL={.32f,.72f,-.2f};a.fL={.1f,0,.40f};a.fR={-.12f,0,-.3f}; Pose a2=a;a2.twist=.7f;a2.hR={.12f,.54f,.44f};a2.wd={.4f,-.6f,.7f}; soldier("guard",guard,s,{lerp(r,w,.5f),w},{a,a2},1,.28f); }
  { Style s; s.restR={-.25f,.72f,.06f};s.restL={.12f,.80f,.26f};s.wd={.15f,.25f,1}; Pose r=rest(s); Pose w=r;w.twist=-.9f;w.lean=.10f;w.hR={-.30f,.86f,-.34f};w.hL={.10f,.88f,.18f};w.wd={.12f,.02f,1};w.fL={.1f,0,.30f};w.fR={-.12f,0,-.3f};w.root.y=-.08f; Pose a=r;a.twist=.35f;a.lean=.5f;a.hR={-.06f,.80f,.50f};a.hL={.10f,.76f,.40f};a.wd={.02f,-.05f,1};a.fL={.1f,0,.46f};a.fR={-.12f,.02f,-.42f};a.root.y=-.10f; soldier("lancer",lancer,s,{lerp(r,w,.5f),w},{a,a},1,.34f); }
  { Style s; s.restR={-.22f,.70f,.10f};s.restL={.26f,.74f,.20f};s.wd={0,0,1}; Pose r=rest(s); Pose w=r;w.twist=-1.05f;w.hL={.04f,.98f,.50f};w.hR={-.10f,1.0f,-.10f};w.open=1;w.fL={.08f,0,.2f};w.fR={-.1f,0,-.2f}; Pose a=w;a.open=0;a.hR={-.24f,1.02f,-.22f}; Pose a2=a;a2.hL={.10f,.90f,.44f}; soldier("archer",archer,s,{lerp(r,w,.5f),w},{a,a2},1,.26f); }
  { Style s; s.restR={-.36f,.66f,.12f};s.restL={.36f,.66f,.08f};s.wd={-.1f,.5f,.6f}; Pose r=rest(s); Pose w=r;w.lean=-.25f;w.hR={-.16f,1.45f,-.10f};w.hL={.14f,1.40f,-.05f};w.wd={0,.55f,-.8f};w.fL={.16f,0,.2f};w.fR={-.18f,0,-.12f}; Pose a=r;a.lean=.65f;a.hR={-.08f,.50f,.52f};a.hL={.10f,.52f,.48f};a.wd={0,-.55f,.8f};a.fL={.16f,0,.34f};a.fR={-.18f,0,-.24f};a.root.y=-.12f; soldier("brute",brute,s,{lerp(r,w,.5f),w},{a,a},1.22f,.24f); }
  { Style s; s.restR={-.12f,.92f,.24f};s.restL={.12f,.96f,.24f};s.cape=0; Pose r=rest(s); Pose w=r;w.hR={-.42f,1.16f,.12f};w.hL={.42f,1.16f,.12f};w.lean=-.12f;w.headP=-.15f; Pose a=r;a.hR={-.14f,1.02f,.52f};a.hL={.30f,.90f,.02f};a.lean=.14f;a.twist=.4f; soldier("hiri",hiri,s,{lerp(r,w,.5f),w},{a,a},1.08f,.26f); Pose co=r;co.root.y=-.30f;co.lean=.4f;co.headP=-.35f;co.hR={-.14f,.86f,.34f};co.hL={.16f,.88f,.34f};co.fR={-.12f,0,-.3f};co.fL={.12f,0,.2f}; out.back().clips.push_back(keys("cower",{co,lerp(co,r,.1f)},{1,1})); }
  { Style s; s.restR={-.18f,.66f,.24f};s.restL={.18f,.70f,.28f};s.cape=.4f; Pose r=rest(s);r.root.y=-.06f; Pose w=r;w.twist=-.8f;w.hR={-.28f,.80f,-.28f};w.lean=.1f;w.fL={.1f,0,.2f};w.fR={-.1f,0,-.2f}; Pose a=r;a.twist=.6f;a.hR={-.02f,.80f,.56f};a.lean=.35f;a.fL={.1f,0,.3f};a.fR={-.1f,0,-.35f};a.cape=1.2f; soldier("helper",helper,s,{lerp(r,w,.5f),w},{a,a},1,.30f); }
  { Style s; s.restR={-.26f,.80f,.10f};s.restL={.26f,.80f,.10f};s.wd={-.3f,-.3f,.8f};s.cape=.5f;s.hs=1.3f; Pose r=rest(s);r.root.y=-.06f;r.lean=.15f; Pose w=r;w.root.y=-.30f;w.lean=.7f;w.hR={-.34f,.52f,-.30f};w.hL={.34f,.52f,-.30f};w.wd={-.3f,.1f,-1};w.fR={-.1f,0,-.35f};w.fL={.1f,0,.2f};w.headP=-.4f; Pose a=w;a.root.y=-.22f;a.lean=1.0f;a.hR={-.30f,.80f,.45f};a.hL={.30f,.80f,.45f};a.wd={-.4f,0,1};a.fR={-.08f,.12f,-.62f};a.fL={.08f,.06f,-.40f};a.cape=1.6f;a.headP=-.7f; soldier("spirolo",spirolo,s,{lerp(r,w,.5f),w},{a,a},1.05f,.52f); }
  { Style s; s.restR={-.20f,.82f,.14f};s.restL={.20f,.86f,.14f};s.cape=.15f;s.hair=.08f; Pose r=rest(s); Pose w=r;w.hR={-.34f,1.18f,.10f};w.hL={.34f,1.18f,.10f};w.lean=-.08f; Pose a=r;a.hR={-.10f,1.12f,.50f};a.hL={.26f,.84f,.06f};a.lean=.08f;a.twist=.3f;a.cape=.5f;a.hair=.4f; s.stride=.14f; soldier("desiris",desiris,s,{lerp(r,w,.5f),w},{a,a},1.02f,.14f); }
  for(int i=0;i<2;i++){ Style s; s.restR={-.16f,.54f,.18f};s.restL={.16f,.54f,.18f};s.cape=0;s.hs=.6f; Pose r=rest(s); Pose w=r;w.hR={-.20f,.92f,.10f};w.hL={.20f,.92f,.10f};w.lean=-.15f; Pose a=r;a.hR={-.10f,.62f,.40f};a.hL={.10f,.62f,.40f};a.lean=.35f; soldier(i?"dollb":"dollr",i?Dress(dollB):Dress(dollR),s,{lerp(r,w,.5f),w},{a,a},1,.16f); Pose g=r;g.hR={-.03f,.70f,.22f};g.headP=.15f;g.root.y=-.02f; Pose g2=g;g2.root.y=.015f;g2.headP=.28f;g2.headY=.2f; Pose pt=r;pt.hR={-.10f,.72f,.40f}; out.back().clips.push_back(keys("giggle",{g,g2},{1,1})); out.back().clips.push_back(keys("point",{pt},{1})); }
  { Style s; s.restR={-.24f,.74f,.10f};s.restL={.22f,.80f,.18f};s.cape=.3f; Pose r=rest(s); Pose w=r;w.hR={-.36f,1.22f,.10f};w.hL={.30f,1.0f,.20f};w.lean=-.1f;w.twist=-.4f; Pose a=r;a.hR={-.06f,.96f,.52f};a.hL={.30f,.72f,-.1f};a.lean=.25f;a.twist=.5f;a.cape=1; soldier("amblico",amblico,s,{lerp(r,w,.5f),w},{a,a},1.02f,.30f); }
  { Style s; s.restR={-.30f,.76f,.12f};s.restL={.30f,.78f,.06f};s.wd={-.12f,-.75f,.35f};s.cape=.2f; Pose r=rest(s); Pose w=r;w.twist=-.75f;w.hR={-.36f,1.30f,-.12f};w.hL={.18f,.96f,.30f};w.wd={-.2f,.9f,-.45f};w.fL={.1f,0,.24f};w.fR={-.12f,0,-.2f}; Pose a=r;a.twist=.4f;a.lean=.35f;a.hR={-.02f,.88f,.54f};a.wd={.1f,-.12f,1};a.hL={.34f,.80f,-.2f};a.fL={.1f,0,.42f};a.fR={-.12f,0,-.3f};a.cape=1; Pose a2=a;a2.twist=.9f;a2.hR={.22f,.70f,.42f};a2.wd={.8f,-.4f,.5f}; soldier("king",king,s,{lerp(r,w,.5f),w},{a,a2},1.10f,.28f); Pose k=r;k.root={0,-.42f,0};k.lean=.28f;k.headP=.1f;k.fR={-.12f,0,-.4f};k.fL={.12f,0,.2f};k.hR={-.24f,.46f,.34f};k.wd={0,-.9f,.1f}; out.back().clips.push_back(keys("kneel",{k},{1})); }
  int vi=0; for(Dress d:{Dress(villA),Dress(villB),Dress(villC)}){ Style s; float k=vi==2?.66f:1; s.restR={-.22f*k,.86f*k,.26f*k};s.restL={.22f,.66f*k,.08f}; out.push_back({string("vill")+char('a'+vi),d,{idle(s,4)}}); vi++; }
  { Style s; s.restR={-.30f,.84f,.16f};s.restL={.28f,.92f,.20f};s.wd={-.35f,-.45f,.75f}; Pose r=rest(s); vector<Pose> id; for(int i=0;i<4;i++){ Pose q=r; q.ph=i/4.f*.5f; q.hR.y+=(i&1)?.035f:0; q.hL.y+=(i&1)?0:.035f; q.headY=(i&2)?.10f:-.10f; id.push_back(q); }
    Pose w=r;w.twist=-.55f;w.lean=-.10f;w.hR={-.38f,1.18f,-.20f};w.hL={.14f,1.02f,.34f};w.wd={.1f,.05f,1}; Pose a=r;a.twist=.35f;a.lean=.45f;a.root.z=.08f;a.hR={-.06f,.96f,.60f};a.wd={.03f,-.05f,1};a.hL={.36f,.90f,-.24f}; Pose st=r;st.lean=-.22f;st.headP=-.25f;st.hR={-.50f,.78f,-.02f};st.hL={.50f,.80f,-.02f};st.wd={-.9f,-.25f,.2f};st.open=1; Pose h=st;h.lean=-.45f;h.headP=-.45f; Pose h0=lerp(r,st,.5f);
    Pose d1=st;d1.lean=.35f;d1.headP=.5f;d1.hR={-.34f,.44f,.20f};d1.hL={.34f,.44f,.20f}; Pose d2=d1;d2.lean=.95f;d2.root.y=-.12f;d2.headP=.9f;d2.open=.6f; Pose d3=d2;d3.lean=1.35f;d3.root.y=-.22f;d3.open=0; vector<Pose> op; for(int i=0;i<4;i++){ Pose q=st; q.lean+=(i&1)*.03f; q.ph=i*.25f; op.push_back(q); }
    out.push_back({"seam",seam,{keys("idle",id,{1,1,1,1}),keys("windup",{lerp(r,w,.35f),lerp(r,w,.7f),w,w},{1,1,1,1}),keys("strike",{a,a},{1,1}),keys("recover",{a,lerp(a,r,.4f),lerp(a,r,.8f),r},{1,1,1,1}),keys("hurt",{h},{1}),keys("open",op,{1,1,1,1}),keys("die",{h,d1,d2,d3},{1,1,1,1})},1.16f}); }
  return out;
}

// ---------------------------------------------------------------- rendering
static const int CW=128,CH=112,COLS=16,SS=3; static const float PX=.0262f; static const float FOOT=20; static const float PITCH=.42f;
struct Px { unsigned char c[4],n[4]; };
static void renderCell(const Model&m,float yaw,float scale,Px*out,int W,int H,float px,float foot,float pitch,V lookOff={0,0,0}){
  V fwd=norm(V{0,-sinf(pitch),-cosf(pitch)}),right{1,0,0},up=cross(right,fwd); // camera looks along fwd
  auto toM=[&](V p){ return rotY(p,-yaw)*(1/scale)+lookOff; }; auto dirM=[&](V p){ return rotY(p,-yaw); };
  vector<float> depth(W*H,1e9f); vector<char> softm(W*H,0);
  for(int y=0;y<H;y++) for(int x=0;x<W;x++){
    { float sx=(x+.5f-W*.5f)*px,sy=((H-1-y)+.5f-foot)*px; V om=toM(right*sx+up*(sy*cosf(pitch))-fwd*4.f),dm=dirM(fwd); float t=0,mn=1e9; for(int i=0;i<60&&t<8/scale;i++){ float d=scene(m,om+dm*t,0); mn=std::min(mn,d); if(d<px)break; t+=d*.95f; } if(mn>px*1.6f/scale){ memset(&out[y*W+x],0,sizeof(Px)); continue; } }
    int hits=0; int votes[64]={0}; V nsum; float zsum=0; int mats[SS*SS],nm=0;
    for(int s=0;s<SS*SS;s++){ float sx=(x+(s%SS+.5f)/SS-W*.5f)*px, sy=((H-1-y)+(s/SS+.5f)/SS-foot)*px;
      // The sprite plane is upright; stretch by 1/cos so a head-on quad shows true height.
      V o=right*sx+up*(sy*cosf(pitch))-fwd*4.f; V om=toM(o),dm=dirM(fwd); float t=0; bool hit=false; int mt=0; float tmax=8/scale;
      for(int i=0;i<70&&t<tmax;i++){ float d=scene(m,om+dm*t,&mt); if(d<.0025f){hit=true;break;} t+=d*.9f; }
      if(hit){ hits++; mats[nm++]=mt; if(mt<64)votes[mt]++; zsum+=t; V p=om+dm*t; const float e=.006f; V n{scene(m,p+V{e,0,0},0)-scene(m,p-V{e,0,0},0),scene(m,p+V{0,e,0},0)-scene(m,p-V{0,e,0},0),scene(m,p+V{0,0,e},0)-scene(m,p-V{0,0,e},0)}; n=rotY(norm(n),yaw); nsum=nsum+n; } }
    Px&q=out[y*W+x]; memset(&q,0,sizeof q); if(hits*2<SS*SS) continue; int bm=0; for(int i=1;i<64;i++) if(votes[i]>votes[bm]) bm=i;
    V n=norm(nsum); V vn{dot(n,right),dot(n,up),-dot(n,fwd)}; if(m.mats[bm].soft) vn=norm(mix(vn,V{0,.38f,.92f},.65f)); // faces stay readable under a fringe
    depth[y*W+x]=zsum/hits; const Mat&mt=m.mats[bm]; softm[y*W+x]=mt.soft;
    q.c[0]=mt.r;q.c[1]=mt.g;q.c[2]=mt.b;q.c[3]=255; q.n[0]=(unsigned char)(clampf(vn.x*.5f+.5f,0,1)*255);q.n[1]=(unsigned char)(clampf(vn.y*.5f+.5f,0,1)*255);q.n[2]=(unsigned char)(clampf(vn.z*.5f+.5f,0,1)*255);q.n[3]=(unsigned char)(clampf(mt.emit,0,1)*255); }
  // Ink: darken pixels that sit just behind a nearer edge, and the outer rim.
  vector<Px> src(out,out+W*H);
  for(int y=0;y<H;y++) for(int x=0;x<W;x++){ Px&q=out[y*W+x]; if(!q.c[3]||q.n[3]>90) continue; float d0=depth[y*W+x]; float k=1; const int dx[4]={1,-1,0,0},dy[4]={0,0,1,-1};
    for(int i=0;i<4;i++){ int a=x+dx[i],b=y+dy[i]; if(a<0||b<0||a>=W||b>=H) continue; float d1=depth[b*W+a]; if(d1>1e8f) k=std::min(k,.62f); else if(d0-d1>.07f) k=std::min(k,softm[y*W+x]?.90f:.68f);} 
    if(k<1) for(int c=0;c<3;c++) q.c[c]=(unsigned char)(q.c[c]*k); }
}

int main(int argc,char**argv){
  string outDir=argc>1?argv[1]:"art/solstice"; string only=argc>2?argv[2]:""; int threads=std::max(1u,std::thread::hardware_concurrency());
  vector<Actor> all=cast(); string idx="// sprite_index.h — GENERATED by tools/bake/bake.cpp. Do not edit.\n#pragma once\nnamespace sol {\nstruct ClipDef { const char* name; int first, count; };\nstruct SheetDef { const char* name; int frames; float scale; int nclips; ClipDef clips[12]; };\n";
  char buf[512]; snprintf(buf,sizeof buf,"static const int CELL_W=%d, CELL_H=%d, SHEET_COLS=%d, SHEET_DIRS=5;\nstatic const float CELL_PX=%.5ff, CELL_FOOT=%.1ff;\nstatic const SheetDef SHEETS[] = {\n",CW,CH,COLS,PX,FOOT); idx+=buf;
  string en="enum SheetId {";
  for(Actor&a:all){ int frames=0; string cl; for(Clip&c:a.clips){ snprintf(buf,sizeof buf,"{\"%s\",%d,%d},",c.name.c_str(),frames,(int)c.f.size()); cl+=buf; frames+=(int)c.f.size(); }
    snprintf(buf,sizeof buf,"  {\"%s\",%d,%.2ff,%d,{",a.name.c_str(),frames,a.scale,(int)a.clips.size()); idx+=string(buf)+cl+"}},\n"; string U=a.name; for(char&ch:U)ch=toupper(ch); en+=" SH_"+U+",";
    if(!only.empty()&&only.find(a.name)==string::npos) continue;
    int cells=frames*5,rows=(cells+COLS-1)/COLS; int W=CW*COLS,H=rows*CH; vector<unsigned char> C(W*H*4),N(W*H*4);
    vector<const Pose*> ps; for(Clip&c:a.clips) for(Pose&p:c.f) ps.push_back(&p);
    std::atomic<int> next{0}; vector<std::thread> th; for(int t=0;t<threads;t++) th.emplace_back([&]{ vector<Px> cell(CW*CH); int i; while((i=next++)<cells){ int f=i/5,d=i%5; Model m; a.dress(m,*ps[f]); renderCell(m,d*PI/4,a.scale,cell.data(),CW,CH,PX,FOOT,PITCH); int cx=(i%COLS)*CW,cy=(i/COLS)*CH; for(int y=0;y<CH;y++) for(int x=0;x<CW;x++){ memcpy(&C[((cy+y)*W+cx+x)*4],cell[y*CW+x].c,4); memcpy(&N[((cy+y)*W+cx+x)*4],cell[y*CW+x].n,4);} } }); for(auto&t:th)t.join();
    stbi_write_png((outDir+"/"+a.name+"_c.png").c_str(),W,H,4,C.data(),W*4); stbi_write_png((outDir+"/"+a.name+"_n.png").c_str(),W,H,4,N.data(),W*4); printf("%s: %d frames, %dx%d\n",a.name.c_str(),frames,W,H); fflush(stdout); }
  idx+="};\n"+en+" SH_COUNT };\n}\n"; FILE*f=fopen("src/solstice/sprite_index.h","w"); fputs(idx.c_str(),f); fclose(f); return 0; }
