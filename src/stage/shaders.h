// shaders.h — GLSL of the stage renderer. One source for GL 3.3 and WebGL 2;
// gfx.cpp prepends the version line.
//
// The world is EMBROIDERED. Every surface is laid in silk: a fragment finds the
// stitch it belongs to (stitch()), is coloured and lit as one with that stitch,
// and then shaded as a round thread with a silk highlight running across it.
// Around uSew.xy the cloth is sewn; further out only the pattern is there —
// white sashiko on indigo — because that part of the world has not happened yet.
#pragma once
namespace st {

static const char* GLSL_COMMON = R"(
#define PI 3.14159265
float h21(vec2 p){ vec3 q=fract(vec3(p.xyx)*.1031); q+=dot(q,q.yzx+33.33); return fract((q.x+q.y)*q.z); }
vec2 h22(vec2 p){ vec3 q=fract(vec3(p.xyx)*vec3(.1031,.1030,.0973)); q+=dot(q,q.yzx+33.33); return fract((q.xx+q.yz)*q.zy); }
float vn(vec2 p){ vec2 i=floor(p),f=fract(p); f=f*f*(3.-2.*f); return mix(mix(h21(i),h21(i+vec2(1,0)),f.x),mix(h21(i+vec2(0,1)),h21(i+vec2(1,1)),f.x),f.y); }
float fbm(vec2 p){ return vn(p)*.5+vn(p*2.03+7.)*.25+vn(p*4.1+3.)*.125+vn(p*8.2)*.0625; }
// Patches of cloth. Seeds stay near the middle of their cell, so the four nearest cells are enough.
vec3 vor(vec2 p){ p-=.5; vec2 i=floor(p),f=fract(p); float a=8.,b=8.; vec2 id=vec2(0); for(int y=0;y<=1;y++)for(int x=0;x<=1;x++){ vec2 g=vec2(x,y); vec2 o=(h22(i+g)-.5)*.62; float d=length(g+o-f); if(d<a){b=a;a=d;id=i+g;} else if(d<b)b=d; } return vec3(a,b-a,h21(id)); }
)";

// One lane of thread per row, broken into stitches of length L, rows out of step.
// Returns x: across the thread -1..1, y: along the stitch 0..1.
static const char* GLSL_STITCH = R"(
const vec3 CLOTH=vec3(.0085,.0125,.040); const vec3 CHALK=vec3(.62,.70,.86); const vec3 GOLD=vec3(1.,.62,.20);
vec2 stitch(vec2 uv,float a,float w,float L,out vec2 c,out vec2 T,out float id){ T=vec2(cos(a),sin(a)); vec2 B=vec2(-T.y,T.x); vec2 p=vec2(dot(uv,T),dot(uv,B)); float r=floor(p.y/w); float o=h21(vec2(r,17.+floor(a*8.)))*L; float k=floor((p.x+o)/L); id=h21(vec2(k+3.,r+a*5.)); float x=fract(p.y/w)*2.-1.,y=fract((p.x+o)/L); c=uv+T*((.5-y)*L)-B*(x*.5*w); return vec2(x,y); }
// Stitches laid in rounds about C.
vec2 rounds(vec2 uv,vec2 C,float w,float L,out vec2 c,out vec2 T,out float id){ vec2 d=uv-C; float l=length(d),r=floor(l/w),R=(r+.5)*w; float n=max(3.,floor(6.2832*R/L)); float o=h21(vec2(r,23.)); float s=(atan(d.y,d.x)/6.2832+.5)*n+o; float i=floor(s); id=h21(vec2(mod(i,n)+3.,r)); float a=((i+.5-o)/n-.5)*6.2832; T=vec2(-sin(a),cos(a)); c=C+R*vec2(cos(a),sin(a)); return vec2(1.-fract(l/w)*2.,fract(s)); }
// French knots, packed: x = out from the middle of the knot, y = round it.
vec2 knots(vec2 uv,float s,out vec2 c,out vec2 T,out float id){ vec2 p=uv/s; float r=floor(p.y); p.x+=.5*mod(r,2.); vec2 i=vec2(floor(p.x),r); id=h21(i+19.); vec2 o=(h22(i)-.5)*.22; vec2 d=fract(p)-.5-o; float l=length(d)/(.40+.10*id); vec2 B=d/max(length(d),.001); T=vec2(B.y,-B.x); c=uv-d*s; return vec2(min(l,1.),fract(atan(d.y,d.x)/6.2832+id)); }
// Hexagons cut in three lozenges ("tumbling blocks"). xy = place in the hexagon, z = which lozenge, w = its hexagon.
vec4 blocks(vec2 p){ const vec2 s=vec2(1.,1.7320508); vec4 h=floor(vec4(p,p-vec2(.5,1.))/s.xyxy)+.5; vec2 a=p-h.xy*s,b=p-(h.zw+.5)*s; bool A=dot(a,a)<dot(b,b); vec2 l=A?a:b; return vec4(l,floor(mod(atan(l.y,l.x)/6.2832+.25,1.)*3.),h21(A?h.xy:h.zw+.37)); }
float blockEdge(vec4 b){ vec2 q=abs(b.xy); float e=.5-max(q.x,q.x*.5+q.y*.8660254); float a=(b.z/3.-.25)*6.2832,a2=a+2.0944; return min(e,min(abs(b.x*sin(a)-b.y*cos(a)),abs(b.x*sin(a2)-b.y*cos(a2)))); }
// Each place has its own sashiko: 2 linked rings (shippo), 3 waves (seigaiha), 4 lozenges, 5 blocks, else hemp leaf.
vec2 asanoha(vec2 p);
vec2 sashiko(vec2 p,int h){
  if(h==2){ p*=1.4; vec2 q=fract(p)-.5; float m=mod(floor(p.x)+floor(p.y),2.); vec2 e=9.*vec2(1); for(int i=0;i<4;i++){ vec2 g=vec2(i&1,i>>1)-.5; vec2 v=q-g; if(mod(m+float((i&1)+(i>>1)),2.)<.5){ float d=abs(length(v)-1.); if(d<e.x) e=vec2(d,atan(v.y,v.x)+3.2); } } return e; }
  if(h==3){ p*=1.25; float r0=floor(p.y*2.); for(int j=2;j>=-1;j--){ float r=r0-float(j)+0.; vec2 v=vec2(mod(p.x+mod(r,2.)*1.,2.)-1.,p.y-r*.5+.5); float l=length(v); if(l<1.) { float d=min(abs(l-.97),min(abs(l-.66),abs(l-.35))); return vec2(d,atan(v.y,v.x)*l+3.2); } } return vec2(9.); }
  if(h==4){ vec2 q=abs(fract(p*vec2(.9,.52))-.5); float d=q.x+q.y; float a=abs(d-.5),b=abs(d-.30),c=abs(d-.12); return vec2(min(a,min(b,c))*.85,(q.x-q.y)*1.2+3.); }
  if(h==5){ vec4 b=blocks(p*.9); return vec2(blockEdge(b),b.x*.8+b.y*1.1+3.); }
  return asanoha(p); }
// Sashiko hemp-leaf pattern: x = distance to the nearest line, y = along it.
vec2 asanoha(vec2 p){ vec2 g=vec2(p.x-p.y*.57735,p.y*1.15470); vec2 f=fract(g); vec3 b=f.x+f.y<1.?vec3(1.-f.x-f.y,f.x,f.y):vec3(f.x+f.y-1.,1.-f.x,1.-f.y); float mn=min(b.x,min(b.y,b.z)),mx=max(b.x,max(b.y,b.z)); float md=1.-mn-mx; float e=mn*.866,h=(md-mn)*.5; return e<h?vec2(e,mx):vec2(h,mx*.866); }
vec3 cloth(vec2 uv,float px){ vec2 w=uv/ .022; vec2 f=fract(w)-.5; float over=mod(floor(w.x)+floor(w.y),2.); float t=over>.5?1.-abs(f.x)*1.5:1.-abs(f.y)*1.5; float k=smoothstep(.030,.008,px); return CLOTH*(mix(.75,.40+.75*t,k)+.35*vn(uv*1.3)); }
)";

// Shared lighting: moon with a soft shadow, hemisphere ambient, point lights.
static const char* GLSL_LIGHT = R"(
uniform highp sampler2DShadow uShadow; uniform mat4 uShadowM; uniform vec3 uMoonDir,uMoonCol,uAmbUp,uAmbDown,uEye;
uniform vec4 uLP[24]; uniform vec4 uLC[24]; uniform int uLN; uniform float uTime,uSight; uniform vec3 uFogCol; uniform vec3 uFog; uniform vec4 uHer;
float moonShadow(vec3 p){ vec4 s=uShadowM*vec4(p,1); vec3 c=s.xyz*.5+.5; if(c.x<0.||c.y<0.||c.x>1.||c.y>1.||c.z>1.) return 1.; float r=0.; float t=1./2048.; for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++) r+=texture(uShadow,vec3(c.xy+vec2(x,y)*t*1.2,c.z-.0012)); return r/9.; }
vec3 pointLights(vec3 p,vec3 n,float wrap){ vec3 s=vec3(0); for(int i=0;i<uLN;i++){ vec3 d=uLP[i].xyz-p; float r=uLP[i].w; float l2=dot(d,d); if(l2>r*r) continue; float l=sqrt(l2); float a=1.-l/r; a=a*a/(1.+l2*.35); float k=max(0.,(dot(n,d/max(l,.001))+wrap)/(1.+wrap)); s+=uLC[i].rgb*(a*k); } return s; }
// The same lamps on a silk thread lying along T: xyz light, and a highlight.
void silkLights(vec3 p,vec3 n,vec3 T,vec3 V,float wrap,out vec3 D,out vec3 S){ D=vec3(0);S=vec3(0); for(int i=0;i<uLN;i++){ vec3 d=uLP[i].xyz-p; float r=uLP[i].w; float l2=dot(d,d); if(l2>r*r) continue; float l=sqrt(l2); d/=max(l,.001); float a=1.-l/r; a=a*a/(1.+l2*.35); float k=max(0.,(dot(n,d)+wrap)/(1.+wrap)); D+=uLC[i].rgb*(a*k); float th=dot(T,normalize(d+V)); S+=uLC[i].rgb*(a*pow(max(0.,1.-th*th),26.)*smoothstep(-.1,.4,dot(n,d))); } }
// uHer: where Clare stands (x, z), how far her light goes, how black it is beyond. What a lamp lights is still seen.
vec3 fogged(vec3 c,vec3 p){ float L=length(p-uEye); float h=exp(-max(0.,p.y)*uFog.y); float f=1.-exp(-uFog.x*L*(.35+.65*h)); c=mix(c,uFogCol,clamp(f,0.,1.)); if(uHer.w<=0.) return c;
 float d=length(p.xz-uHer.xy)+max(0.,p.y-2.2)*.8,k=uHer.w*smoothstep(uHer.z*.75,uHer.z*2.1,d),m=max(c.r,max(c.g,c.b)); return c*(1.-k*(1.-.75*smoothstep(.10,.55,m))); }
vec3 sighted(vec3 c){ float g=dot(c,vec3(.25,.6,.15)); return mix(c,vec3(.30,.34,.72)*g*.55,uSight); }
)";

// The ground bends away from Clare, as on a small planet (or, k < 0, rises round her as in a bowl). Only the picture: xy where she stands, z how
// much, w how far from her it is still flat. Far away the slope stays the same, so that mountains do not sink out of sight.
#define BENT R"(uniform vec4 uBend; vec4 bent(vec4 w){ float d=max(0.,length(w.xz-uBend.xy)-uBend.w); w.y-=uBend.z*d*d/(1.+d/90.); return w; }
)"
static const char* VS_MESH = BENT R"(
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec4 aC; layout(location=3) in vec4 aM;
uniform mat4 uVP,uM; uniform float uT; uniform vec2 uWind; uniform float uFlip;
uniform sampler2D uTrod; uniform vec4 uCrop;   // a field (M_CROP): what has been trodden, in the same picture as the footprints; Clare, 1 / its span, how hard the wind blows
float trod(vec2 p){ return clamp(textureLod(uTrod,p*uCrop.z,0.).r*3.2,0.,1.); }
out vec3 vP,vN,vL; out vec4 vC; flat out vec4 vM; invariant gl_Position;
void main(){ vec3 l=aP; vec4 w=uM*vec4(aP,1.); float s=aM.z*4.,mt=floor(aM.x*255.+.5); vec3 lit=vec3(1.);
 if(mt>26.5){ mt=3.; float h=s,k=h*h*.55; s=0.; vec2 r=w.xz; float g=sin(dot(r,vec2(.120,.055))-uT*1.45+1.5*sin(r.y*.050+uT*.21))*.5+.5; g=g*g*(.60+.40*sin(dot(r,vec2(-.27,.21))+uT*.8))*uCrop.w;   // the wind goes over it in long waves
  float t=0.; vec2 away=vec2(0.); vec2 q=abs(r-uCrop.xy); if(max(q.x,q.y)<20.5){ t=trod(r); const float E=.42; away=vec2(trod(r+vec2(E,0.))-trod(r-vec2(E,0.)),trod(r+vec2(0.,E))-trod(r-vec2(0.,E))); }
  float a=2.6*sin(r.x*.55+1.3)+2.3*sin(r.y*.47)+1.1*sin(r.x*.31-r.y*.83); vec2 lean=vec2(.88,.47)*(.05+.40*g)+.030*vec2(sin(uT*5.1+r.x*3.),cos(uT*4.3+r.y*3.)); lean=lean*(1.-t)-away*.50;
  w.xz+=lean*k+vec2(cos(a),sin(a))*h*.42*t; w.y-=k*dot(lean,lean)*.8+h*.88*t; lit=vec3(1.+.55*g-.10*t)*vec3(1.+.12*g,1.,1.); } float ph=w.x*.7+w.z*.9; w.x+=s*uWind.x*(sin(uT*1.3+ph)*.5+.6+sin(uT*3.7+ph*2.1)*.18); w.z+=s*uWind.y*(cos(uT*1.1+ph)*.5+.4); w.y+=s*.12*sin(uT*2.3+ph);
 vP=w.xyz; vN=mat3(uM)*aN; vL=l; vC=vec4(aC.rgb*lit,aC.a); vM=vec4(mt,aM.y,aM.z,aM.w); if(uFlip>0.) w.y=-w.y; gl_Position=uVP*bent(w); }
)";
static const char* FS_DEPTH = R"(void main(){} )";
// Depth first, but only where every stitch is certainly in place: there the costly
// embroidery shader then runs once per pixel instead of once per layer.
static const char* FS_SEWN = R"(
in vec3 vP; uniform vec4 uSew; uniform float uUnpick; uniform vec3 uEye;
uniform vec4 uGauze; // xyz: Clare, w: 1 when what hides her comes undone to a few threads
bool gauze(vec3 P,vec3 E,float grow){ if(uGauze.w<.5||P.y<uGauze.y+.45) return false; vec3 d=uGauze.xyz+vec3(0.,1.05,0.)-E; float L=length(d); d/=L; float u=dot(P-E,d); if(u>L-.75) return false; float r=length(P-E-d*u)-grow; return r<.72||(r<1.0&&fract(P.y*7.+P.x*.6)>.30); }
void main(){ if(gauze(vP,uEye,.08)||uSew.w<1.||length(vP.xz-uSew.xy)>uSew.z-6.5||vP.z>uUnpick-3.) discard; } )";

static const char* FS_MESH = R"(
uniform float uReal;
in vec3 vP,vN,vL; in vec4 vC; flat in vec4 vM; layout(location=0) out vec4 o;
uniform vec4 uTint,uSew; uniform float uUnpick,uLit; uniform sampler2D uSnow,uMirror; uniform vec4 uSnowR; uniform vec3 uSnowCol; uniform vec2 uRes; uniform float uMirrorK,uFlip; uniform vec3 uSkyHor;
float snowH(vec2 p){ return texture(uSnow,p*uSnowR.x).r; }
uniform vec4 uGauze; // xyz: Clare, w: 1 when what hides her comes undone to a few threads
bool gauze(vec3 P,vec3 E,float grow){ if(uGauze.w<.5||P.y<uGauze.y+.45) return false; vec3 d=uGauze.xyz+vec3(0.,1.05,0.)-E; float L=length(d); d/=L; float u=dot(P-E,d); if(u>L-.75) return false; float r=length(P-E-d*u)-grow; return r<.72||(r<1.0&&fract(P.y*7.+P.x*.6)>.30); }
void main(){
  if(uReal>.5&&(int(vM.x)==24||!torn(vP,uSew))) discard; float SEWN=uReal>.5?clamp(uSew.w*2.6-.1,0.,1.):uSew.w;
  if(uReal<.5&&uFlip<.5&&gauze(vP,uEye,0.)) discard;
  if(uFlip>0.&&vP.y<.012) discard;   // the ice itself is not in its own image: it would hide everything
  vec3 ey=uEye; if(uFlip>0.) ey.y=-ey.y; vec3 g=normalize(cross(dFdx(vP),dFdy(vP))); if(dot(g,ey-vP)<0.) g=-g; vec3 n=normalize(vN); if(dot(n,g)<0.) n=-n; int m=int(vM.x); bool ground=m==5||m==6||m==9||m==10||m==12||m==13||m==21;
  // the plane the thread lies in
  vec3 ag=abs(g); vec3 U=vec3(1,0,0),W=vec3(0,1,0); if(ground||ag.y>.72) W=vec3(0,0,1); else if(ag.x>ag.z) U=vec3(0,0,1);
  vec3 q=ground?vP:vL; vec2 uv=vec2(dot(q,U),dot(q,W)); float px=length(fwidth(uv))*.7; float dist=length(vP-uEye);
  float w=.052*exp2(floor(clamp(log2(dist/13.),0.,3.)+.5)); float L=w*6.5,ang=.35; float edge=1.; float pid=0.; int hand=int(vM.w*255.+.5),way=0; vec2 C0=vec2(0); float furrow=1.,path=0.; vec3 alb=vC.rgb*vC.rgb; vec3 thread=alb; float em=vM.y*4.,metal=0.,sheen=1.;
  // each material is a way of filling a shape
  if(m==5){ // snow: `way` 0 long-and-short, 1 in rounds, 2 knots, 3 plain rows
    way=0; vec2 cen=vec2(uv.x<0.?-5.6:5.6,uv.y<0.?-4.2:4.);
    if(hand==2&&abs(uv.x)<11.1&&uv.y>-9.9&&uv.y<12.){ // a raked court: rounds about the pillars and the ring, straight furrows between
      float r1=length(uv-cen),r0=length(uv-vec2(0,-.2)); C0=r1<2.7?cen:vec2(0,-.2); float r=min(r1-2.7,r0-3.3); way=r<0.?1:3; float f=r<0.?(r1<2.7?r1:r0):uv.y+.12*sin(uv.x*.9); furrow=mix(.70,1.08,.5+.5*cos(f*6.2832/.45)); pid=way==1?(r1<2.7?.2:.62):.33; ang=0.; L=w*9.; edge=mix(.5,1.,smoothstep(.0,.05,abs(r))); }
    else if(hand==4){ // broken glass: straight shards, the same on both sides of a fold
      vec3 v=vor(vec2(abs(uv.x),uv.y)*.36+3.); pid=v.z; float sg=uv.x<0.?-1.:1.; ang=(floor(v.z*7.)*PI/7.+.2)*sg; if(max(abs(uv.x),abs(uv.y))>8.4&&fract(v.z*17.)>.45) ang+=(fract(dot(uv,vec2(-sin(ang),cos(ang)))/(w*7.))>.5?.55:-.55); L=w*(8.+7.*fract(v.z*13.)); edge=mix(.45,1.,smoothstep(.0,.03,v.y)); }
    else if(hand==3){ // a quilt: squares of old clothes, each with its own grain
      vec2 b=uv*.44+vec2(0.,.5*mod(floor(uv.x*.44),2.)); vec2 c0=floor(b),fr=fract(b); pid=h21(c0+3.); float q=floor(pid*4.); ang=q*PI*.25; L=w*8.; edge=mix(.42,1.,smoothstep(.0,.030,min(min(fr.x,1.-fr.x),min(fr.y,1.-fr.y)))); if(fract(pid*9.)>.78){ way=1; C0=(c0+.5-vec2(0.,.5*mod(c0.x,2.)))/.44; } }
    else if(hand==6){ // the reverse: long floats, thrown from one motif to the next
      vec3 v=vor(uv*.34+7.); pid=v.z; ang=v.z*PI*3.; L=w*22.; edge=mix(.70,1.,smoothstep(.0,.05,v.y)); if(fract(v.z*31.)>.86) way=2; }
    else if(hand==5){ // wind: long bands, laid side by side like the lines of a map
      float f=vn(uv*vec2(.10,.17))*9.+vn(uv*.45)*.9; float fl=floor(f); pid=h21(vec2(fl,3.)); ang=.10+(vn(uv*.07+4.)-.5)*1.1; ang=floor(ang*9.)/9.; L=w*(12.+9.*pid); edge=mix(.62,1.,smoothstep(.0,.05,min(fract(f),1.-fract(f)))); if(pid>.80) way=2; }
    else { vec3 v=vor(uv*.30+vec2(vn(uv*.5),vn(uv*.5+9.))*.9); pid=v.z; ang=floor(v.z*7.)*PI/7.+.2; L=w*(7.+5.*fract(v.z*13.)); edge=mix(.55,1.,smoothstep(.0,.022,v.y)); float kd=fract(v.z*29.);
      if(hand==255||kd>.80) way=2; else if(kd>.52) ang+=(fract(dot(uv,vec2(-sin(ang),cos(ang)))/(w*6.))>.5?.55:-.55);
      if(hand==1){ path=1.1*sin(uv.y*.13); float x=uv.x-path; float t=abs(x)+(kd-.5)*.5; if(t<2.1){ way=0; pid=.31+.1*step(.0,x); ang=PI*.5-.14*cos(floor(uv.y*.5)*.26)+(kd-.5)*.3; L=w*6.; edge=mix(.6,1.,smoothstep(.0,.07,2.1-t)); } } } }
  else if(m==1){ vec2 b=uv*vec2(1.35,2.6); float row=floor(b.y); b.x+=mod(row,2.)*.5; float two=step(.62,h21(vec2(floor(b.x*.5),row+9.))); if(two>.5) b.x*=.5; vec2 f=fract(b); pid=h21(floor(b)+two*31.); ang=pid>.5?.0:PI*.5; L=w*7.; edge=smoothstep(.0,.05,min(min(f.x,1.-f.x)*(.75+.75*two),min(f.y,1.-f.y)*.4)); }
  else if(m==2){ float a=uv.x*5.5; pid=h21(vec2(floor(a),1.)); bool flatp=W.z>.5; ang=flatp?(pid-.5)*.12:PI*.5+(pid-.5)*.12; L=w*11.; }
  else if(m==3){ float hd=fract(vC.r*vC.b*9000.); ang=PI*.5+(hd<.34?(vn(uv*1.4)>.5?.45:-.45):hd<.67?(fract(uv.x/(w*9.))>.5?.75:-.75):(fract(uv.y/(w*7.))>.5?1.1:.25)); pid=vn(uv*2.); L=w*4.5; }
  else if(m==4){ ang=(fract(uv.y/(w*4.))>.5?.6:-.6); L=w*3.2; w*=.85; }
  else if(m==11&&vM.w<.05){ way=1; furrow=mix(.86,1.10,.5+.5*cos(min(length(uv),8.4)*6.2832/1.4)); pid=.5; } // linen in its hoop: one thread, round and round
  else if(m==11){ // brocade: the figure is only a change in the way the thread runs, and half a tone
    vec2 p=uv/vec2(.90,1.30); p.x+=.5*mod(floor(p.y),2.); vec2 f=fract(p)-.5; float an=atan(f.y*1.3,f.x),l=length(f*vec2(1.,1.25)); float fig=step(l,.20+.13*abs(cos(an*3.)))*step(.09,l); vec2 e=abs(f); float og=abs(e.x+e.y*.9-.60-.05*sin(e.y*12.)); fig=max(fig,step(og,.035)); fig=max(fig,step(l,.05)); furrow=mix(1.-.30*vM.w,1.+.75*vM.w,fig); ang=fig>.5?.0:(fract(uv.y/(w*4.))>.5?.6:-.6); L=w*(fig>.5?5.:3.2); w*=.85; }
  else if(m==8){ vec2 b=uv*vec2(3.6,4.2); float row=floor(b.y); b.x+=mod(row,2.)*.5; pid=h21(floor(b)); ang=PI*.5+(fract(b.x)-.5)*.0; L=w*4.; edge=smoothstep(.0,.16,fract(b.y)); }
  else if(m==9&&hand==1&&length(uv)<8.2){ // the square: stones laid in rounds, a twelve-pointed sun in them
    float l=length(uv),ri=floor(l/.82),R=(ri+.5)*.82; float n=ri<1.?6.:floor(6.2832*R/(12.*.92)+.5)*12.; n=max(n,6.); float o=mod(ri,2.)*.5; float s=(atan(uv.y,uv.x)/6.2832+.5)*n+o,i=floor(s),fs=fract(s); pid=h21(vec2(mod(i,n),ri+40.)); float a=((i+.5-o)/n-.5)*6.2832; ang=pid>.45?a+PI*.5:a; L=w*8.; float fr=fract(l/.82); edge=smoothstep(.02,.06,min(min(fr,1.-fr)*.82,min(fs,1.-fs)*6.2832*R/n)); float ray=abs(fract(a*12./6.2832)-.5)*2.; furrow=R<2.2+3.2*ray?1.22:.86; way=4; }
  else if(m==9&&hand==5){ vec4 b=blocks(uv*.72); pid=b.w; ang=(b.z/3.-.25+1./6.)*6.2832; L=w*8.; edge=smoothstep(.006,.028,blockEdge(b)); furrow=b.z<.5?.74:b.z<1.5?1.12:.90; way=4; pid=.35+.3*pid; }
  else if(m==9){ vec3 v=vor(uv*1.25); pid=v.z; ang=floor(v.z*9.)*PI/9.; L=w*9.; edge=smoothstep(.02,.07,v.y); }
  else if(m==6){ vec3 v=vor(uv*.30+vec2(vn(uv*.4),vn(uv*.4+5.))*.8); pid=v.z; ang=(v.z-.5)*.5; L=w*14.; edge=smoothstep(.012,.035,v.y); }
  else if(m==7){ ang=0.; L=w*5.; w*=.8; metal=1.; }
  else if(m==10&&vM.y>0.){ vec3 v=vor(uv*.30+vec2(vn(uv*.4),vn(uv*.4+5.))*.9); pid=v.z; ang=(v.z-.5)*1.5; L=w*(7.+5.*pid); path=v.y; } // lava: plates of crust, and what one sees between them
  else { pid=h21(floor(vC.rg*37.)); ang=ag.y>.72?.3:(ag.x>ag.z?PI*.5+.35:PI*.5-.35); L=w*6.; }
  vec2 c,T; float id; vec2 k; if(way==1) k=rounds(uv,C0,w,w*8.,c,T,id); else if(way==2){ k=knots(uv,w*2.1,c,T,id); L=w*3.; } else { bool ls=m==5&&way==0; if(ls) L*=.55+.95*h21(vec2(floor(dot(uv,vec2(-sin(ang),cos(ang)))/w),41.)); k=stitch(uv,ang,w,L,c,T,id); if(ls) k.x=clamp(k.x/min(1.,.35+7.*min(k.y,1.-k.y)),-1.,1.); } vec2 B=vec2(-T.y,T.x); vec3 T3=U*T.x+W*T.y,B3=U*B.x+W*B.y; vec3 P=vP+U*(c.x-uv.x)+W*(c.y-uv.y); vec2 cw=c; float det=smoothstep(.9,.32,px/w*2.);
  // is this stitch sewn yet?
  float far=length(P.xz-uSew.xy)+(vn(P.xz*.35)-.5)*5.; float pr=smoothstep(uSew.z+3.5,uSew.z-3.5,far)*1.12; if(m==7) pr=max(pr,.75); pr=min(pr,SEWN*1.12); pr=min(pr,(uUnpick-P.z)*.55); float grow=clamp((pr-id*.95)*7.,0.,1.); float hs=0.; if(m==5){ hs=snowH(c); if(hs*1.25>id*.55+.42) grow=0.; }
  bool sewn=k.y<grow; vec3 V=normalize(uEye-P);
  if(!sewn){
    if(!ground){ if(id>.13||(P.y>2.&&P.z>uUnpick)||k.y>.72||abs(k.x)>.7||vM.w<0.) discard; float sh=moonShadow(P+g*.1); vec3 cc=CHALK*(.10+.35*SEWN)*(uAmbUp*2.+uMoonCol*sh*.5+pointLights(P,g,.5)*.6); o=vec4(sighted(mix(cc,uFogCol,.35)),1.); return; }
    vec3 cl=cloth(uv,px); vec2 as=sashiko(uv*.62,m==10||m==6?3:m==9&&hand==1?4:m==5&&hand==4?4:m==5&&hand==5?0:hand); float lw=.017+px*.35; float dash=step(fract(as.y*7.),.64); float ln=smoothstep(lw,lw*.45,as.x)*dash; float sh=moonShadow(vP+vec3(0,.05,0)); vec3 Lt=uAmbUp*1.5+uMoonCol*sh*.8+pointLights(vP,vec3(0,1,0),.35); vec3 cc=cl*(1.+Lt*3.)+CHALK*ln*(Lt*.55+.02)*(m==5&&hs>.3?.25:1.); 
    float near=smoothstep(.9,.0,abs(k.x))*step(k.y,.12)*step(.02,pr)*step(id,pr+.25); cc+=GOLD*near*.0; cc=sighted(cc); o=vec4(fogged(cc,vP),1.); return; }
  float iceSnow=m==6?smoothstep(.50,.62,fbm(cw*.35+11.)):0.;   // drifts lying on the ice
  if(m==1) thread=alb*(.55+.75*pid)*(.8+.4*id); else if(m==2) thread=alb*(.6+.55*pid)*(.65+.6*id); else if(m==3) thread=alb*(.45+.9*fbm(cw*3.1))*(.7+.7*id)*mix(vec3(1),vec3(.75,1.05,1.35),step(.8,id)); else if(m==4||m==11){ thread=alb*(.75+.5*id)*(m==11?furrow:1.); }
  else if(m==5){ float sh2=fract(pid*5.3); vec3 tone=mix(vec3(.93,.95,1.),mix(vec3(.72,.82,1.),vec3(1.,.88,.84),step(.6,sh2)),.55*step(.35,sh2)); thread=uSnowCol*tone*(.62+.30*id)*vC.rgb; if(step(.985,h21(floor(c*7.)))>0.) thread*=1.2; sheen=.8; thread*=furrow; if(way==2) thread*=1.10; if(hand==3) thread*=.62+.62*vec3(fract(pid*7.3),fract(pid*13.7),fract(pid*23.1)); if(hand==6) thread*=mix(vec3(1.),vec3(.50,.62,.95)*(.7+.6*id),step(.90,fract(pid*17.+id*.35))); if(hand==1){ float x=abs(cw.x-path); thread*=mix(1.,.90,step(x,2.))*mix(1.,.70,smoothstep(.20,.10,abs(x-.78)+.06*id)); } else if(hand==5) thread*=mix(vec3(.86,.88,1.08),vec3(1.10,.96,.92),step(.5,fract(pid*7.))); }
  else if(m==8) thread=alb*(.55+.8*pid)*(.75+.5*id); else if(m==9){ thread=alb*(.45+.85*pid)*(.8+.4*id)*mix(vec3(1),vec3(1.18,1.,.84),step(.72,pid)); if(way==4) thread*=furrow; sheen=1.1; }
  else if(m==6){ float sn=iceSnow; thread=mix(vec3(.022,.075,.13)*(.6+.9*pid)*(.7+.6*id),uSnowCol*(.55+.3*id),sn); sheen=1.6*(1.-sn)+.6*sn; }
  else if(m==10){ thread=(alb.g<.5?alb*.42:vec3(.004,.016,.04))*(.6+.8*id); sheen=2.; }   // a river may be of some colour
  else if(m!=7) thread=alb*(.75+.45*id);
  if(!ground&&m!=7&&m!=11&&vM.w>0.){ float s=step(.5+.25*(id-.5),smoothstep(.45,.72,n.y+(vn(cw*2.5)-.5)*.5)*vM.w); thread=mix(thread,uSnowCol*(.62+.3*id),s); em*=1.-s; }
  thread*=uTint.rgb;
  // round thread, twisted ply, silk highlight
  float cx=k.x,rnd=sqrt(max(0.,1.-cx*cx)); vec3 tn=normalize(g*.55+n*.45+B3*cx*.85*det+T3*(k.y-.5)*.35*det); float ends=smoothstep(0.,.07,k.y)*smoothstep(1.,.93,k.y); float ply=.86+.14*sin((k.y*L/w*2.2+cx*.9)*6.283); float body=mix(.80,(.32+.68*rnd)*mix(1.,ply,smoothstep(.35,.14,px/w))*(.55+.45*ends),det);
  float sh=moonShadow(P+g*.09); float dl=max(0.,dot(tn,uMoonDir)); vec3 D,S; silkLights(P,tn,T3,V,m==5?.35:.18,D,S); vec3 Lt=mix(uAmbDown,uAmbUp,n.y*.5+.5)+uMoonCol*dl*sh+D; float th=dot(T3,normalize(uMoonDir+V)); S+=uMoonCol*pow(max(0.,1.-th*th),22.)*sh*max(0.,dot(g,uMoonDir)+.1)*.9;
  vec3 cc=thread*Lt*body*1.12+(thread*.75+vec3(.05))*S*sheen*(.25+.75*rnd)*body*.95;
  if(m==10&&em>0.){ em=0.; float ht=smoothstep(.17,.0,path+(vn(cw*2.+uTime*.12)-.5)*.10)+.85*smoothstep(.50,.80,vn(cw*.23+vec2(uTime*.07,uTime*.045))*.7+vn(cw*.8-vec2(uTime*.05,0.))*.35); ht=clamp(ht,0.,1.3)*(.86+.14*sin(uTime*1.3+pid*30.)); cc=(mix(vec3(.052,.016,.022)*(.6+.8*pid),vec3(.95,.085,.012),smoothstep(.0,.5,ht))+vec3(1.9,.62,.09)*smoothstep(.45,1.1,ht))*(.62+.6*id)*body+thread*D*2.; }
  if(em*uLit>0.){ em*=uLit; float fl=m==7?(.8+.25*vn(vec2(uTime*5.+c.x*3.,c.y*4.))):1.; cc+=alb*em*fl*(m==7?(.35+.95*pow(rnd,2.)*(.6+.8*id)):body); }
  cc*=mix(.22,1.,mix(1.,edge,.85));
  if((m==6||m==10)&&uFlip<=0.&&uMirrorK>0.){ float fr=.12+.88*pow(1.-max(0.,V.y),3.); vec2 suv=gl_FragCoord.xy/uRes+vec2(cx*.0025+(id-.5)*.010,(k.y-.5)*.002); vec3 r=texture(uMirror,clamp(suv,.001,.999)).rgb; if(m==10&&alb.g<.5) r*=vec3(1.05,.52,.56); float sn=iceSnow; cc=mix(cc,r*(.45+.55*rnd),clamp(fr*1.25*(m==6?1.-sn:1.),0.,.8)); if(m==6) cc+=r*(.62+.30*rnd)*(.26*(1.-sn)+.02)*(1.-fr); }   // ice: what stands on it is seen in it, from above too (it is dark: the image is laid over it, it does not hide the cracks)
  cc=mix(cc,uTint.rgb,uTint.a); cc=sighted(cc); o=vec4(fogged(cc,vP),1.);
}
)";

// ---- the other world (chapter 8). Nothing here is sewn: sun, sky, brick, glass, wet tar. Where it is torn, FS_MESH shows the cloth beneath.
static const char* GLSL_TORN = R"(
bool torn(vec3 p,vec4 sew){ float k=1.-sew.w; if(k<.004) return false; float f=fbm(p.xz*.30+vec2(p.y*.37,p.y*.21))*1.07; f-=.10*exp(-length(p.xz-sew.xy)*.35)*step(.05,k); f+=(vn((p.xz+p.y)*7.)-.5)*.03; return f<.15+k*.8+k*k*1.3; }
)";
static const char* GLSL_REAL = R"(
// The lower the sun, the later it is: from a plain afternoon to the hour when the clouds are lit from below.
uniform float uHollow;
vec3 heaven(vec3 d){ if(uHollow>0.){ float v=uHollow-1.; vec2 c=vec2(atan(d.x,d.z)*9.,d.y*11.),f=abs(fract(c)-.5); float w=h21(floor(c)+3.)*.92+.04; if(d.z<.02||w<v) return vec3(.03,1.,.42)*.10*step(.02,d.z)*step(.47,max(f.x,f.y))*step(0.,d.y); if(d.y<-.01) return vec3(0.); } float u=max(d.y,0.),late=smoothstep(.46,.10,uMoonDir.y),side=.5+.5*dot(normalize(d.xz+1e-4),normalize(uMoonDir.xz+1e-4)); vec3 c=mix(vec3(.62,.72,.84),vec3(.13,.30,.66),pow(u,.55)); vec3 eve=mix(mix(vec3(.44,.30,.42),vec3(1.05,.36,.10),side*side),mix(vec3(.26,.24,.46),vec3(.74,.30,.30),side),smoothstep(.0,.24,u)); eve=mix(eve,vec3(.09,.13,.36),smoothstep(.12,.72,u)); c=mix(c,eve,late); vec2 q=d.xz/(u+.22); float w=fbm(q*1.1+vec2(uTime*.004,3.)); float cl=smoothstep(.44,.72,w)*smoothstep(.02,.25,u); vec3 lit=vec3(.95,.95,.96)*(.72+.45*smoothstep(.45,.85,fbm(q*1.1+vec2(.16,3.1)))); lit=mix(lit,mix(vec3(.34,.28,.42),mix(vec3(.92,.42,.38),vec3(1.55,.80,.36),side),smoothstep(.86,.46,w)),late); c=mix(c,lit,cl*.85); float s=max(0.,dot(d,uMoonDir)); return c+mix(vec3(1.,.86,.66)*(pow(s,900.)*14.+pow(s,12.)*.16),vec3(1.,.50,.20)*(smoothstep(.99925,.99955,s)*5.+pow(s,260.)*.55+pow(s,10.)*.20),late); }
// what a window or a car door shows of the street around it
vec3 around(vec3 d,float rough){ vec3 c=heaven(vec3(d.x,abs(d.y),d.z)); if(rough>.3) c=mix(vec3(.62,.70,.80),vec3(.30,.44,.68),clamp(d.y,0.,1.)); float a=atan(d.x,d.z)*5.; float roof=.24+.20*h21(vec2(floor(a),4.)); float wall=smoothstep(roof+.02+rough*.2,roof-.02-rough*.2,d.y)*step(.2,uMoonDir.y); vec3 b=mix(vec3(.23,.19,.16),vec3(.34,.33,.31),h21(vec2(floor(a),9.))); vec2 g=fract(vec2(a*4.,d.y*22.)); b*=mix(1.,.45,step(.3,g.x)*step(.35,g.y)*step(.02,d.y)*(1.-rough)); c=mix(c,b,wall); return mix(c,vec3(.12,.12,.125),smoothstep(.02,-.10-rough*.3,d.y)); }
)";
static const char* FS_REAL = R"(
float swell(vec2 q,float t){ return vn(q*vec2(.42,.60)+vec2(t*.22,t*.42))*1.5+vn(q*vec2(1.5,2.1)-vec2(t*.45,-t*.50))*.50+vn(q*4.6+vec2(-t*.7,t*.9))*.15; }
in vec3 vP,vN,vL; in vec4 vC; flat in vec4 vM; layout(location=0) out vec4 o;
uniform vec4 uSew,uGauze; uniform sampler2D uMirror; uniform vec2 uRes; uniform float uMirrorK,uFlip,uIndoor; uniform vec4 uRip[24]; uniform int uRipN;
vec3 bump(vec3 n,float h){ vec3 a=dFdx(vP),b=dFdy(vP),r=cross(b,n),q=cross(n,a); float D=dot(a,r); return normalize(abs(D)*n-sign(D)*(dFdx(h)*r+dFdy(h)*q)); }
void main(){ int m=int(vM.x); if(m==24||torn(vP,uSew)||(uFlip>0.&&vP.y<.012)) discard; vec3 E=uEye; if(uFlip>0.) E.y=-E.y;
 if(uFlip<.5&&uGauze.w>.5&&vP.y>.45){ vec3 d=uGauze.xyz+vec3(0.,1.05,0.)-E; float L=length(d); d/=L; float u=dot(vP-E,d); if(u<L-.75&&length(vP-E-d*u)<.45+.5*h21(gl_FragCoord.xy)) discard; }   // what hides her is thinned out like a double exposure
 vec3 g=normalize(cross(dFdx(vP),dFdy(vP))); if(dot(g,E-vP)<0.) g=-g; vec3 n=normalize(vN); if(dot(n,g)<0.) n=-n; vec3 V=normalize(E-vP),ag=abs(g); vec3 U=vec3(1,0,0),W=vec3(0,1,0); if(ag.y>.72) W=vec3(0,0,1); else if(ag.x>ag.z) U=vec3(0,0,1);
 vec2 uv=vec2(dot(vP,U),dot(vP,W)); float px=length(fwidth(uv)); vec3 alb=vC.rgb*vC.rgb; float ro=.9,f0=.03,wet=0.,h=0.,em=vM.y*4.,thin=0.,flat_=0.; float grain=vn(uv*170.)*smoothstep(.010,.002,px)+.5*smoothstep(.002,.010,px); float dirt=fbm(uv*.55+3.);
 if(m==12){ // tar: stones in it, patches, cracks, the two lighter tracks of the wheels
  float st=mix(.5,h21(floor(uv*95.)),smoothstep(.016,.004,px)); vec3 v=vor(uv*vec2(.22,.16)+vec2(vn(uv*.9),vn(uv*.9+4.))*.5); alb*=.62+.55*st+.5*(dirt-.4); alb*=mix(.55,1.,smoothstep(.0,.006+px*.4,v.y+.012*step(.4,h21(floor(uv*1.3))))); alb*=1.+.16*cos(uv.x*3.6)*step(-1.6,uv.x)*step(uv.x,4.8); h=st*.004; wet=smoothstep(.50,.60,fbm(uv*vec2(.42,.20)+17.)); ro=.85; }
 else if(m==13){ // paving stones
  vec2 b=uv*vec2(1.55,1.10); b.x+=.5*mod(floor(b.y),2.); vec2 f=fract(b); float e=min(min(f.x,1.-f.x)/1.55,min(f.y,1.-f.y)/1.10),id=h21(floor(b)); float j=smoothstep(.004,.012+px*.5,e); float gum=smoothstep(.022,.016,length(fract(uv*.9+h21(floor(uv*.9))*.5)-.5)/.9)*step(.6,h21(floor(uv*.9)+3.)); alb*=(.78+.34*id)*(.86+.28*grain)*(.72+.62*dirt); alb*=mix(.36,1.,j); alb*=1.-.45*gum; h=j*.006+grain*.0012; wet=smoothstep(.56,.62,fbm(uv*vec2(.55,.32)+41.))*.9; wet=max(wet,(1.-j)*.25); ro=.8; }
 else if(m==14){ // brick
  vec2 b=uv*vec2(4.0,11.5); float r=floor(b.y); b.x+=.5*mod(r,2.); vec2 f=fract(b); float e=min(min(f.x,1.-f.x)/4.0,min(f.y,1.-f.y)/11.5),id=h21(floor(b)); float fade=smoothstep(.05,.014,px); float j=mix(.86,smoothstep(.003,.008+px*.4,e),fade); alb=mix(vec3(.40,.37,.33),alb*(.62+.75*mix(.5,id,fade))*(.85+.3*grain),j); alb*=.72+.62*dirt; h=j*.008*fade; }
 else if(m==15){ alb*=(.90+.2*grain)*(.76+.5*dirt); alb*=1.-.25*smoothstep(.5,.75,vn(uv*vec2(3.1,.22)))*smoothstep(.3,.7,dirt); h=grain*.0012; }   // render, and what the rain drew on it
 else if(m==16){ // a window: the sky on it, a room behind
  vec3 r=reflect(-V,n); vec2 c=floor(uv*vec2(.55,.43)); float id=h21(c+2.); vec3 q=refract(-V,n,.8); vec2 in_=uv+vec2(dot(q,U),dot(q,W))/max(.2,-dot(q,n))*.9; vec3 room=mix(vec3(.045,.042,.040),vec3(.16,.13,.095),step(.6,id))*(.5+.9*vn(in_*1.7+id*9.)); float cur=step(.55,fract(id*7.))*smoothstep(.52,.50,abs(fract(uv.x*.55)-.5)*2.+.35); room=mix(room,vec3(.52,.50,.46)*(.55+.4*vn(vec2(uv.x*22.,1.)))*.6,cur*.8); alb=vec3(0.); em=0.; float fr=.10+.90*pow(1.-max(0.,dot(n,V)),4.); vec3 c1=mix(room,around(normalize(r+.012*vec3(vn(uv*1.3),vn(uv*1.3+7.),0.)),0.),clamp(fr+.16,0.,1.)); float sh=moonShadow(vP+g*.06); vec3 H=normalize(uMoonDir+V); c1+=uMoonCol*pow(max(0.,dot(n,H)),900.)*sh*6.; o=vec4(fogged(c1,vP),1.); return; }
 else if(m==17){ ro=.12; f0=.05; alb*=.96+.08*h21(floor(uv*240.)); }      // the lacquer of a car
 else if(m==18){ ro=.38; f0=.45; alb*=.8+.35*vn(uv*vec2(7.,2.)); }          // metal
 else if(m==19){ // leaves
  vec3 lq=vP*8.5; float a=vn(lq.xy+lq.z*.7),b=vn(lq.zy*1.1+lq.x*.6+9.); float leaf=vn(vP.xy*26.+vP.z*17.); float rim=1.-abs(dot(n,V)); if(a*.5+b*.5+leaf*.25<.34+.30*rim*rim) discard; n=normalize(n+(vec3(a,leaf,b)-.5)*1.5); alb*=.45+1.1*leaf+.35*b; thin=.55; }
 else if(m==21){ // waxed floor of a hospital, tile by tile
  vec2 b=uv*1.05,f=fract(b); float e=min(min(f.x,1.-f.x),min(f.y,1.-f.y)); float id=h21(floor(b)); alb*=(.93+.10*id)*(.95+.10*vn(uv*60.))*(.90+.2*dirt); alb*=mix(.80,1.,smoothstep(.002,.008+px,e)); flat_=.55; ro=.25; f0=.045; }
 else if(m==22){ alb*=.92+.12*vn(vec2(dot(vL,U),dot(vL,W))*60.); alb*=.80+.35*vn(vec2(dot(vL,U)*9.,dot(vL,W)*2.)); }     // cloth, seen from as far as cloth is seen
 else if(m==23){ alb*=.55+.8*vn(uv*vec2(26.,5.)); h=vn(uv*vec2(26.,5.))*.01; }                                                  // bark
 else if(m==25){ // water: it has no colour of its own, or nearly. What one sees is the sky, broken by the waves, and the sun in pieces
  vec2 q=vP.xz; float t=uTime,far=smoothstep(.01,.30,px); vec2 e=vec2(.07+px,0.); vec2 gr=(vec2(swell(q+e.xy,t)-swell(q-e.xy,t),swell(q+e.yx,t)-swell(q-e.yx,t)))/(2.*e.x)*mix(.16,.07,far); n=normalize(vec3(-gr.x,1.,-gr.y)); vec3 R=reflect(-V,n); R.y=abs(R.y)+.015; R=normalize(R);
  float k=vM.y>0.?-vM.y-vP.z:9.,sh=moonShadow(vP+vec3(0,.07,0)); vec3 deep=mix(alb*vec3(1.9,2.3,1.9)+vec3(.05,.07,.05),alb,smoothstep(.3,9.,k)); vec3 c=deep*(uAmbUp*1.1+uMoonCol*(.12+.5*max(0.,uMoonDir.y))*mix(.5,1.,sh)); float fr=.03+.97*pow(1.-max(0.,dot(n,V)),4.5); vec3 up=heaven(R); if(vP.y>-.1&&vM.y<=0.&&uFlip<=0.&&uMirrorK>0.){ up=texture(uMirror,clamp(gl_FragCoord.xy/uRes+n.xz*vec2(.10,.16),.001,.999)).rgb; fr=max(fr,.38); } c=mix(c,up*.92,clamp(fr,0.,1.));   /* a pond: the trees and the people are in it */ c+=uMoonCol*sh*(pow(max(0.,dot(R,uMoonDir)),420.)*5.+pow(max(0.,dot(R,uMoonDir)),40.)*.18);
  if(vM.y>0.){ float w=k+1.3*vn(vec2(q.x*.16,t*.12))+.5*vn(vec2(q.x*.7,3.)),run=.45*sin(t*.55); float lace=vn(q*3.1+vec2(0.,t*.2))*.6+vn(q*8.5)*.4; float f=smoothstep(1.1,.0,abs(w-1.0-run))*.95; f+=smoothstep(.55,.0,abs(fract(w/4.6+t*.055)-.5)*4.6)*smoothstep(15.,3.,w)*step(1.8,w)*(.35+.65*smoothstep(.35,.7,vn(vec2(q.x*.23,floor(w/4.6+t*.055)*7.)))); f*=smoothstep(.30,.62,lace+f*.25); c=mix(c,vec3(.95,.97,.98)*(uAmbUp*1.2+uMoonCol*(.15+.6*uMoonDir.y)),clamp(f,0.,.95)); }
  o=vec4(fogged(c,vP),1.); return; }
 else if(m==26){ // grass: blades, the two directions of the mower, a daisy here and there
  float fine=smoothstep(.03,.004,px),bl=vn(uv*vec2(75.,24.)+vn(uv*9.)*3.); alb*=mix(1.,.55+.95*bl,fine)*(.74+.55*fbm(uv*.35+5.))*(1.+.07*step(.5,fract(uv.x*.42))); alb=mix(alb,alb*vec3(1.35,1.12,.62),.5*smoothstep(.45,.8,vn(uv*.6+20.))); vec2 dz=uv*2.2,di=floor(dz); vec2 dp=fract(dz)-.25-.5*vec2(h21(di),h21(di+7.)); float ds=step(.86,h21(di+3.))*smoothstep(.055,.035,length(dp))*fine; alb=mix(alb,length(dp)<.016?vec3(.8,.55,.08):vec3(.88,.88,.84),ds); h=bl*.012; ro=.95; thin=.18; }
 else alb*=.93+.10*grain;
 if(h>0.) n=bump(n,h*smoothstep(.03,.006,px)); wet*=(1.-uIndoor)*smoothstep(.8,.95,g.y); alb*=1.-.55*wet; ro=mix(ro,.04,wet);
 vec2 rip=vec2(0.); if(m==12&&wet>.02) for(int i=0;i<uRipN;i++){ vec4 k=uRip[i]; vec2 d=vP.xz-k.xy; float l=length(d)+.001,b=k.z*1.15+.10-l; if(b<-.10) continue; rip+=d/l*sin(b*30.)*smoothstep(-.10,.02,b)*exp(-max(0.,b)*3.4)*k.w; }   // what a wheel leaves behind it on a puddle: rings, the oldest the widest
 rip*=wet; n=normalize(n-vec3(rip.x,0.,rip.y)*.30);
 float sh=moonShadow(vP+g*.07),dl=max(0.,dot(n,uMoonDir)); vec3 sun=uMoonCol*sh; float open=mix(.55,1.,smoothstep(0.,.55,vP.y))*step(.001,1.-g.y*g.y*.0)+0.; if(g.y>.7) open=1.; vec3 amb=mix(uAmbDown,uAmbUp,n.y*.5+.5)*open; vec3 Lp=pointLights(vP,n,.25);
 vec3 c=alb*(sun*(dl+thin*max(0.,.6-dl)*.8)+amb+Lp); if(thin>0.) c+=alb*vec3(.9,1.1,.3)*sun*pow(max(0.,dot(-V,uMoonDir)),3.)*.9;
 vec3 H=normalize(uMoonDir+V),R=reflect(-V,n); float fr=f0+(1.-f0)*pow(1.-max(0.,dot(n,V)),5.)*(1.-ro*.8); float gl=mix(900.,14.,sqrt(ro)); c+=sun*step(.001,dl)*pow(max(0.,dot(n,H)),gl)*(gl*.02+.1)*(fr*2.+.02)*(1.-ro);
 vec3 en=uIndoor>.5?mix(uAmbDown,uAmbUp*1.3,smoothstep(-.2,.7,R.y)):around(R,ro); if(ro<.6) c+=en*fr*(m==18?alb*1.4+.1:vec3(1.))*(1.-ro*.6)*mix(1.,open,.6);
 float mir=max(wet,flat_); if(mir>0.&&uFlip<=0.&&uMirrorK>0.){ vec2 q=gl_FragCoord.xy/uRes+(vec2(vn(uv*5.),vn(uv*5.+8.))-.5)*.006+rip*vec2(.030,.045); vec3 r=vec3(0.); float b=flat_>0.?.010:.0015; for(int i=0;i<4;i++) r+=texture(uMirror,clamp(q+vec2(float(i&1)-.5,float(i>>1)-.5)*b*vec2(.5,1.6),.001,.999)).rgb*.25; float k=flat_>0.?.06+.55*pow(1.-max(0.,V.y),3.):.08+.92*pow(1.-max(0.,V.y),3.); c=mix(c,r,clamp(k*mir,0.,.85)); }
 c+=vC.rgb*vC.rgb*em; o=vec4(fogged(c,vP),1.); }
)";

static const char* VS_SPRITE = BENT R"(
layout(location=0) in vec2 aQ;
layout(location=4) in vec4 iPos; layout(location=5) in vec4 iAnim; layout(location=6) in vec4 iTint; layout(location=7) in vec4 iA; layout(location=8) in vec4 iB;
uniform mat4 uVP; uniform vec3 uEyeV; uniform float uCamYaw,uT,uFlip,uShadowPass; uniform vec4 uCell; uniform vec4 uGrid; uniform vec3 uLightDir;
out vec2 vUV; out vec3 vP; flat out vec3 vBase; flat out vec3 vR,vT; flat out vec4 vTint,vA,vB; out vec2 vQ; layout(location=9) in vec4 iC; layout(location=10) in vec4 iD; flat out vec4 vGo,vHow; flat out float vDye;
void main(){ vDye=iD.x>.5?iD.x:iA.x; float cam=iA.w>2.5?0.:uCamYaw,face=uShadowPass>0.?atan(uLightDir.x,uLightDir.z):cam; vec3 T=vec3(sin(face),0.,cos(face)),R=vec3(cos(face),0.,-sin(face)); 
 float rel=iPos.w-cam; float o=floor(rel/(PI/4.)+.5); o=mod(o,8.); float flip=1.; if(o>4.5){o=8.-o;flip=-1.;}
 float dt=max(0.,uT-iAnim.w); float fr=floor(dt*iAnim.z); fr=iB.y>0.?mod(fr,iAnim.y):min(fr,iAnim.y-1.); float cell=(iAnim.x+fr)*5.+o;
 float col=mod(cell,uGrid.x),row=floor(cell/uGrid.x); vec2 q=aQ; vec2 cq=vec2(flip>0.?q.x:1.-q.x,1.-q.y); vUV=(vec2(col,row)+mix(vec2(.002),vec2(.998),cq))*uGrid.yz;
 float s=iB.x; vec3 w=iPos.xyz+vec3(0.,iB.w,0.)+R*((q.x-.5)*uCell.x*s)+vec3(0.,(q.y*uCell.y-uCell.z)*s,0.); vP=w; vBase=iPos.xyz; vR=R*flip; vT=T; vGo=vec4(dot(iC.xyz,R),-dot(iC.xyz,T),iC.w,flip); vHow=vec4(iD.y,iD.z,iA.x*2.3,iD.w); vTint=iTint; vA=iA; vB=iB; vQ=q;
 if(uFlip>0.) w.y=-w.y; w=bent(vec4(w,1.)).xyz; gl_Position=uVP*vec4(w,1.);
 if(uShadowPass<=0.&&uFlip<=0.&&iA.w<2.5){ vec4 n=uVP*vec4(w+normalize(uEyeV-w)*(abs(iB.y)-1.)*s,1.); gl_Position.z=n.z/n.w*gl_Position.w; } }
)";
// A figure is a map of materials. Every pixel asks the sixteen around it which one it belongs to, and the nearest
// count most: so an outline drawn on a grid comes out as a curve, at any size.
#define SHEET_PICK R"(
uniform highp sampler2DArray uCol; uniform float uDist,uFine;
float sheet(ivec2 p,ivec2 c,float l){ ivec2 z=ivec2(128.*uFine,112.*uFine); return floor(texelFetch(uCol,ivec3(clamp(p,c,c+z-1),int(l+.5)),0).r*255.+.5); }
ivec2 cellOf(vec2 t){ vec2 z=vec2(128.,112.)*uFine; return ivec2(floor(t/z)*z); }
float pick(vec2 t,float l,out float far){ ivec2 c=cellOf(t); far=9.; if(sheet(ivec2(floor(t)),c,l)<.5) return 0.; vec2 g=t-.5,b=floor(g),f=g-b; ivec2 o=ivec2(b); vec4 who=vec4(0),n=vec4(0); vec4 d=vec4(0); float s[16];
 for(int i=0;i<16;i++) s[i]=sheet(o+ivec2(i%4-1,i/4-1),c,l); vec4 q=vec4(s[5],s[6],s[9],s[10]); d=mix(vec4(0),max(q-128.,0.)/uDist,step(127.5,q)); d=mix(d,vec4(9.),1.-step(.5,q)); far=mix(mix(d.x,d.y,f.x),mix(d.z,d.w,f.x),f.y);
 who=mix(q,vec4(0),step(127.5,q)); for(int i=0;i<16;i++){ float v=s[i]>127.5?0.:s[i]; vec2 e=vec2(i%4-1,i/4-1)-f; n+=exp(-dot(e,e)*.85)*vec4(equal(vec4(v),who)); }
 float m=max(max(n.x,n.y),max(n.z,n.w)); return n.x>=m?who.x:n.y>=m?who.y:n.z>=m?who.z:who.w; }
)"
static const char* FS_SPRITE = SHEET_PICK R"(
in vec2 vUV; in vec3 vP; flat in vec3 vBase; flat in vec3 vR,vT; flat in vec4 vTint,vA,vB; flat in float vDye; in vec2 vQ; layout(location=0) out vec4 o;
uniform highp sampler2DArray uNrm; uniform sampler2D uPal; uniform vec2 uTexel; uniform float uPitch,uFlip; uniform vec4 uCell; uniform vec4 uSew,uGauze; uniform float uReal,uWater;
bool lifelike(){ return uReal>.5||vA.w>1.5; }   // of the other world: no thread in him, even on a sewn lake
const float HIS_FOG=.25;   // how much of the night of the lake lies on him: he stands in a daylight that is not of this place
vec4 dye(float k){ if(k<.5||k>127.5) return vec4(0); float m=floor((k-1.)/3.),ink=k-1.-m*3.; return vec4(texelFetch(uPal,ivec2(int(m+.5),int(vDye+.5)),0).rgb*(lifelike()?1.:ink>1.5?.70:ink>.5?.90:1.),1.); }
vec4 near(vec2 t){ return dye(sheet(ivec2(floor(t)),cellOf(vUV/uTexel*uFine),vA.x)); }
flat in vec4 vGo,vHow; uniform vec4 uGrid;   // vGo: how fast it goes to the right and away (m/s), struck, mirrored; vHow: alive, how loose hair and cloth are, its own time
// No picture is ever quite still: the figure breathes and turns its head, what hangs at its edges swings and stays behind when it runs, a blow
// presses it together. Returns where the sheet is read for what is seen at q; feet and face keep their shape.
vec2 moved(vec2 q){ float t=uTime+vHow.z,X=(q.x-.5)*uCell.x,Y=q.y*uCell.y-uCell.z; float up=smoothstep(.25,1.35,Y),edge=smoothstep(.07,.40,abs(X))*smoothstep(-.02,.25,Y); vec2 d=vec2(0.);
 if(vHow.x<0.){ vec2 a=vec2(X,Y-1.06); d+=vHow.y*smoothstep(0.,.16,a.y)*vec2(-a.y*1.25,a.x); return clamp(q-d/uCell.xy,vec2(.004),vec2(.996)); }   // in the ice
 float br=sin(t*2.1); d.y+=.016*br*up; d.x+=X*.030*br*exp(-pow((Y-.95)/.28,2.)); d.x+=.013*sin(t*.83)*smoothstep(.8,1.6,Y);
 float sp=clamp(length(vGo.xy)/6.,0.,1.); d.x+=edge*vHow.y*(.020+.030*sp)*(sin(t*(2.7+5.*sp)-Y*4.5+(X>0.?.9:0.))+.5*sin(t*1.3+Y*2.)); d.y+=edge*vHow.y*.016*(sin(t*(3.1+5.*sp)+X*6.)+sp*1.6);
 d.x+=clamp(vGo.x,-9.,9.)*(.0075*max(Y,0.)-.020*edge*min(vHow.y,1.6)); d.y-=max(Y,0.)*.10*vGo.z; d.x+=X*.14*vGo.z; return clamp(q-d*vHow.x/uCell.xy,vec2(.004),vec2(.996)); }
const float HOLE=.72;
// Somebody who looks out of an arch (`Sprite::hole` = 2): is the line from the eye to this point inside the opening, where the stones begin and where they stand?
const vec3 ARCH=vec3(.97,1.90,.84); const float ARCH_DEEP=.38;   // half its width, where it begins to close, how much higher it goes; how far its stones come forward
bool framed(vec3 p,vec3 n){ vec3 d=p-uEye,side=vec3(n.z,0.,-n.x); float q=dot(d,n); for(int i=0;i<2;i++){ vec3 a=uEye+d*(dot(vBase+n*(float(i)*ARCH_DEEP)-uEye,n)/q)-vBase; vec2 e=vec2(dot(a,side),max(a.y-ARCH.y,0.))/ARCH.xz; if(dot(e,e)>1.) return false; } return true; }
// The blade, and only the blade, turns by a hair's breadth round her hand: where to read the sheet for what is seen at q.
vec2 sheetAt(vec2 q){ return (vUV+(q-vQ)*vec2(vGo.w,-1.)*uGrid.yz)/uTexel*uFine; }
bool steel(vec2 q){ vec2 t=sheetAt(q); for(int k=0;k<5;k++){ vec4 c=near(t+uFine*1.2*vec2(k==1?1:k==2?-1:0,k==3?1:k==4?-1:0)); if(c.a>.5&&c.g>c.r+.05&&c.r>.55) return true; } return false; }
vec2 gives(vec2 q){ float o=mod(floor(vUV.x/uGrid.y)+floor(vUV.y/uGrid.z)*uGrid.x+.5,5.); vec2 h=vec2((o>3.?1.:-1.)*(o>2.&&o<3.?.13:.36)*vGo.w,.67),p=vec2((q.x-.5)*uCell.x,q.y*uCell.y-uCell.z)-h; float A=vGo.z*sign(h.x); vec2 r=q+vec2(p.y,-p.x)*A/uCell.xy; if(steel(r)) return r; if(steel(q)) return q-sign(A)*normalize(vec2(p.y,-p.x))*.14/uCell.xy; return moved(q); }
void main(){ vec2 mq=vB.z>0.?vQ:vHow.x<0.&&vGo.z>0.?gives(vQ):moved(vQ),dq=(mq-vQ)*vec2(vGo.w,-1.)*uGrid.yz; vec3 uv=vec3(vUV+dq,vA.x); vec2 tx=uv.xy/uTexel*uFine; float far; vec4 c=dye(pick(tx,vA.x,far)); vec4 nn=texture(uNrm,uv); vec2 sp=mq*vec2(128.,112.); vec2 px=floor(sp); float fw=fwidth(sp.x);
 if(uFlip>0.&&vP.y<-.02) discard;
 float lap=vP.y-uWater-.025*sin(uTime*1.7+vP.x*9.)-.012*sin(uTime*2.9-vP.x*23.); if(lap<0.) discard;   // the sea stops a body where it stands in it
 if(vHow.w>1.5){ if(!framed(vP,normalize(vR*vGo.w*vGo.x-vT*vGo.y))) discard; }
 else if(vHow.w>.5&&uGauze.w>.5&&uFlip<.5&&vB.z<=0.){ vec3 d=uGauze.xyz+vec3(0.,1.,0.)-uEye; float L=length(d); d/=L; if(dot(vBase-uGauze.xyz,d)<-.1&&length(vP-uEye-d*dot(vP-uEye,d))<HOLE+.22*h21(floor(sp*.5))) discard; }   // she is always visible, even behind something this big
 if(vA.w>2.5){ if(c.a<.5||abs(vP.x-vTint.x)>vTint.y||vP.y<vTint.z||vP.y>vA.y||uFlip>0.) discard; o=vec4(.020,.015,.024,1.); return; }   // a shadow on a sheet, and only there: tint and flash say where the sheet is
 // the couched cord around every figure: 1.2 cells outside the silhouette
 if(lifelike()&&vB.z<=0.){ if(c.a<.5||h21(floor(gl_FragCoord.xy)+3.)>vTint.a*1.02) discard; vec3 v=nn.xyz*2.-1.,U=vec3(0.,cos(uPitch),0.)-vT*sin(uPitch),K=vec3(0.,sin(uPitch),0.)+vT*cos(uPitch); vec3 n=normalize(vR*v.x+U*v.y+K*v.z),N=n; vec3 a=c.rgb*c.rgb*vTint.rgb*(.90+.16*vn(sp*2.3)); float sh=vA.w<-.5?1.:moonShadow(vP+n*.12+uMoonDir*.55); float dl=max(0.,dot(N,uMoonDir)*.88+.12),up=n.y*.5+.5; float low=mix(.55,1.,smoothstep(0.,.5,vP.y-vBase.y)); vec3 V=normalize(uEye-vP);
  vec3 col=a*(uMoonCol*dl*sh+mix(uAmbDown,uAmbUp,up)*low+pointLights(vP,n,.35)); col+=(uAmbUp*.5+uMoonCol*sh*.35)*pow(1.-max(0.,dot(n,V)),3.)*.16*(.3+a); col+=c.rgb*c.rgb*nn.a*min(vA.z,1.5)*.9; if(uReal<.5) col=a*vec3(1.55,1.48,1.38)*(.30+.70*max(0.,dot(n,normalize(V+vec3(.5,.7,0.))))); col=mix(col,vec3(2.2,2.3,2.6),vA.y); o=vec4(uReal>.5?fogged(col,vP):mix(col,fogged(col,vP),HIS_FOG),1.); return; }
 const float R=1.25,CORD=.95; if(c.a<.5&&(far>R*uFine||vQ.x<.01||vQ.x>.99||vQ.y<.01||vQ.y>.99)) discard;
 vec3 U=vec3(0.,cos(uPitch),0.)-vT*sin(uPitch),K=vec3(0.,sin(uPitch),0.)+vT*cos(uPitch); vec3 V=normalize(uEye-vP);
 if(vB.z<=0.){ float sh=moonShadow(vBase+vec3(0.,.7,0.)+uMoonDir*.75);
  float id2; vec2 cc2,T; vec3 v=nn.xyz*2.-1.; float ang=(v.x>0.?.62:-.62)+(v.y<-.2?.5:0.); vec2 k=stitch(sp,ang,1.,6.5,cc2,T,id2); if(id2*.9>vTint.a||k.y>vTint.a*4.-id2*3.) discard;
  if(c.a<.5){ if(far>CORD*uFine) discard; float tw=.55+.45*sin((sp.x+sp.y*1.0)*2.6); vec3 cd=mix(vec3(.030,.022,.050),GOLD*.55,vA.z>1.5?1.:.0); vec3 L=uAmbUp*2.+uMoonCol*sh*.6+pointLights(vP,K,.5); vec3 col=cd*tw*L*1.6+vec3(1.,.85,.6)*pow(tw,6.)*L*(vA.z>1.5?.35:.03); col=mix(col,vec3(2.2,2.3,2.6),vA.y); o=vec4(fogged(sighted(col),vP),1.); return; }
  vec3 n=normalize(vR*v.x+U*v.y+K*v.z); vec3 T3=normalize(vR*T.x+U*T.y),B3=normalize(vR*-T.y+U*T.x); float det=smoothstep(.75,.35,fw); float rnd=sqrt(max(0.,1.-k.x*k.x)); vec3 tn=normalize(n+B3*k.x*.55*det); float body=mix(.92,(.50+.50*rnd)*(.72+.28*smoothstep(0.,.12,k.y)*smoothstep(1.,.88,k.y)),det);
  vec3 alb=c.rgb*c.rgb*vTint.rgb*(.86+.28*id2); vec3 p=vP+n*.10; float dl=max(0.,dot(tn,uMoonDir)*.75+.25); vec3 D,S; silkLights(p,tn,T3,V,.35,D,S); vec3 L=mix(uAmbDown,uAmbUp,n.y*.5+.5)*1.35+uMoonCol*dl*sh+D; float th=dot(T3,normalize(uMoonDir+V)); S+=uMoonCol*pow(max(0.,1.-th*th),20.)*sh*.8;
  vec3 col=alb*L*body*1.15+(alb*.7+vec3(.035))*S*rnd*1.1; float rl=pow(1.-max(0.,dot(n,V)),2.5)*max(0.,dot(n,uMoonDir)+.25); col+=uMoonCol*rl*(.35+.65*sh)*.45*body; col+=c.rgb*c.rgb*nn.a*min(vA.z,1.5)*2.4*(.55+.6*rnd); col=mix(col,vec3(2.2,2.3,2.6),vA.y); col=mix(col,(uAmbUp+uMoonCol*.35)*.9,smoothstep(.055,.0,lap)*.8); col=sighted(col); o=vec4(fogged(col,vP),1.); return; }
 // A vision: the pattern before the silk. Loose basting while it may still change, gold laid down once it will not.
 float cert=vA.w; float dash=step(fract((sp.x-sp.y)*.115+(cert>.5?0.:uTime*.55)),mix(.60,1.,cert)); if(c.a<.5){ float tw=.7+.3*sin((sp.x+sp.y)*2.6); vec3 col=vTint.rgb*(1.55+1.1*cert)*tw*dash; o=vec4(col*vB.z*vTint.a,(.20+.6*dash)*vB.z*vTint.a); return; }
 float lum=dot(c.rgb,vec3(.3,.6,.1)); float row=mod(px.y+floor(cert>.5?0.:(px.x*.0)),cert>.5?2.:4.); float run=step(fract(px.x*.09+px.y*.37+(cert>.5?0.:uTime*.25)),mix(.45,.92,cert)); float fil=step(row,.5)*run; float inner=0.; { vec4 a1=near(tx+vec2(uFine,0)),a2=near(tx+vec2(0,uFine)); inner=step(.16,max(abs(dot(a1.rgb,vec3(.3,.6,.1))-lum),abs(dot(a2.rgb,vec3(.3,.6,.1))-lum)))*a1.a; }
 vec3 col=vTint.rgb*(fil*(.16+.50*lum)*(1.+cert*.9)+inner*.38+.035); o=vec4(col*vB.z*vTint.a,(.36+.14*cert)*vB.z*vTint.a); }
)";
static const char* FS_SPRITE_DEPTH = SHEET_PICK R"(
in vec2 vUV; in vec3 vP; flat in vec3 vBase; flat in vec3 vR,vT; flat in vec4 vTint,vA,vB; in vec2 vQ; uniform vec4 uGrid;
void main(){ float far; vec2 t=vUV/uGrid.yz*vec2(128.,112.)*uFine; if(vTint.a<.4||pick(t,vA.x,far)<.5) discard; }
)";

// The shadow a lamp throws: the actor's own outline laid on the ground.
static const char* VS_CAST = BENT R"(
layout(location=0) in vec2 aQ;
layout(location=4) in vec4 iPos; layout(location=5) in vec4 iAnim; layout(location=6) in vec4 iTint; layout(location=7) in vec4 iA; layout(location=8) in vec4 iB;
uniform mat4 uVP; uniform float uCamYaw,uT; uniform vec4 uCell,uGrid; out vec2 vUV; flat out vec4 vK; flat out vec4 vTint; out float vQy;
void main(){ vec2 d=iB.zw; float dl=length(d); vec2 D=d/max(dl,.001); vec3 T=vec3(D.x,0.,D.y),R=vec3(D.y,0.,-D.x); float face=atan(-D.x,-D.y);
 float rel=iPos.w-face; float o=floor(rel/(PI/4.)+.5); o=mod(o,8.); float flip=1.; if(o>4.5){o=8.-o;flip=-1.;}
 float dt=max(0.,uT-iAnim.w); float fr=floor(dt*iAnim.z); fr=iB.y>0.?mod(fr,iAnim.y):min(fr,iAnim.y-1.); float cell=(iAnim.x+fr)*5.+o; float col=mod(cell,uGrid.x),row=floor(cell/uGrid.x); vec2 q=aQ; vec2 cq=vec2(flip>0.?q.x:1.-q.x,1.-q.y); vUV=(vec2(col,row)+mix(vec2(.002),vec2(.998),cq))*uGrid.yz;
 float s=iB.x; float y=(q.y*uCell.y-uCell.z)*s; float hh=max(y,-.12); vec3 w=iPos.xyz+vec3(0.,.03,0.)-R*((q.x-.5)*uCell.x*s*(1.+max(y,0.)*.10*dl))+T*(hh*dl); vK=iA; vTint=iTint; vQy=max(0.,y)/1.8; gl_Position=uVP*bent(vec4(w,1.)); }
)";
static const char* FS_CAST = SHEET_PICK R"(
in vec2 vUV; flat in vec4 vK; flat in vec4 vTint; in float vQy; layout(location=0) out vec4 o; uniform vec4 uGrid;
void main(){ float far; if(pick(vUV/uGrid.yz*vec2(128.,112.)*uFine,vK.x,far)<.5) discard; float k=vK.y*(1.-vQy*.75); o=vec4(vTint.rgb*k,k); }
)";

static const char* VS_FX = BENT R"(
layout(location=0) in vec2 aQ; layout(location=4) in vec4 iC; layout(location=5) in vec4 iU; layout(location=6) in vec4 iV; layout(location=7) in vec4 iCol; layout(location=8) in vec4 iPar;
uniform mat4 uVP; out vec2 q; flat out vec4 vCol,vPar; flat out float vK; out vec3 vP;
void main(){ q=aQ*2.-1.; vec3 w=iC.xyz+iU.xyz*q.x+iV.xyz*q.y; vP=w; vCol=iCol; vPar=iPar; vK=iC.w; gl_Position=uVP*bent(vec4(w,1.)); }
)";
static const char* FS_FX = R"(
in vec2 q; flat in vec4 vCol,vPar; flat in float vK; in vec3 vP; layout(location=0) out vec4 o; uniform float uTime; uniform vec3 uEye;
void main(){ int k=int(vK+.5); float r=length(q); float a=0.; vec3 add=vec3(0);
 if(k==0){ a=max(0.,1.-r); a=a*a*a; }
 else if(k==1){ // a cut: par = half-angle, sweep 0..1, heat, width
  float an=atan(q.x,q.y); float ha=vPar.x; float t=(an+ha)/(2.*ha); if(t<0.||t>1.||t>vPar.y) discard; float w=vPar.w*(sin(t*PI)*.95+.05); float d=(r-(.86-w*.5)); float body=smoothstep(w,.0,abs(d)); float core=smoothstep(w*.30,0.,abs(d-w*.12)); float n=.75+.25*h21(floor(vec2(t*60.,uTime*20.))); float th=t*46.+d/w*1.6; float sat=.35+.65*smoothstep(.0,.35,min(fract(th),1.-fract(th))*2.); a=(body*body*.75*n+core*1.3*(.6+vPar.z))*sat; add=vec3(core*core)*(.25+vPar.z*1.6); a*=smoothstep(0.,.08,vPar.y-t+.02+step(.99,vPar.y)); }
 else if(k==2){ float w=vPar.x; float d=abs(r-(1.-w)); a=smoothstep(w,0.,d)*(vPar.y>0.?step(fract(atan(q.x,q.y)*vPar.y/6.2832+uTime*vPar.z*.1),.62)*1.4:1.); a+=vPar.w*step(r,1.-w)*.35; }
 else if(k==3){ if(r>1.) discard; float st=(q.x+q.y)*17.; float fill=smoothstep(.0,.3,min(fract(st),1.-fract(st))*2.)*step(fract((q.x-q.y)*2.6+h21(vec2(floor(st),2.))),.86); a=.30*fill+.85*smoothstep(.91,.95,r)*step(fract(atan(q.x,q.y)*7.),.7)+(r<vPar.x?.60*fill:0.); }
 else if(k==4){ float e=1.-abs(q.x); a=pow(e,vPar.x)*smoothstep(1.,vPar.y,abs(q.y)); add=vec3(pow(e,vPar.x*6.))*vPar.z; }
 else if(k==5){ a=smoothstep(1.,.15,r); }
 else if(k==6){ a=step(abs(q.x)+abs(q.y),1.); add=vec3(.3)*a; }
 else if(k==7){ float e=max(abs(q.x),0.); float head=q.y*.5+.5; float ch=q.y*vPar.y*1.6+abs(q.x)*2.2-uTime*3.; a=smoothstep(1.,.86,e)*(step(.90,e)*step(fract(q.y*vPar.y),.66)+step(fract(ch*.5),.22)*(.30+.75*step(head,vPar.x))+.05); a*=smoothstep(1.,.80,q.y); }
 else if(k==8){ float n=fbm(q*2.+vPar.xy+uTime*.15); a=smoothstep(1.,.2,r+n*.7-.2)*n*1.6; }
 else if(k==9){ float an=atan(q.x,q.y); float j=vn(vec2(an*2.2+vPar.y,3.))+.5*vn(vec2(an*7.+vPar.y,1.)); float rays=abs(fract(an*vPar.x/6.2832+vn(vec2(r*5.,vPar.y))*.35)-.5); a=smoothstep(.055*(1.-r),0.,rays)*step(r,j*.8)+smoothstep(.10,.0,abs(r-.45-j*.1))*.4*vPar.z; }
 else if(k==12){ vec2 p=mat2(cos(vPar.x),-sin(vPar.x),sin(vPar.x),cos(vPar.x))*q; float an=atan(p.y,p.x)*1.1141+3.5, s=floor(an); float d=r*cos((an-s-.5)*.8976)/(.80+.10*sin(s*2.4)); if(d>1.) discard; float in_=step(d,.52); float fa=in_>.5?1.3:s*.8976+.45; vec2 fd=vec2(cos(fa),sin(fa)); float th=1.-abs(fract(dot(p,vec2(-fd.y,fd.x))*9.)*2.-1.); vec2 n=mat2(cos(vPar.x),sin(vPar.x),-sin(vPar.x),cos(vPar.x))*vec2(cos((s+.5)*.8976-3.1416),sin((s+.5)*.8976-3.1416)); float l=in_>.5?.95:.62+.50*dot(n,vec2(-.45,.89)); vec3 b=vCol.rgb*l*(.62+.5*th); b=mix(b,vec3(.02,.02,.05),smoothstep(.86,.95,d)); o=vec4(b,1.); return; }
 else if(k==13){ // a flame in satin stitch: par = seed, how far it is only a vision (0..1), speed
  float y=q.y*.5+.5,tm=uTime*vPar.z; float sway=(vn(vec2(y*2.6-tm*1.9,vPar.x))-.5)*1.15*y; float x=q.x+sway; float d=9.;
  for(int i=0;i<3;i++){ float fi=float(i),k=i==0?1.:.52+.16*vn(vec2(tm*1.3,vPar.x+fi*5.)),off=i==0?0.:(i==1?-.44:.42),h=y/k; float w=(i==0?.62:.34)*pow(max(0.,1.-h),.75)*smoothstep(0.,.22,y+.07)*(.72+.56*vn(vec2(y*6.-tm*3.4,vPar.x+7.+fi*3.))); if(w>.002) d=min(d,abs(x-off*(1.-.35*y))/w); }
  if(d>1.) discard;
  float st=x*11.+y*4.+vPar.x; float th=1.-abs(fract(st)*2.-1.); float seg=h21(vec2(floor(st),floor(y*5.-tm*2.2))); float heat=clamp(1.18-d*.85-y*.95+.30*(seg-.5),0.,1.);
  if(vPar.y>.5&&fract(y*9.-tm*1.1+floor(st)*.37)>.62) discard;
  vec3 c=mix(vCol.rgb*vec3(.34,.16,.14),vCol.rgb*vec3(.62,.50,.45),smoothstep(.02,.40,heat)); c=mix(c,vCol.rgb*vec3(.80,1.05,1.0),smoothstep(.48,.92,heat)); if(vPar.y>.5) c=vCol.rgb*(.35+.5*heat); c*=.55+.55*th; float al=vCol.a*smoothstep(1.,.88,d)*(vPar.y>.5?.8:.95); o=vec4(c*al,al*(vPar.y>.5?.25:.92)); return; }
 else if(k==11){ if(r>1.) discard; vec2 p=mat2(cos(vPar.x),-sin(vPar.x),sin(vPar.x),cos(vPar.x))*q; float z=sqrt(1.-r*r); float w=fract((p.x*.8+p.y*.6+z*.5)*4.5), w2=fract((p.x*.7-p.y*.9)*4.); float th=(p.x*p.y>0.?w:w2); th=1.-abs(th*2.-1.); float l=.35+.75*max(0.,dot(vec3(q,z),normalize(vec3(-.5,.7,.6)))); vec3 b=vCol.rgb*(.45+.8*th)*l+vec3(.9,.62,.25)*smoothstep(.10,.03,abs(p.x-.2*p.y))*l; b=mix(b,vec3(.02,.02,.05),smoothstep(.84,.95,r)); o=vec4(b,1.); return; }
 else { float e=abs(q.x); a=smoothstep(1.,0.,e)*(.5+.5*step(.5,fract(q.y*vPar.x-uTime*vPar.y))); a*=1.-.4*abs(q.y); }
 a=max(a,0.); vec3 c=vCol.rgb*a+add*vCol.rgb+add*.5*max(vCol.r,max(vCol.g,vCol.b)); o=vec4(c,clamp(a*vCol.a,0.,1.)); }
)";

static const char* VS_SNOWFALL = R"(
layout(location=0) in vec2 aQ; uniform mat4 uVP; uniform vec3 uCenter,uR,uU; uniform float uT,uUp,uWindK; uniform vec3 uBox; out vec2 q; out float vA;
void main(){ float id=float(gl_InstanceID); vec3 h=vec3(h21(vec2(id,1.)),h21(vec2(id,2.)),h21(vec2(id,3.))); float sp=.55+.9*h21(vec2(id,4.)); vec3 p=h*uBox; p.y+=mix(-1.,1.,uUp)*uT*sp; p.x+=uT*uWindK*(.6+.6*h.y)+sin(uT*.9+id)*.25; p.z+=cos(uT*.7+id*1.7)*.25; p=mod(p-uCenter,uBox)-uBox*.5; vec3 w=uCenter+p; w.y=uCenter.y+p.y+uBox.y*.5-1.; float s=(.014+.022*h21(vec2(id,5.))); q=aQ*2.-1.; w+=uR*(q.x*s)+uU*(q.y*s); gl_Position=uVP*vec4(w,1.); vA=smoothstep(.5,.35,abs(p.x)/uBox.x)*smoothstep(.5,.35,abs(p.z)/uBox.z)*smoothstep(3.5,7.,gl_Position.w); }
)";
static const char* FS_SNOWFALL = R"(
in vec2 q; in float vA; layout(location=0) out vec4 o; uniform vec3 uCol; void main(){ vec2 r=vec2(q.x+q.y,q.x-q.y)*.7071; float a=max(step(abs(r.x),.24)*step(abs(r.y),.95),step(abs(r.y),.24)*step(abs(r.x),.95)); if(a<.5) discard; a=vA*(.65+.35*step(abs(r.x),.24)); o=vec4(uCol*a,a*.5); }
)";

static const char* VS_FULL = R"(out vec2 uv; void main(){ vec2 p=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2)); uv=p; gl_Position=vec4(p*2.-1.,1.,1.); })";

static const char* FS_SKY = R"(
in vec2 uv; layout(location=0) out vec4 o; uniform mat4 uInv; uniform vec3 uEye,uTop,uHor,uMoonCol; uniform float uStars,uAurora,uDisc,uFlip; uniform float uSight,uReal,uDusk,uGlaze;
// A sunset painted with the needle: each stitch has one colour, the one of the sky at its middle. h: how high, w: how near the sun
vec3 dyed(float h){ const vec3 C[8]=vec3[8](vec3(1.55,.98,.36),vec3(1.38,.62,.17),vec3(1.12,.29,.13),vec3(.78,.12,.20),vec3(.42,.07,.29),vec3(.17,.06,.31),vec3(.045,.05,.22),vec3(.012,.018,.09)); const float H[8]=float[8](.05,.105,.15,.195,.25,.315,.41,.60); vec3 c=C[0]; for(int i=1;i<8;i++) c=mix(c,C[i],smoothstep(H[i-1],H[i],h)); return c; }
float wisp(vec2 p){ return vn(p)*.55+vn(p*vec2(2.1,2.3)+7.)*.29+vn(p*vec2(4.7,4.1)+19.)*.16; }
vec3 sunset(vec3 d){ vec3 mr=normalize(cross(vec3(0,1,0),uMoonDir)),mu=cross(uMoonDir,mr); float az=atan(d.x,-d.z); float sway=(vn(vec2(az*1.7,d.y*3.))+.5*vn(vec2(az*4.1,d.y*6.+9.)))*.9; vec2 s=vec2(az*11.,d.y*13.+sway),cc,T; float id; float w=.052; vec2 k=stitch(s,0.,w,w*17.,cc,T,id);
 float y=(cc.y-sway+(id-.5)*.30)/13.,sd=max(0.,dot(d,uMoonDir)),near=pow(sd,7.),r=length(vec2(dot(d,mr),dot(d,mu)));
 vec3 c=dyed(max(0.,y-.060*near+.050*(1.-sd))); c+=vec3(1.2,.62,.18)*(.12*pow(sd,26.)+.30*pow(sd,150.));
 float an=atan(dot(d,mr),dot(d,mu)); float ray=smoothstep(.50,.86,vn(vec2(an*5.2,uTime*.05))*.7+vn(vec2(an*13.,3.-uTime*.03))*.3); c+=vec3(1.1,.50,.20)*ray*exp(-r*3.4)*smoothstep(.10,.2,r)*.55;
 // clouds: long, lit from under, gold on the side of the sun and violet behind
 vec2 q=vec2(az*2.0+uTime*.0035,y*12.5); float n=wisp(q+vec2(0.,wisp(q*.5)*1.6)),den=smoothstep(.50,.64,n)*smoothstep(.03,.10,y)*(1.-smoothstep(.40,.62,y)); vec2 to=normalize(vec2(dot(uMoonDir,vec3(cos(az),0.,sin(az))),uMoonDir.y-y-.12)+1e-4); float n2=wisp(q+to*vec2(.10,.34)+vec2(0.,wisp(q*.5)*1.6)),lit=clamp((n-n2)*6.5+.32,0.,1.);
 vec3 dark=mix(vec3(.20,.055,.20),vec3(.09,.04,.20),smoothstep(.12,.34,y)),fire=mix(vec3(1.9,.92,.32),vec3(1.25,.26,.24),smoothstep(.08,.30,y+.10*(1.-near))); c=mix(c,mix(dark,fire,lit*(.45+.55*near+.25*(1.-smoothstep(.1,.3,y)))),den*.94);
 // the other moon of this world, very large and very far, with its ring
 { vec3 o=normalize(vec3(.375,.285,-.86)),ox=normalize(cross(vec3(0,1,0),o)),oy=cross(o,ox); vec2 p=vec2(dot(d,ox),dot(d,oy)); if(dot(d,o)>0.){ const float R=.082; float e=length(p); if(e<R){ float z=sqrt(max(0.,1.-e*e/(R*R))); vec3 nn=vec3(p/R,z); float day=smoothstep(-.10,.75,dot(nn,normalize(vec3(.80,-.42,.30)))); float weave=.82+.18*sin(p.y/R*46.+3.*vn(p*60.)); c=mix(c,mix(c*1.05+vec3(.02,.01,.05),vec3(1.15,.74,.66)*weave,day),.80); }
   vec2 g=mat2(.94,-.34,.34,.94)*p; float el=length(g*vec2(1.,4.6)),front=g.y<0.?1.:step(R,e); float ring=smoothstep(.118,.124,el)*(1.-smoothstep(.158,.164,el))*(.45+.55*step(.35,fract(el*150.))); c=mix(c,vec3(1.25,.72,.62),ring*front*.60); } }
 c*=(.80+.36*id)*(.70+.30*sqrt(max(0.,1.-k.x*k.x))); return c; }
// The sky is the bare cloth, with the few things that were sewn on it first.
void main(){ vec4 a=uInv*vec4(uv*2.-1.,1.,1.); vec3 d=normalize(a.xyz/a.w-uEye); if(uFlip>0.) d.y=-d.y; if(uReal>.5){ o=vec4(heaven(d),1.); return; } vec2 s=vec2(atan(d.x,-d.z)*9.,d.y*10.); float px=length(fwidth(s))*.7; float t=clamp(d.y*1.6+.05,0.,1.); vec3 base=mix(uHor,uTop,pow(t,.55));
 vec2 cc,T; float id; float w=.075; vec3 v=vor(s*.16+vec2(vn(s*.3),0.)*.6); vec2 k=stitch(s,floor(v.z*5.)*.16-.3,w,w*16.,cc,T,id); float band=pow(clamp(cc.y/16.+.05,0.,1.),.55); vec3 c=mix(uHor,uTop,floor(band*9.+id*1.1)/9.)*(.62+.6*id)*(.45+.55*sqrt(max(0.,1.-k.x*k.x))); if(uDusk>0.) c=mix(c,sunset(d),uDusk);
 vec2 g=floor(s*1.7); vec2 f=fract(s*1.7)-.5-(h22(g)-.5)*.5; float hs=h21(g+7.); if(hs>.72&&uStars>0.){ float z=(.08+.16*fract(hs*37.)); vec2 r=vec2(f.x+f.y,f.x-f.y)*.7071; float st=max(max(step(abs(f.x),.018)*step(abs(f.y),z),step(abs(f.y),.018)*step(abs(f.x),z)),max(step(abs(r.x),.013)*step(abs(r.y),z*.6),step(abs(r.y),.013)*step(abs(r.x),z*.6))); c+=vec3(.95,.90,.75)*st*uStars*(uDusk>0.?smoothstep(.22,.46,d.y)*1.5:1.)*(.55+.45*sin(uTime*1.3+hs*90.)); }
 vec3 mr=normalize(cross(vec3(0,1,0),uMoonDir)),mu=cross(uMoonDir,mr); vec2 mp=vec2(dot(d,mr),dot(d,mu))*step(0.,dot(d,uMoonDir))+step(dot(d,uMoonDir),0.)*9.; float r=length(mp); float R=uDusk>0.?.098:.085; if(uDusk>0.&&uDisc>0.&&r<R*1.4){ float ring=fract(r/R*13.),an=atan(mp.x,mp.y),seam=step(.10,fract(an*5.+floor(r/R*13.)*.5)); vec3 hot=mix(vec3(1.75,.42,.12),vec3(2.0,1.35,.50),smoothstep(-.8,.7,mp.y/R)); if(r<R) c=hot*(.72+.28*sqrt(max(0.,1.-pow(ring*2.-1.,2.))))*(.82+.18*seam)*uDisc; else { float g=(r/R-1.)/.4; c+=vec3(1.3,.62,.20)*(1.-g)*(1.-g)*(.55+.45*step(.4,fract(an*64./6.2832))); } } else if(uDusk<=0.&&uDisc>0.&&r<R*1.75){ float an=atan(mp.x,mp.y); float ring=fract(r/R*11.); float seam=step(.12,fract(an*4.+floor(r/R*11.)*.5)); if(r<R) c=vec3(2.3,1.75,.85)*(.35+.65*sqrt(max(0.,1.-pow(ring*2.-1.,2.))))*(.55+.45*seam)*uDisc; else if(fract(an*24./6.2832)<.32&&r>R*1.12&&r<R*(mod(floor(an*24./6.2832),2.)>.5?1.7:1.4)) c+=vec3(1.5,1.1,.5)*uDisc; }
 if(uAurora>0.){ for(int i=0;i<3;i++){ float fi=float(i); float tx=floor(s.x*7.+fi*.33); float y=2.4+1.5*fi+1.1*sin(tx*.12698+uTime*.22+fi*2.)+.5*sin(tx*.31746-uTime*.3); float dd=s.y-y; float ln=2.+3.*h21(vec2(tx,fi)); float cur=step(0.,dd)*step(dd,ln)*(1.-dd/ln); float e=fract(s.x*7.+fi*.33)*2.-1.; cur*=sqrt(max(0.,1.-e*e))*(.4+.6*h21(vec2(tx,fi+3.))); c+=mix(vec3(.08,1.,.55),vec3(.65,.22,1.),clamp(dd/3.5,0.,1.))*cur*uAurora*(.75-.15*fi); } }
 float gl=dot(c,vec3(.25,.6,.15)); c=mix(c,vec3(.30,.34,.72)*gl*.55,uSight); if(uFlip>0.) c*=uGlaze; o=vec4(c,1.); }
)";

static const char* FS_AIR = R"(
in vec2 uv; layout(location=0) out vec4 o; uniform highp sampler2D uDepth; uniform mat4 uInv; uniform float uShaftK,uAirK; uniform float uGround;
void main(){ float z=texture(uDepth,uv).r; vec4 a=uInv*vec4(uv*2.-1.,z*2.-1.,1.); vec3 p=a.xyz/a.w; vec3 d=p-uEye; float L=min(length(d),60.); d=normalize(d); vec3 c=vec3(0);
 for(int i=0;i<uLN;i++){ vec3 l=uLP[i].xyz-uEye; float b=dot(l,d); float h=sqrt(max(.02,dot(l,l)-b*b)); float s=(atan((L-b)/h)+atan(b/h))/h; float r=uLP[i].w; s*=smoothstep(r*.9,0.,h); c+=uLC[i].rgb*s; }
 c*=uAirK*.007; float j=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))); float sh=0.; float M=min(L,34.); float t0=max(0.,(uEye.y-uGround-9.)/max(.05,-d.y)); t0=min(t0,M); const int N=16; for(int i=0;i<N;i++){ float t=t0+(M-t0)*(float(i)+j)/float(N); vec3 q=uEye+d*t; vec4 s=uShadowM*vec4(q,1.); vec3 k=s.xyz*.5+.5; float v=(k.x<0.||k.y<0.||k.x>1.||k.y>1.)?.7:texture(uShadow,k); sh+=v*exp(-max(0.,q.y-uGround)*.22)*(.6+.8*vn(q.xz*.5+uTime*.12)); }
 c+=uMoonCol*sh/float(N)*(M-t0)*uShaftK*.0018; o=vec4(c*(1.-uSight*.6),1.); }
)";
static const char* FS_DOWN = R"(
in vec2 uv; layout(location=0) out vec4 o; uniform sampler2D uTex; uniform vec2 uPx; uniform float uFirst;
vec3 s(vec2 d){ vec3 c=texture(uTex,uv+d*uPx).rgb; if(uFirst>0.) c=min(c,vec3(9.)); return c; }
void main(){ vec3 c=s(vec2(0))*.125; c+=(s(vec2(-1,-1))+s(vec2(1,-1))+s(vec2(-1,1))+s(vec2(1,1)))*.125; c+=(s(vec2(-2,0))+s(vec2(2,0))+s(vec2(0,-2))+s(vec2(0,2)))*.0625; c+=(s(vec2(-2,-2))+s(vec2(2,-2))+s(vec2(-2,2))+s(vec2(2,2)))*.03125; o=vec4(c,1.); }
)";
static const char* FS_UP = R"(
in vec2 uv; layout(location=0) out vec4 o; uniform sampler2D uTex; uniform vec2 uPx; uniform float uK;
void main(){ vec3 c=texture(uTex,uv).rgb*4.; c+=(texture(uTex,uv+vec2(1,0)*uPx).rgb+texture(uTex,uv-vec2(1,0)*uPx).rgb+texture(uTex,uv+vec2(0,1)*uPx).rgb+texture(uTex,uv-vec2(0,1)*uPx).rgb)*2.; c+=texture(uTex,uv+uPx).rgb+texture(uTex,uv-uPx).rgb+texture(uTex,uv+vec2(1,-1)*uPx).rgb+texture(uTex,uv+vec2(-1,1)*uPx).rgb; o=vec4(c/16.*uK,uK); }
)";
static const char* FS_POST = R"(
in vec2 uv; layout(location=0) out vec4 o; uniform sampler2D uHdr,uBloom,uSoft,uSoft2,uAir; uniform highp sampler2D uDepth; uniform mat4 uInv; uniform vec3 uEye; uniform float uTime;
uniform vec4 uP0,uP1,uP2; uniform vec4 uFade; uniform vec3 uLift,uGain; uniform vec2 uRes;
vec3 aces(vec3 x){ return clamp((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14),0.,1.); }
vec3 at(vec2 q){ vec4 a=uInv*vec4(q*2.-1.,texture(uDepth,q).r*2.-1.,1.); return a.xyz/a.w; }
float corners(vec2 q){ vec3 P=at(q); vec2 e=1./vec2(textureSize(uDepth,0)); vec3 a=at(q+vec2(e.x,0.))-P,a2=P-at(q-vec2(e.x,0.)),b=at(q+vec2(0.,e.y))-P,b2=P-at(q-vec2(0.,e.y)); if(dot(a2,a2)<dot(a,a)) a=a2; if(dot(b2,b2)<dot(b,b)) b=b2; vec3 n=normalize(cross(a,b)); float L=length(P-uEye); if(L>60.) return 1.; float r=clamp(.62/L,.004,.16),t=6.2832*fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))),s=0.; for(int i=0;i<12;i++){ float k=(float(i)+.5)/12.; vec2 d=vec2(cos(t+k*15.),sin(t+k*15.))*r*sqrt(k)*vec2(uRes.y/uRes.x,1.)*1.6; vec3 v=at(clamp(q+d,.001,.999))-P; float l=dot(v,v); s+=max(0.,dot(v,n)-.02*L*.1)/(sqrt(l)+.02)*smoothstep(1.4,.2,sqrt(l)); } return clamp(1.-s/12.*1.7,0.,1.); }
void main(){ vec2 p=uv; float rw=uP1.w; if(rw>0.){ float b=floor(p.y*90.); p.x+=(h21(vec2(b,floor(uTime*30.)))-.5)*.05*rw*step(.6,h21(vec2(b,floor(uTime*17.)))); p.y+=sin(p.y*7.+uTime*40.)*.002*rw; }
 float ab=uP0.w; vec2 c=p-.5; vec3 col; vec2 off=c*ab*.02; if(ab>.001) col=vec3(texture(uHdr,p+off).r,texture(uHdr,p).g,texture(uHdr,p-off).b); else col=texture(uHdr,p).rgb;
 if(uP2.z>.5) col*=corners(p);
 float z=texture(uDepth,p).r; vec4 a=uInv*vec4(p*2.-1.,z*2.-1.,1.); float L=length(a.xyz/a.w-uEye); float coc=clamp((abs(L-uP1.x)-uP1.x*.28)/(uP1.x*.75),0.,1.)*uP1.y; vec3 s1=texture(uSoft,p).rgb,s2=texture(uSoft2,p).rgb; col=mix(col,mix(s1,s2,smoothstep(.4,1.,coc)),smoothstep(0.,.55,coc));
 vec3 bl=texture(uBloom,p).rgb; col+=texture(uAir,p).rgb; col+=max(vec3(0.),bl-.22)*.26*uP0.y; col=mix(col,bl,.025*uP0.y);
 col*=uP0.x; col=col*uGain+uLift*.02; col=aces(col); col=pow(col,vec3(1./2.2)); float g=dot(col,vec3(.3,.6,.1)); col=mix(vec3(g),col,1.12-.25*rw);
 float vg=dot(c*vec2(1.1,1.),c*vec2(1.1,1.)); col*=1.-uP0.z*smoothstep(.10,.62,vg)*.85; float si=uP1.z; col=mix(col,col+vec3(.10,.08,.28)*smoothstep(.08,.5,vg),si); 
 col+=(h21(gl_FragCoord.xy+fract(uTime)*61.)-.5)*.022*uP2.x; if(rw>0.) col*=1.-.18*rw*step(.5,fract(gl_FragCoord.y*.25)); col=mix(col,uFade.rgb,uFade.a); float lb=uP2.y*.105; float ed=min(uv.y,1.-uv.y); if(ed<lb&&uP2.z>.5) col=vec3(0.); else if(ed<lb){ vec2 sc=uv*vec2(uRes.x/uRes.y,1.); vec2 w=sc*150.; float we=mod(floor(w.x)+floor(w.y),2.)>.5?1.-abs(fract(w.x)-.5):1.-abs(fract(w.y)-.5); col=vec3(.030,.038,.085)*we; float de=abs(ed-lb+.010); if(de<.0022&&fract(sc.x*26.)<.62) col=vec3(.80,.58,.26)*(1.-de/.0036); } o=vec4(col,1.); }
)";

// A television, from near (Frame::tube): a curved glass, lines, three colours side by side, colours that run a little to the right, a bar that climbs for ever;
// then whoever looks at it, in the glass. uBox: its middle and half its size, on 1280 x 720; uK: warm, snow, glass.
static const char* FS_TUBE = R"(
in vec2 uv; layout(location=0) out vec4 o; uniform sampler2D uPic,uGlass; uniform vec4 uBox,uK; uniform vec2 uRes; uniform float uTime;
vec3 pic(vec2 t){ vec2 m=step(vec2(0.),t)*step(t,vec2(1.)); return texture(uPic,vec2(t.x,1.-t.y)).rgb*m.x*m.y; }
float luma(vec3 c){ return dot(c,vec3(.30,.59,.11)); }
void main(){ vec2 s=vec2(uv.x*1280.,(1.-uv.y)*720.),p=(s-uBox.xy)/uBox.zw,q=p*(1.+vec2(.020,.028)*p.yx*p.yx); vec2 a=abs(q)*uBox.zw-(uBox.zw-30.); float d=length(max(a,0.))+min(max(a.x,a.y),0.)-30.,px=720./uRes.y;
 float on=uK.x,open=max(smoothstep(.30,1.,on),.006),snow=uK.y; vec2 t=vec2(q.x,q.y/open)*.5+.5; float line=floor(t.y*236.),beat=floor(uTime*24.);
 t.x+=(h21(vec2(line,beat))-.5)*(.0009+.045*snow*snow); float bar=fract(t.y-uTime*.11),roll=smoothstep(0.,.05,bar)*smoothstep(.16,.05,bar); t.x+=roll*.0016;
 vec2 e=vec2(1./1280.,0.); vec3 c=pic(t); float y=luma(c)*1.16-.08*(luma(pic(t-e*1.6))+luma(pic(t+e*1.6))); vec3 run=(pic(t-e*1.5)+pic(t-e*3.5)+pic(t-e*6.)+c)*.25; c=max(vec3(0.),y+(run-luma(run))*1.18); c+=pic(t-e*17.)*.035;   // an echo, as with an old aerial
 vec3 round_=(pic(t+vec2(.006,.009))+pic(t+vec2(-.007,.008))+pic(t+vec2(.008,-.008))+pic(t+vec2(-.006,-.010)))*.25; c+=round_*round_*.22;      // what is bright spills over
 float noise=h21(vec2(floor(s.x*.5),floor(s.y*.5))+beat*7.3); c=mix(c,vec3(noise*noise*.85)*(.7+.6*roll),snow); c+=(noise-.5)*.035; c*=1.+.07*roll;
 c*=.84+.16*sin(t.y*236.*6.2832); float trio=mod(floor(gl_FragCoord.x/max(1.,floor(uRes.y/720.+.5))),3.); c*=vec3(trio<.5?1.10:.95,trio>.5&&trio<1.5?1.10:.95,trio>1.5?1.10:.95); c*=1.13*(1.-.30*dot(p*p,p*p)*.5)*(.985+.015*sin(uTime*377.));
 if(on<1.){ float k=step(abs(q.y),open); c*=k*smoothstep(.0,.35,on); c+=vec3(.75,.9,1.)*k*pow(1.-on,2.)*step(.02,on)*smoothstep(1.,.2,abs(q.x)*(1.3-on)); }
 vec4 g=texture(uGlass,uv); vec3 seen=g.rgb*vec3(.86,.94,1.06); float dark=1.-smoothstep(.03,.62,luma(mix(c,round_,.7))); float k=uK.z*mix(.34,1.,dark); c=c*(1.-.30*g.a*uK.z)+vec3(.012,.015,.022)+seen*k;
 c+=vec3(.030,.034,.042)*smoothstep(.0,.9,1.-length((p-vec2(-.62,-.66))*vec2(1.4,1.9)));      // the lamp of the shop, far behind
 float in_=1.-smoothstep(-px,px,d); vec3 L=(pic(vec2(.07,.2))+pic(vec2(.16,.5))+pic(vec2(.07,.8)))/3.,R=(pic(vec2(.93,.2))+pic(vec2(.84,.5))+pic(vec2(.93,.8)))/3.,U=(pic(vec2(.3,.08))+pic(vec2(.5,.16))+pic(vec2(.7,.08)))/3.,D=(pic(vec2(.3,.92))+pic(vec2(.5,.84))+pic(vec2(.7,.92)))/3.;      // what it throws on its own box, and on the wall
 vec2 n=clamp(q*.5+.5,0.,1.); float side=smoothstep(-.25,.25,abs(q.x)-abs(q.y)); vec3 near=mix(mix(U,D,smoothstep(.2,.8,n.y)),mix(L,R,smoothstep(.2,.8,n.x)),side)*smoothstep(.2,1.,on)*(1.-snow*.5)+vec3(.10)*snow;
 vec3 box=vec3(.020,.020,.024)*(1.+.9*(1.-uv.y))+near*.20*exp(-max(d,0.)/9.); box*=.75+.25*smoothstep(34.,30.,d); vec3 room=vec3(.006,.007,.010)+near*.085*exp(-max(d-34.,0.)/70.); vec3 out_=mix(box,room,smoothstep(33.-px,33.+px,d)); out_+=vec3(.05,.055,.065)*smoothstep(1.6,.2,abs(d-33.))*step(q.y,0.)*.6;
 o=vec4(mix(out_,c,in_),1.); }
)";

// A great technique, over the whole screen (Frame::arcana). Everything here is drawn in screen units, 1280 by 720.
static const char* FS_ARCANA = R"(
in vec2 uv; layout(location=0) out vec4 o; uniform sampler2D uArt0,uArt1; uniform float uTime; uniform vec4 uA,uB; uniform vec4 uRect[2],uHand[2],uCol[2],uDeep[2],uLine[40];
float ns(vec2 p){ vec2 i=floor(p),f=fract(p); f=f*f*(3.-2.*f); return mix(mix(h21(i),h21(i+vec2(1,0)),f.x),mix(h21(i+vec2(0,1)),h21(i+vec2(1,1)),f.x),f.y); }
float cloud(vec2 p){ return ns(p)*.55+ns(p*2.1+7.)*.3+ns(p*4.3+3.)*.15; }
vec4 art(int q,vec2 s){ vec2 t=(s-uRect[q].xy)/uRect[q].zw; if(t.x<0.||t.y<0.||t.x>1.||t.y>1.) return vec4(0.); return q==0?textureLod(uArt0,t,0.):textureLod(uArt1,t,0.); }
// Desiris: a perfect crystal turning over her palm (uDeep.w: 0 none; 1..2 it grows; over 2: the seconds since it burst). Flat tones and ink, like the drawing it stands in.
float sg(vec2 p,vec2 a,vec2 b){ p-=a; b-=a; return length(p-b*clamp(dot(p,b)/dot(b,b),0.,1.)); }
float arm(vec2 q){ q.y=abs(q.y); float e=sg(q,vec2(0.),vec2(.92,0.))-.040; e=min(e,sg(q,vec2(.30,0.),vec2(.41,.19))-.034); e=min(e,sg(q,vec2(.48,0.),vec2(.65,.29))-.032); e=min(e,sg(q,vec2(.70,0.),vec2(.80,.17))-.028); return min(e,(abs(q.x-.95)*.8+q.y*1.5-.085)*.6); }
vec2 six(vec2 p){ float a=mod(atan(p.y,p.x)+.5236,1.0472)-.5236; return length(p)*vec2(cos(a),sin(a)); }
float crystal(vec3 p){ vec2 q=six(p.xy); float e=min(arm(q),abs(q.x*.866+abs(q.y)*.5-.17)-.030); e=min(e,q.x*.866+abs(q.y)*.5-.075); vec2 w=vec2(e,abs(p.z)-.016-1.1*clamp(-e,0.,.05)); return min(max(w.x,w.y),0.)+length(max(w,0.))-.008; }
vec2 f0(int i){ return vec2(float(i)*37.,float(i)*11.); }
vec4 flake(vec2 d,float R,float grow){ vec2 p=d*vec2(1.,-1.)/R; if(dot(p,p)>1.35) return vec4(0.); float a=uTime*1.5,c=cos(a),n=sin(a),tc=cos(.38),ts=sin(.38); vec3 o=vec3(p,1.3),v=vec3(0.,0.,-1.),L=normalize(vec3(-.5,.75,.6)); float t=0.,e=1.,near=1.;
#define TURN(k) k.yz=vec2(k.y*tc-k.z*ts,k.y*ts+k.z*tc); k.xz=vec2(k.x*c-k.z*n,k.x*n+k.z*c);
 TURN(o) TURN(v) TURN(L) for(int i=0;i<46;i++){ e=crystal(o+v*t); near=min(near,e); if(e<.004||t>2.6) break; t+=e*.8; }
 if(e>=.004) return vec4(.02,.02,.10,1.)*smoothstep(.034,.022,near)*grow; vec3 q=o+v*t; vec2 h=vec2(.006,0.); vec3 N=normalize(vec3(crystal(q+h.xyy)-crystal(q-h.xyy),crystal(q+h.yxy)-crystal(q-h.yxy),crystal(q+h.yyx)-crystal(q-h.yyx)));
 float l=max(dot(N,L),0.)*.75+.25*max(0.,dot(N,-v))+.9*pow(max(dot(reflect(v,N),L),0.),14.)+.22*sin(length(q.xy)*21.-uTime*2.); vec3 k=l<.22?vec3(.10,.24,.62):l<.50?vec3(.28,.62,.95):l<.86?vec3(.70,.93,1.):vec3(1.); return vec4(k,1.)*grow; }
float shard(vec2 p,float a,float L){ p=mat2(cos(a),-sin(a),sin(a),cos(a))*p; return max(abs(p.x)*1.0+(p.y-L)*.26,-p.y-L*.6); }
vec4 burst(vec2 d,float R,float b){ vec4 o=vec4(0.); float go=1.-exp(-b*3.4); vec2 q=six(d*vec2(1.,-1.)/R); q.x-=go*5.2; float w=q.x>-.6?arm(q*(1.-.25*go)):1.; if(w<.03) o=vec4(w>0.?vec3(.02,.02,.10):q.y>0.?vec3(1.):vec3(.55,.85,1.),1.);
 for(int i=0;i<26;i++){ float f=float(i),h=h21(vec2(f,5.)),g=h21(vec2(f,9.)),a=f*2.39996+h; float L=R*(.10+.26*g*g)*(1.+2.2*go*h); vec2 c=vec2(cos(a),sin(a))*R*(.2+go*(2.2+6.5*h))+vec2(0.,b*b*90.); if(dot(d-c,d-c)>(L+14.)*(L+14.)) continue; float e=shard(d-c,a*2.+b*(3.+9.*g)*(h>.5?1.:-1.),L); if(e<3.) o=vec4(e>0.?vec3(.02,.02,.10):e>-L*.10?vec3(1.):h>.6?vec3(.75,.95,1.):vec3(.30,.62,.95),1.); }
 return o*smoothstep(1.5,1.1,b); }
vec3 panel(int q,vec2 s){ vec3 C=uCol[q].rgb,D=uDeep[q].rgb; vec2 H=uHand[q].xy,d=s-H; float ice=uDeep[q].w,b=ice-2.,FR=uRect[q].w*.176; if(ice<-.5){ vec4 A=art(q,s); vec3 c=D*(1.-A.a)+A.rgb; for(int i=0;i<3;i++){ float f=float(i),z=60.-14.*f; vec2 p=s+vec2(sin(uTime*.5+f)*22.,-uTime*(26.+20.*f)),g=floor(p/z)+f*17.,u=(fract(p/z)-.5)*z-(vec2(h21(g),h21(g+3.))-.5)*z*.6; c+=vec3(.62,.70,.95)*step(.80,h21(g+7.))*smoothstep(2.6-.5*f,.8,length(u))*.7*step(-1.5,ice); } if(ice>-1.5) c+=C*exp(-dot(d,d)/9000.)*(.5+.5*sin(uTime*1.7)); return c; }   /* a page that nobody casts: a drawing, silence, and snow */ if(b>0.){ float l=length(d),wave=(l-b*1150.)/70.; s-=d/max(l,1.)*34.*exp(-wave*wave)*exp(-b*1.2); d=s-H; } float r=length(d),an=atan(d.y,d.x),go=uHand[q].w,k=uA.z; vec2 mid=vec2(uRect[q].x+uRect[q].z*.5,300.);
 float m=length((s-mid)*vec2(.8,1.)); vec3 col=D*(1.25-.8*smoothstep(80.,760.,m));
 float cl=cloud(vec2(s.x*.004+uTime*.05,s.y*.0024+uTime*.35)+float(q)*9.); col+=C*pow(cl,3.)*mix(.55,.9,go);
 vec2 g=s/26.; float st=h21(floor(g)+float(q)*31.); col+=vec3(.8,.9,1.)*step(.93,st)*smoothstep(.16,.0,length(fract(g)-.5))*(.5+.5*sin(uTime*3.+st*90.))*(1.-go);
 if(go<.5){ int n=int(uHand[q].z); float sew=k*1.7*float(n); for(int i=0;i<n;i++){ vec4 l=uLine[q*20+i]; vec2 a=l.xy,b=l.zw,e=b-a; float L=length(e),t=clamp(dot(s-a,e)/(L*L),0.,1.),dd=length(s-a-e*t),on=clamp(sew-float(i),0.,1.); if(t<=on&&on>0.){ float dash=smoothstep(.10,.20,abs(fract(t*L/26.)-.5)); col+=(C*.6+.4)*(smoothstep(3.4,1.6,dd)*dash+.22*smoothstep(26.,0.,dd))*.95; } float kn=min(length(s-a),length(s-b)*(on>=1.?1.:99.)); if(on>0.) col+=(C*.4+.6)*(smoothstep(7.,4.,kn)+.4*smoothstep(26.,0.,kn)); }
  if(ice<.5){ float c=floor(an*28.),sp=h21(vec2(c,3.)),ph=fract(uTime*(1.1+sp)+sp*7.),R=mix(620.,40.,ph*ph); float ray=smoothstep(.34,.0,abs(fract(an*28.)-.5))*smoothstep(70.,0.,abs(r-R))*step(.45,sp); col+=C*ray*1.3*smoothstep(.05,.3,k); } }
 else { float c=floor(an*46.),sp=h21(vec2(c,floor(uTime*18.))),w=smoothstep(.5,.12,abs(fract(an*46.)-.5)); float ray=w*step(.42,sp)*smoothstep(120.+300.*sp,520.+200.*sp,r); col=mix(col,C*.75+.25,ray*.85*(b>0.?exp(-b*1.6):1.)); float R=b>0.?b*1150.:60.+k*1500.; col+=C*smoothstep(90.,0.,abs(r-R))*(1.-k)*1.6; col+=C*.9*exp(-r/170.)*(1.4-k); }
 vec4 A=art(q,s); float aura=0.; if(A.a<.996) for(int i=0;i<10;i++){ float a=float(i)*.6283+uTime; vec2 of=vec2(cos(a),sin(a))*(14.+8.*ns(s*.02+vec2(0.,uTime*3.))); aura+=art(q,s+of+vec2(0.,12.)).a; } aura/=10.;
 col+=C*aura*mix(.75,1.1,go); vec3 P=A.rgb*(1.-.12*go); float lit=exp(-r/(go>.5?330.:210.))*(go>.5?.55*(1.3-k):.15+.6*k*k); P+=A.a*C*lit*.7; col=col*(1.-A.a)+P;
 if(ice<.5&&go<.5){ float R=8.+40.*k*k; float pu=.85+.15*sin(uTime*40.); col+=(C*.7+.3)*(exp(-r/(R*pu))*1.5*k+smoothstep(.12,.0,abs(fract(an*.955+uTime*.35)-.5))*exp(-r/90.)*k*.5); }
 if(ice>.5){ for(int i=0;i<3;i++){ float f=float(i),z=54.-13.*f; vec2 p=s+vec2(sin(uTime*.4+f)*26.-(b>0.?b*900.:0.),-uTime*(38.+22.*f)); vec2 g=floor(p/z)+f*17.,u=(fract(p/z)-.5)*z-(vec2(h21(g),h21(g+3.))-.5)*z*.6; col+=vec3(.7,.88,1.)*step(.72,h21(g+7.))*smoothstep(2.6-.5*f,.8,length(u))*.8; }   // it snows on her page, slowly
  float gr=smoothstep(0.,1.,ice-1.); if(b<=0.){ col+=C*exp(-r/(FR*1.1))*.42*gr; vec4 f=flake(d+vec2(0.,FR*(.10*sin(uTime*1.3)+.5*(1.-gr))),FR*(.35+.65*gr),gr); col=col*(1.-f.a)+f.rgb; }
  else { float w=(r-b*1150.)/9.; col+=vec3(.8,.95,1.)*exp(-w*w)*exp(-b*1.3); vec4 f=burst(d,FR,b); col=col*(1.-f.a)+f.rgb; vec2 u=abs(s/vec2(1280.,720.)-.5)*2.; float fern=0.; for(int i=0;i<3;i++){ float g=float(i)*1.0472+.35; vec2 z=mat2(cos(g),-sin(g),sin(g),cos(g))*s; fern=max(fern,1.-abs(2.*ns(z*vec2(.011,.16)+f0(i))-1.)); } fern=pow(fern,5.); float e=max(u.x,u.y)+.30*fern*smoothstep(.5,1.,max(u.x,u.y))+.12*cloud(s*.012),fz=smoothstep(0.,.30,e-1.30+.30*smoothstep(.1,1.2,b)); col=mix(col,vec3(.80,.93,1.),fz*(.25+.6*fern));   // frost creeps in from the edges, in needles
   float li=exp(-b*1.25),sh=pow(ns(vec2(an*5.+uTime*.25,3.))*.6+ns(vec2(an*13.-uTime*.4,8.))*.4,3.); col+=vec3(.86,.95,1.)*(2.1*li*exp(-r/(110.+820.*li))+3.4*sh*li*exp(-r/(260.+900.*li)));    // an immense light, and shafts of it
   if(b<.11){ float ink=A.a*step(dot(A.rgb,vec3(.3,.6,.1)),.40); col=mix(vec3(1.),vec3(.03,.03,.13),ink*(1.-smoothstep(420.,60.,r)*.9)); } } }   // the first instant: white, and what the light has not eaten yet
 return col; }
void main(){ vec2 s=vec2(uv.x,1.-uv.y)*vec2(1280.,720.); float shake=(uA.y>.5?(1.-uA.z)*9.:uA.z*2.); s+=vec2(sin(uTime*83.),cos(uTime*97.))*shake;
 int q=0; float seam=1e5; if(uB.x>0.){ seam=s.x-640.+(s.y-360.)*.30; if(seam>0.) q=1; }
 if(uB.y>0.){ float t=s.x*.82-(720.-s.y)*.57-240.,jag=(ns(vec2((s.x*.57+s.y*.82)*.03,2.))-.5)*70.,e=uB.y*uB.y*1000.; seam=e-abs(t-60.+jag); if(seam>0.) q=1; }
 vec3 col=panel(q,s); if(uB.x>0.||(uB.y>0.&&uB.y<1.)){ float a=abs(seam); col=mix(col,vec3(1.),smoothstep(6.,3.,a)); col+=(uCol[0].rgb+uCol[1].rgb)*.35*smoothstep(40.,0.,a); }
 float vg=length((uv-.5)*vec2(1.1,1.)); col*=1.-.55*smoothstep(.38,.75,vg); col=mix(col,vec3(1.),uA.w);
 float w=(uv.x*.62+uv.y*.38)*1.25+.12*(ns(uv*vec2(9.,26.))-.5),e=uA.x*1.5-w; float a=smoothstep(0.,.012,e); col=mix(uCol[0].rgb*.6+.5,col,smoothstep(.0,.07,e)); if(uA.x>=1.) { a=1.; } if(uDeep[0].w<-.5){ col=panel(0,s)*(1.-.45*smoothstep(.42,.8,vg)); a=smoothstep(0.,1.,uA.x); } o=vec4(clamp(col,0.,1.)*a,a); }
)";
static const char* VS_UI = R"(
layout(location=0) in vec2 aQ; layout(location=4) in vec4 iR; layout(location=5) in vec4 iUV; layout(location=6) in vec4 iC; layout(location=7) in vec4 iP; uniform vec2 uScreen; out vec2 uv,q; flat out vec4 c,p; flat out vec2 sz;
void main(){ q=aQ; uv=mix(iUV.xy,iUV.zw,aQ); c=iC; p=iP; sz=iR.zw; vec2 s=iR.xy+aQ*iR.zw; vec2 n=vec2(s.x/uScreen.x*2.-1.,1.-s.y/uScreen.y*2.); gl_Position=vec4(n,0.,1.); }
)";
static const char* FS_UI = R"(
in vec2 uv,q; flat in vec4 c,p; flat in vec2 sz; layout(location=0) out vec4 o; uniform sampler2D uFont; uniform float uTime;
void main(){ float a=1.; int k=int(p.x+.5); vec3 col=c.rgb;
 if(k==8){ vec2 e=abs(q-.5)*sz-(sz*.5-10.); float r=length(max(e,0.))+min(max(e.x,e.y),0.)-10.; vec4 t=texture(uFont,uv); o=vec4(t.rgb*c.rgb,1.)*(c.a*t.a*(1.-smoothstep(-1.,.6,r))); return; }
 if(k==0) a=texture(uFont,uv).r; else if(k==2){ float d=length(q-.5)*2.; float w=fwidth(d); a=smoothstep(1.,1.-w*1.5,d); if(p.y>0.) a*=smoothstep(1.-p.y-w,1.-p.y+w,d); } else if(k==3){ a=1.-abs(q.y-.5)*2.; a*=smoothstep(0.,.35,q.x)*smoothstep(1.,.65,q.x); } else if(k==4){ vec2 d=abs(q-.5)*2.; float m=d.x+d.y; float w=fwidth(m); a=smoothstep(1.,1.-w*1.5,m); if(p.y>0.) a*=max(smoothstep(1.-p.y-w,1.-p.y+w,m),step(1.-q.y,p.z)*.95); } else if(k==5){ a=smoothstep(0.,1.,1.-q.y);} else if(k==6){ vec2 d=abs(q-.5)*sz-(sz*.5-8.); float r=length(max(d,0.))+min(max(d.x,d.y),0.)-8.; a=smoothstep(1.,-.5,r); if(p.y>0.) a*=smoothstep(-p.y-1.,-p.y,r); }
 a*=c.a; o=vec4(col*a,a); }
)";
// ---- the portraits. They stay where they are, but nothing in them is ever quite still: they breathe, the head turns a
// little, the hair hangs in some wind, and threads run down it. p is a place in the drawing, 600 x 680.
#define BUST_WARP R"(
uniform sampler2D uMap; uniform float uTime; uniform vec4 uLife,uAt;   // uLife: phase, wind, talking, glow; uAt: how deep the breath, -, the height of the middle of the medallion, of the face
vec4 maps(vec2 p,float side){ return textureLod(uMap,clamp(p+vec2(600.*side,0.),vec2(600.*side+3.,3.),vec2(600.*side+597.,677.))/vec2(1200.,680.),0.); }
vec4 lock(vec2 p){ return maps(p,0.); }   // how free the hair is, which way it falls
vec2 hairAt(vec2 p){ return maps(p,1.).rg; }   // hair or not, how far down the lock
float inFace(vec2 p){ vec2 e=(p-vec2(300.,uAt.w))/vec2(122.,158.); return sqrt(max(0.,1.-dot(e,e))); }
// where the picture is read for what is seen at p
vec2 bend(vec2 p){ float t=uTime+uLife.x; vec2 s=p; float br=sin(t*1.35)*uAt.x,ch=smoothstep(430.,610.,p.y),hd=1.-smoothstep(400.,540.,p.y); s.y+=br*3.6*ch; s.x-=(p.x-300.)*.008*br*ch; s.y+=hd*br*1.8;
 float a=(.013*sin(t*.47)+.007*sin(t*1.13+1.)+uLife.z*.010*sin(t*5.3))*hd; vec2 q=s-vec2(300.,480.); s+=vec2(-q.y,q.x)*a; float d=inFace(p); vec2 turn=vec2(sin(t*.61)+.5*sin(t*.23+2.),.7*sin(t*.41+1.)+uLife.z*.9*sin(t*6.1)); s-=turn*d*vec2(6.,3.6);
 vec4 m=lock(s); float f=m.r; vec2 dir=(m.gb-.498)*2.; vec2 side=vec2(-dir.y,dir.x); float g=sin(t*1.7-m.r*5.+p.y*.006)+.55*sin(t*3.1-m.r*9.+p.x*.02)+.8*sin(t*.37)*sin(t*.83); s-=side*g*f*(5.+12.*f)*uLife.y; return s; }
)"
static const char* VS_BUST = R"(layout(location=0) in vec2 aQ; uniform vec4 uRect; uniform vec2 uScreen; out vec2 vP; void main(){ vP=mix(vec2(-30.,-30.),vec2(630.,680.),aQ); vec2 s=uRect.xy+(uRect.w>.5?vec2(600.-vP.x,vP.y):vP)*uRect.z; gl_Position=vec4(s.x/uScreen.x*2.-1.,1.-s.y/uScreen.y*2.,0.,1.); })";
static const char* FS_BUST = BUST_WARP R"(
in vec2 vP; layout(location=0) out vec4 o; uniform sampler2D uSheet,uBack; uniform vec4 uCut,uPatch,uK,uLips,uOpen; uniform vec3 uKey; uniform vec2 uSize; uniform float uPass,uSpin;   // uK: new expression 0..1, sewn 0..1, lit 0..1
vec4 on(vec4 a,vec4 b){ return b+a*(1.-b.a); }
vec4 part(vec4 c,vec2 s,vec2 at){ vec2 q=s-uPatch.xy; if(q.x<.5||q.y<.5||q.x>uPatch.z-.5||q.y>uPatch.w-.5) return c; return on(c,texture(uSheet,(at+q)/uSize)); }
// the mouth of somebody who is heard: the picture with the mouth open, whose lower lip is brought up or down to where it is now; the skin under it gives, and nothing moves outside
vec4 says(vec4 c,vec2 s){ float o=uOpen.z,H=uLips.w,b=H*o,E=H*1.7; vec2 d=s-uLips.xy; float w=smoothstep(1.,.78,length(vec2(d.x/(uLips.z*1.7),(d.y-H*.45)/(H*1.35)))); if(w<=0.) return c;
 float y=d.y<=0.?d.y:d.y<b?d.y*H/b:d.y<E?H+(d.y-b)*(E-H)/(E-b):d.y,k=1.-smoothstep(uLips.z*.9,uLips.z*1.7,abs(d.x)); vec2 r=uLips.xy+vec2(d.x/(1.+.16*uOpen.w*k),y); return mix(c,part(texture(uSheet,r/uSize),r,uOpen.xy),w*smoothstep(.06,.30,o)); }
void main(){ float t=uTime+uLife.x; vec4 c=vec4(0);
 if(uPass<.5){ vec2 q=vP-vec2(300.,uAt.z)-vec2(3.*sin(t*.61),2.*sin(t*.41+1.)); float r=length(q); if(r>262.) discard; vec2 u=mat2(cos(uSpin),sin(uSpin),-sin(uSpin),cos(uSpin))*q+vec2(300.,uAt.z); c=texture(uBack,u/vec2(600.,680.)); float an=atan(q.y,q.x); float gold=smoothstep(.35,.8,max(c.r,max(c.g,c.b))); c.rgb*=.86+gold*(1.3*pow(max(0.,cos((an-t*.55)*.5)),40.)+.8*pow(max(0.,cos((an+t*.38+2.)*.5)),60.)); c.rgb+=c.a*uKey*.05*smoothstep(250.,60.,r); c*=smoothstep(0.,.7,uK.y); }
 else { vec2 s=bend(vP); if(s.x<.5||s.y<.5||s.x>599.4||s.y>679.4) discard; vec4 b=texture(uSheet,s/uSize); c=part(b,s,uCut.xy); if(uK.x<1.) c=mix(part(b,s,uCut.zw),c,uK.x); if(uOpen.z>.02) c=says(c,s); if(c.a<.004) discard;
  float R=(s.x*.9+s.y*.42)/4.,rw=floor(R),y=fract(R)*2.-1.,X=(s.y*.9-s.x*.42)/26.+h21(vec2(rw,3.)),x=fract(X);
  c.rgb*=.90+.16*sqrt(max(0.,1.-y*y))-.10*smoothstep(.06,0.,min(x,1.-x));
  vec2 hr=hairAt(s); float hair=hr.x*smoothstep(.6,1.,c.a); if(hair>.05){ vec2 d=(lock(s).gb-.498)*2.; d/=max(length(d),.2); float th=0.; for(int i=-5;i<=5;i++) th+=vn((s+d*float(i)*2.6)/1.5); th=smoothstep(.38,.66,th/11.);   // single threads, lying the way the hair falls
   float n=vn(s*vec2(.020,.010)+3.); float run=pow(.5+.5*sin(hr.y*9.-t*1.25+n*5.),6.); c.rgb+=(c.rgb*.85+.05)*hair*run*th; c.rgb*=1.-.10*hair*(1.-th); }
  float band=(s.x*.8+s.y*.6-mod(t*190.,2600.)+300.)/46.; c.rgb+=c.rgb*exp(-band*band)*.15*(1.-.8*inFace(s)); c.rgb*=mix(vec3(1.),uKey,.42); c.rgb*=1.+uLife.w*inFace(s)*(.22*sin(t*9.)+.14*sin(t*23.)+.10*sin(t*3.7)); }
 float L=.62+.38*uK.z; o=vec4(c.rgb*vec3(L,L,L+.05*(1.-uK.z)),c.a)*smoothstep(0.,.45,uK.y*1.45-.45*vP.y/680.)*mix(1.,smoothstep(665.,500.,vP.y),uK.w); }
)";
// What floats round a portrait, one quad each. uKind: 1 dust, 2 snow, 3 embers, 4 petals, 5 wind, 6 sparks, 7 crosses.
static const char* VS_DUST = BUST_WARP R"(
uniform vec4 uRect,uK; uniform vec2 uScreen,uSize; uniform sampler2D uSheet; uniform float uKind,uFront; uniform vec3 uMote; out vec2 q; flat out vec4 vC; flat out float vKind;
void main(){ vec2 aQ=vec2(float(gl_VertexID&1),float(gl_VertexID/2)); float id=float(gl_InstanceID)+uFront*500.; float t=uTime+uLife.x; vec2 p,d=vec2(0.,1.); vec2 z; float a; vec3 c; q=aQ*2.-1.; vKind=uKind; gl_Position=vec4(2.,2.,2.,1.); vC=vec4(0);
 { vec4 h=vec4(h21(vec2(id,11.)),h21(vec2(id,17.)),h21(vec2(id,23.)),h21(vec2(id,31.))); vec2 v=vec2(4.,-11.); z=vec2(2.6); a=.75; c=uMote; int k=int(uKind+.5); if(k==2){ v=vec2(-16.,44.); z=vec2(5.5); } else if(k==3){ v=vec2(9.,-58.); z=vec2(1.7,5.); } else if(k==4){ v=vec2(-34.,42.); z=vec2(5.,8.5); } else if(k==5){ v=vec2(520.,18.); z=vec2(1.2,46.); } else if(k==6){ v=vec2(0.); z=vec2(9.,26.); } else if(k==7){ v=vec2(0.); z=vec2(5.); }
  float big=uFront>.5?1.45:.8; z*=big*(.7+.7*h.w); vec2 B=vec2(700.,760.); p=mod(h.xy*B+v*t*(.6+.8*h.z)*big,B)-vec2(50.,40.); p+=vec2(sin(t*(.5+h.z)+h.w*6.),.4*cos(t*(.6+h.x)+h.z*6.))*(k==5?3.:14.); d=vec2(sin(t*(.8+h.x)*.8+h.y*6.),cos(t*(.8+h.x)*.8+h.y*6.)); if(k==3||k==5) d=normalize(v+vec2(sin(t*2.+h.x*6.)*18.,0.)); 
  a*=.55+.45*sin(t*(1.+2.*h.z)+h.w*6.); if(k==6){ float s=t*1.7+h.x*7.,cy=floor(s); p=vec2(300.+300.*sin(cy*2.4+h.y*6.),uAt.z+250.*cos(cy*3.1+h.z*6.)); a=step(fract(s),.16)*(h.w>.5?1.3:.0+.9); d=vec2(sin(cy+h.x*9.),cos(cy+h.x*9.)); } if(k==7){ p=(floor(h.xy*vec2(17.,19.))+.5)*vec2(36.); d=vec2(0.,1.); a=max(0.,sin(t*.9+h.z*6.28))*.55; }
  a*=smoothstep(-46.,40.,p.x)*smoothstep(646.,560.,p.x)*smoothstep(-36.,40.,p.y)*smoothstep(680.,600.,p.y)*uK.y; if(uFront>.5) a*=.8*smoothstep(90.,190.,length((p-vec2(300.,uAt.w))*vec2(1.,.8))); }
 float L=.62+.38*uK.z; vC=vec4(c*L,a); vec2 w=p+d*q.y*z.y+vec2(-d.y,d.x)*q.x*z.x; if(w.y>679.) w.y=679.; vec2 s=uRect.xy+w*uRect.z; gl_Position=vec4(s.x/uScreen.x*2.-1.,1.-s.y/uScreen.y*2.,0.,1.); }
)";
static const char* FS_DUST = R"(
in vec2 q; flat in vec4 vC; flat in float vKind; layout(location=0) out vec4 o;
void main(){ int k=int(vKind+.5); float r=length(q),a=1.,add=0.; if(k==1){ a=smoothstep(1.,.2,r); add=.8; } else if(k==2){ vec2 d=vec2(q.x+q.y,q.x-q.y)*.7071; a=max(max(step(abs(q.x),.13)*step(abs(q.y),1.),step(abs(q.y),.13)),max(step(abs(d.x),.11)*step(abs(d.y),.72),step(abs(d.y),.11)*step(abs(d.x),.72)))*step(r,1.); } else if(k==3){ a=smoothstep(1.,0.,r); a*=a*2.; add=1.; } else if(k==4){ float w=.95*sqrt(max(0.,1.-q.y*q.y))*(.65+.35*q.y); a=smoothstep(w,w-.18,abs(q.x))*(.75+.25*step(.12,abs(q.x))); } else if(k==5){ a=(1.-q.x*q.x)*smoothstep(1.,-.6,abs(q.y)); add=.5; } else if(k==6){ float y=q.y*3.; float z=abs(fract(y)-.5)*1.4-.35; a=smoothstep(.22,.04,abs(q.x-z*(1.-abs(q.y)))); add=1.; } else { a=max(step(abs(q.x-q.y),.30),step(abs(q.x+q.y),.30))*step(max(abs(q.x),abs(q.y)),.95); }
 a=clamp(a*vC.a,0.,1.); o=vec4(vC.rgb*a,a*(1.-add)); }
)";
static const char* VS_STAMP = R"(layout(location=0) in vec2 aQ; uniform vec4 uS; uniform vec2 uRot; out vec2 q; void main(){ q=aQ*2.-1.; vec2 r=vec2(q.x*uS.z,q.y*uS.w); r=vec2(r.x*uRot.x+r.y*uRot.y,-r.x*uRot.y+r.y*uRot.x); gl_Position=vec4((uS.xy+r)*2.-1.,0.,1.); })";
static const char* FS_STAMP = R"(in vec2 q; layout(location=0) out vec4 o; uniform float uD; void main(){ float r=length(q); o=vec4(uD*smoothstep(1.,.45,r),0.,0.,1.); })";
static const char* FS_FLAT = R"(layout(location=0) out vec4 o; uniform vec4 uC; void main(){ o=uC; })";
}  // namespace st
