// carve.cpp - turns a list of simple solids into what a draughtsman needs to know of a form:
// where it is, which way it faces, what throws a shadow on it, where it folds. No colour here: light.py draws.
//   carve scene.txt out.bin        (scene.txt is written by light.py)
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <vector>
#include <algorithm>
#include <atomic>
struct V { float x,y,z; };
static V operator+(V a,V b){return{a.x+b.x,a.y+b.y,a.z+b.z};} static V operator-(V a,V b){return{a.x-b.x,a.y-b.y,a.z-b.z};} static V operator*(V a,float k){return{a.x*k,a.y*k,a.z*k};}
static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;} static float len(V a){return sqrtf(dot(a,a));} static V unit(V a){float l=len(a);return a*(1/(l>1e-9f?l:1));}
struct Prim { char kind; int sub; float k; V c; float R[9]; float p[8]; };   // R: the axes of the solid, by rows
struct Group { int mat, root; float k; int a,b; V c; float r; };             // root: the group it grows out of (-1: none), with a smooth joint of k, from its first primitives only
static std::vector<Prim> P; static std::vector<Group> G; static std::vector<V> L; static float F,CX,CY; static int W,H;
static V in(const Prim&p,V q){ q=q-p.c; return {p.R[0]*q.x+p.R[1]*q.y+p.R[2]*q.z,p.R[3]*q.x+p.R[4]*q.y+p.R[5]*q.z,p.R[6]*q.x+p.R[7]*q.y+p.R[8]*q.z}; }
static float clampf(float x,float a,float b){return x<a?a:x>b?b:x;}
static float prim(const Prim&p,V w){ V q=in(p,w);
 if(p.kind=='C'){ // a bone along y from 0 to h, radii ra..rb, flat: how thick against how wide
  float ra=p.p[0],rb=p.p[1],h=p.p[2],f=p.p[3]; float x=q.x,z=q.z/f; float r=sqrtf(x*x+z*z); float b=(ra-rb)/h,a=sqrtf(fmaxf(0,1-b*b)),k=-b*r+a*q.y; float d; if(k<0) d=sqrtf(r*r+q.y*q.y)-ra; else if(k>a*h) d=sqrtf(r*r+(q.y-h)*(q.y-h))-rb; else d=r*a+q.y*b-ra; return d*(f<1?f:1); }
 if(p.kind=='E'){ V a{q.x/p.p[0],q.y/p.p[1],q.z/p.p[2]}; float k0=len(a); V b{a.x/p.p[0],a.y/p.p[1],a.z/p.p[2]}; float k1=len(b); return k1>1e-6f?k0*(k0-1)/k1:-fminf(p.p[0],fminf(p.p[1],p.p[2])); }
 if(p.kind=='B'){ V d{fabsf(q.x)-p.p[0]+p.p[3],fabsf(q.y)-p.p[1]+p.p[3],fabsf(q.z)-p.p[2]+p.p[3]}; V m{fmaxf(d.x,0),fmaxf(d.y,0),fmaxf(d.z,0)}; return len(m)+fminf(fmaxf(d.x,fmaxf(d.y,d.z)),0)-p.p[3]; }
 if(p.kind=='W'){ // a blade: along y, half width, half thickness at the middle, length, length of the point
  float hw=p.p[0],ht=p.p[1],l=p.p[2],t=p.p[3]; float s=q.y>l-t?clampf((l-q.y)/t,0,1):1; float x=fabsf(q.x),z=fabsf(q.z); float n=1/sqrtf(1/(hw*hw)+1/(ht*ht)); float d=(x/hw+z/ht-s)*n; float e=fmaxf(-q.y,q.y-l); return fmaxf(d,e)*.8f; }
 if(p.kind=='S'){ // a sleeve: along y, radii ra..rb, wall, folds deep, number, twist, hem
  float ra=p.p[0],rb=p.p[1],h=p.p[2],w=p.p[3],fo=p.p[4],n=p.p[5],tw=p.p[6]; float t=clampf(q.y/h,0,1); float an=atan2f(q.x,q.z),r=sqrtf(q.x*q.x+q.z*q.z); float R=ra+(rb-ra)*t+fo*(.35f+.65f*sinf(t*3.14159f))*(sinf(an*n+tw*t*6+sinf(an*2)*.8f)+.4f*sinf(an*(n*1.7f)+3-tw*t*9)); R+=p.p[7]*sinf(t*22+2*sinf(an+1))*(1-t)*.5f; float d=r-R; d=fabsf(d+w)-w; float e=fmaxf(-q.y,q.y-h); return fmaxf(d,e)*.6f; }
 return 1e9f; }
static float smin(float a,float b,float k){ if(k<=0) return a<b?a:b; float h=fmaxf(k-fabsf(a-b),0)/k; return fminf(a,b)-h*h*k*.25f; }
static float grp(const Group&g,V q,int upto=9999){ float d=1e9f; for(int i=g.a;i<g.b&&i<g.a+upto;i++){ float e=prim(P[i],q); if(P[i].sub){ d=-smin(-d,e,P[i].k); } else d=i==g.a?e:smin(d,e,P[i].k); } return d; }
struct Hit{ float d; int g; };
static Hit world(V q){ Hit h{1e9f,-1}; for(size_t i=0;i<G.size();i++){ const Group&g=G[i]; float b=len(q-g.c)-g.r; if(b>h.d||(b>30&&b<h.d&&(h.d=b,h.g=i,true))) continue; float d=grp(g,q); if(g.root>=0){ float e=grp(G[g.root],q),r=grp(g,q,2),s=smin(e,r,g.k); if(s<d){ d=s; if(e<r){ if(d<h.d){h.d=d;h.g=g.root;} continue; } } } if(d<h.d){h.d=d;h.g=i;} } return h; }
static V normal(V q,float e){ V n{0,0,0}; const V k[4]={{1,-1,-1},{-1,-1,1},{-1,1,-1},{1,1,1}}; for(auto&v:k) n=n+v*world(q+v*e).d; return unit(n); }
int main(int c,char**v){ FILE*f=fopen(v[1],"r"); char s[16]; while(fscanf(f,"%15s",s)==1){ if(!strcmp(s,"cam")){ if(fscanf(f,"%d%d%f%f%f",&W,&H,&F,&CX,&CY)!=5) return 1; } else if(!strcmp(s,"light")){ V l; if(fscanf(f,"%f%f%f",&l.x,&l.y,&l.z)!=3) return 1; L.push_back(l); }
  else if(!strcmp(s,"group")){ Group g; if(fscanf(f,"%d%d%f%f%f%f%f",&g.mat,&g.root,&g.k,&g.c.x,&g.c.y,&g.c.z,&g.r)!=7) return 1; g.a=g.b=P.size(); G.push_back(g); }
  else { Prim p{}; p.kind=s[0]; int n=fscanf(f,"%d%f%f%f%f",&p.sub,&p.k,&p.c.x,&p.c.y,&p.c.z); for(float&r:p.R) n+=fscanf(f,"%f",&r); for(float&r:p.p) n+=fscanf(f,"%f",&r); if(n!=22) return 1; P.push_back(p); G.back().b=P.size(); } } fclose(f);
 const int N=9+L.size(); std::vector<float> o((size_t)W*H*N,0.f); std::atomic<int> row{0}; std::vector<std::thread> T;
 for(int t=0;t<4;t++) T.emplace_back([&]{ int y; while((y=row++)<H) for(int x=0;x<W;x++){ V d=unit({(x+.5f-CX)/F,-(y+.5f-CY)/F,1}); float z=0; bool in=false; float far=0; for(auto&g:G){ float b=dot(g.c,d); float m=len(g.c-d*b); if(m<g.r){ in=true; far=fmaxf(far,b+g.r);} } if(!in) continue;
   Hit h{}; bool ok=false; for(int i=0;i<220&&z<far;i++){ h=world(d*z); if(h.d<.02f+z*.00004f){ ok=true; break; } z+=h.d*.9f; } if(!ok) continue; V p=d*z,n=normal(p,.35f); h=world(p); float*q=&o[(size_t)(y*W+x)*N]; q[0]=p.z; q[1]=n.x; q[2]=n.y; q[3]=n.z; q[4]=p.x; q[5]=p.y; q[6]=h.g+1; q[7]=G[h.g].mat; float a=0; for(float e:{2.f,5.f}) a+=clampf(world(p+n*e).d/e,-1,1)*.5f; q[8]=a;
   for(size_t i=0;i<L.size();i++){ V l=L[i]-p; float D=len(l); l=l*(1/D); float s=1; if(dot(l,n)<=0) s=0; else for(float u=1.2f;u<D-6;){ float e=world(p+n*.5f+l*u).d; if(e<.05f){ s=0; break; } u+=fmaxf(e*.9f,.4f); } q[9+i]=s; } } });
 for(auto&t:T) t.join(); f=fopen(v[2],"wb"); int hd[3]={W,H,N}; fwrite(hd,4,3,f); fwrite(o.data(),4,o.size(),f); fclose(f); }
