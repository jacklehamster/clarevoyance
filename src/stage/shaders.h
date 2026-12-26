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
uniform vec4 uLP[24]; uniform vec4 uLC[24]; uniform int uLN; uniform float uTime,uSight; uniform vec3 uFogCol; uniform vec3 uFog;
float moonShadow(vec3 p){ vec4 s=uShadowM*vec4(p,1); vec3 c=s.xyz*.5+.5; if(c.x<0.||c.y<0.||c.x>1.||c.y>1.||c.z>1.) return 1.; float r=0.; float t=1./2048.; for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++) r+=texture(uShadow,vec3(c.xy+vec2(x,y)*t*1.2,c.z-.0012)); return r/9.; }
vec3 pointLights(vec3 p,vec3 n,float wrap){ vec3 s=vec3(0); for(int i=0;i<uLN;i++){ vec3 d=uLP[i].xyz-p; float r=uLP[i].w; float l2=dot(d,d); if(l2>r*r) continue; float l=sqrt(l2); float a=1.-l/r; a=a*a/(1.+l2*.35); float k=max(0.,(dot(n,d/max(l,.001))+wrap)/(1.+wrap)); s+=uLC[i].rgb*(a*k); } return s; }
// The same lamps on a silk thread lying along T: xyz light, and a highlight.
void silkLights(vec3 p,vec3 n,vec3 T,vec3 V,float wrap,out vec3 D,out vec3 S){ D=vec3(0);S=vec3(0); for(int i=0;i<uLN;i++){ vec3 d=uLP[i].xyz-p; float r=uLP[i].w; float l2=dot(d,d); if(l2>r*r) continue; float l=sqrt(l2); d/=max(l,.001); float a=1.-l/r; a=a*a/(1.+l2*.35); float k=max(0.,(dot(n,d)+wrap)/(1.+wrap)); D+=uLC[i].rgb*(a*k); float th=dot(T,normalize(d+V)); S+=uLC[i].rgb*(a*pow(max(0.,1.-th*th),26.)*smoothstep(-.1,.4,dot(n,d))); } }
vec3 fogged(vec3 c,vec3 p){ float L=length(p-uEye); float h=exp(-max(0.,p.y)*uFog.y); float f=1.-exp(-uFog.x*L*(.35+.65*h)); return mix(c,uFogCol,clamp(f,0.,1.)); }
vec3 sighted(vec3 c){ float g=dot(c,vec3(.25,.6,.15)); return mix(c,vec3(.30,.34,.72)*g*.55,uSight); }
)";

static const char* VS_MESH = R"(
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec4 aC; layout(location=3) in vec4 aM;
uniform mat4 uVP,uM; uniform float uT; uniform vec2 uWind; uniform float uFlip;
out vec3 vP,vN,vL; out vec4 vC; flat out vec4 vM; invariant gl_Position;
void main(){ vec3 l=aP; vec4 w=uM*vec4(aP,1.); float s=aM.z*4.; float ph=w.x*.7+w.z*.9; w.x+=s*uWind.x*(sin(uT*1.3+ph)*.5+.6+sin(uT*3.7+ph*2.1)*.18); w.z+=s*uWind.y*(cos(uT*1.1+ph)*.5+.4); w.y+=s*.12*sin(uT*2.3+ph);
 vP=w.xyz; vN=mat3(uM)*aN; vL=l; vC=aC; vM=vec4(floor(aM.x*255.+.5),aM.y,aM.z,aM.w); if(uFlip>0.) w.y=-w.y; gl_Position=uVP*w; }
)";
static const char* FS_DEPTH = R"(void main(){} )";
// Depth first, but only where every stitch is certainly in place: there the costly
// embroidery shader then runs once per pixel instead of once per layer.
static const char* FS_SEWN = R"(
in vec3 vP; uniform vec4 uSew; uniform float uUnpick; uniform vec3 uEye;
uniform vec4 uGauze; // xyz: Clare, w: 1 when what hides her comes undone to a few threads
bool gauze(vec3 P,vec3 E,float grow){ if(uGauze.w<.5||P.y<.45) return false; vec3 d=uGauze.xyz+vec3(0.,1.05,0.)-E; float L=length(d); d/=L; float u=dot(P-E,d); if(u>L-.75) return false; float r=length(P-E-d*u)-grow; return r<.72||(r<1.0&&fract(P.y*7.+P.x*.6)>.30); }
void main(){ if(gauze(vP,uEye,.08)||uSew.w<1.||length(vP.xz-uSew.xy)>uSew.z-6.5||vP.z>uUnpick-3.) discard; } )";

static const char* FS_MESH = R"(
in vec3 vP,vN,vL; in vec4 vC; flat in vec4 vM; layout(location=0) out vec4 o;
uniform vec4 uTint,uSew; uniform float uUnpick; uniform sampler2D uSnow,uMirror; uniform vec4 uSnowR; uniform vec3 uSnowCol; uniform vec2 uRes; uniform float uMirrorK,uFlip; uniform vec3 uSkyHor;
float snowH(vec2 p){ return texture(uSnow,p*uSnowR.x).r; }
uniform vec4 uGauze; // xyz: Clare, w: 1 when what hides her comes undone to a few threads
bool gauze(vec3 P,vec3 E,float grow){ if(uGauze.w<.5||P.y<.45) return false; vec3 d=uGauze.xyz+vec3(0.,1.05,0.)-E; float L=length(d); d/=L; float u=dot(P-E,d); if(u>L-.75) return false; float r=length(P-E-d*u)-grow; return r<.72||(r<1.0&&fract(P.y*7.+P.x*.6)>.30); }
void main(){
  if(uFlip<.5&&gauze(vP,uEye,0.)) discard;
  if(uFlip>0.&&vP.y<-.02) discard;
  vec3 ey=uEye; if(uFlip>0.) ey.y=-ey.y; vec3 g=normalize(cross(dFdx(vP),dFdy(vP))); if(dot(g,ey-vP)<0.) g=-g; vec3 n=normalize(vN); if(dot(n,g)<0.) n=-n; int m=int(vM.x); bool ground=m==5||m==6||m==9||m==10||(m==12&&vM.w>.5);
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
  else if(m==12) way=5; // a grid, and a cross in each square: no hand is this regular
  else { pid=h21(floor(vC.rg*37.)); ang=ag.y>.72?.3:(ag.x>ag.z?PI*.5+.35:PI*.5-.35); L=w*6.; }
  vec2 c,T; float id; vec2 k; if(way==5){ float s=w*1.7; vec2 i=floor(uv/s),f=fract(uv/s)-.5; bool up=abs(f.x-f.y)<.30; id=h21(i+7.); c=(i+.5)*s; T=vec2(.7071,up?.7071:-.7071); float a=up?f.x-f.y:f.x+f.y,l=up?f.x+f.y:f.x-f.y; k=vec2(clamp(a/.34,-1.,1.),clamp(l*.5+.5,.0,.999)); L=s*1.41; } else if(way==1) k=rounds(uv,C0,w,w*8.,c,T,id); else if(way==2){ k=knots(uv,w*2.1,c,T,id); L=w*3.; } else { bool ls=m==5&&way==0; if(ls) L*=.55+.95*h21(vec2(floor(dot(uv,vec2(-sin(ang),cos(ang)))/w),41.)); k=stitch(uv,ang,w,L,c,T,id); if(ls) k.x=clamp(k.x/min(1.,.35+7.*min(k.y,1.-k.y)),-1.,1.); } vec2 B=vec2(-T.y,T.x); vec3 T3=U*T.x+W*T.y,B3=U*B.x+W*B.y; vec3 P=vP+U*(c.x-uv.x)+W*(c.y-uv.y); vec2 cw=c; float det=smoothstep(.9,.32,px/w*2.);
  // is this stitch sewn yet?
  float far=length(P.xz-uSew.xy)+(vn(P.xz*.35)-.5)*5.; float pr=smoothstep(uSew.z+3.5,uSew.z-3.5,far)*1.12; if(m==7) pr=max(pr,.75); pr=min(pr,uSew.w*1.12+(P.y*.0)); pr=min(pr,(uUnpick-P.z)*.55); float grow=clamp((pr-id*.95)*7.,0.,1.); float hs=0.; if(m==5){ hs=snowH(c); if(hs*1.25>id*.55+.42) grow=0.; }
  bool sewn=k.y<grow; vec3 V=normalize(uEye-P);
  if(!sewn){
    if(!ground){ if(id>.13||(P.y>2.&&P.z>uUnpick)||k.y>.72||abs(k.x)>.7||vM.w<0.) discard; float sh=moonShadow(P+g*.1); vec3 cc=CHALK*(.10+.35*uSew.w)*(uAmbUp*2.+uMoonCol*sh*.5+pointLights(P,g,.5)*.6); o=vec4(sighted(mix(cc,uFogCol,.35)),1.); return; }
    vec3 cl=cloth(uv,px); vec2 as=sashiko(uv*.62,m==10||m==6?3:m==9&&hand==1?4:m==5&&hand==4?4:m==5&&hand==5?0:hand); float lw=.017+px*.35; float dash=step(fract(as.y*7.),.64); float ln=smoothstep(lw,lw*.45,as.x)*dash; float sh=moonShadow(vP+vec3(0,.05,0)); vec3 Lt=uAmbUp*1.5+uMoonCol*sh*.8+pointLights(vP,vec3(0,1,0),.35); vec3 cc=cl*(1.+Lt*3.)+CHALK*ln*(Lt*.55+.02)*(m==5&&hs>.3?.25:1.); 
    float near=smoothstep(.9,.0,abs(k.x))*step(k.y,.12)*step(.02,pr)*step(id,pr+.25); cc+=GOLD*near*.0; cc=sighted(cc); o=vec4(fogged(cc,vP),1.); return; }
  float iceSnow=m==6?smoothstep(.50,.62,fbm(cw*.35+11.)):0.;   // drifts lying on the ice
  if(m==1) thread=alb*(.55+.75*pid)*(.8+.4*id); else if(m==2) thread=alb*(.6+.55*pid)*(.65+.6*id); else if(m==3) thread=alb*(.45+.9*fbm(cw*3.1))*(.7+.7*id)*mix(vec3(1),vec3(.75,1.05,1.35),step(.8,id)); else if(m==4||m==11){ thread=alb*(.75+.5*id)*(m==11?furrow:1.); }
  else if(m==5){ float sh2=fract(pid*5.3); vec3 tone=mix(vec3(.93,.95,1.),mix(vec3(.72,.82,1.),vec3(1.,.88,.84),step(.6,sh2)),.55*step(.35,sh2)); thread=uSnowCol*tone*(.62+.30*id)*vC.rgb; if(step(.985,h21(floor(c*7.)))>0.) thread*=1.2; sheen=.8; thread*=furrow; if(way==2) thread*=1.10; if(hand==3) thread*=.62+.62*vec3(fract(pid*7.3),fract(pid*13.7),fract(pid*23.1)); if(hand==6) thread*=mix(vec3(1.),vec3(.50,.62,.95)*(.7+.6*id),step(.90,fract(pid*17.+id*.35))); if(hand==1){ float x=abs(cw.x-path); thread*=mix(1.,.90,step(x,2.))*mix(1.,.70,smoothstep(.20,.10,abs(x-.78)+.06*id)); } else if(hand==5) thread*=mix(vec3(.86,.88,1.08),vec3(1.10,.96,.92),step(.5,fract(pid*7.))); }
  else if(m==8) thread=alb*(.55+.8*pid)*(.75+.5*id); else if(m==9){ thread=alb*(.45+.85*pid)*(.8+.4*id)*mix(vec3(1),vec3(1.18,1.,.84),step(.72,pid)); if(way==4) thread*=furrow; sheen=1.1; }
  else if(m==6){ float sn=iceSnow; thread=mix(vec3(.022,.075,.13)*(.6+.9*pid)*(.7+.6*id),uSnowCol*(.55+.3*id),sn); sheen=1.6*(1.-sn)+.6*sn; }
  else if(m==10){ thread=vec3(.004,.016,.04)*(.6+.8*id); sheen=2.; } else if(m==12) thread=alb; else if(m!=7) thread=alb*(.75+.45*id);
  if(!ground&&m!=7&&m!=11&&m!=12&&vM.w>0.){ float s=step(.5+.25*(id-.5),smoothstep(.45,.72,n.y+(vn(cw*2.5)-.5)*.5)*vM.w); thread=mix(thread,uSnowCol*(.62+.3*id),s); em*=1.-s; }
  thread*=uTint.rgb;
  // round thread, twisted ply, silk highlight
  float cx=k.x,rnd=sqrt(max(0.,1.-cx*cx)); vec3 tn=normalize(g*.55+n*.45+B3*cx*.85*det+T3*(k.y-.5)*.35*det); float ends=smoothstep(0.,.07,k.y)*smoothstep(1.,.93,k.y); float ply=.86+.14*sin((k.y*L/w*2.2+cx*.9)*6.283); float body=mix(.80,(.32+.68*rnd)*mix(1.,ply,smoothstep(.35,.14,px/w))*(.55+.45*ends),det);
  float sh=moonShadow(P+g*.09); float dl=max(0.,dot(tn,uMoonDir)); vec3 D,S; silkLights(P,tn,T3,V,m==5?.35:.18,D,S); vec3 Lt=mix(uAmbDown,uAmbUp,n.y*.5+.5)+uMoonCol*dl*sh+D; float th=dot(T3,normalize(uMoonDir+V)); S+=uMoonCol*pow(max(0.,1.-th*th),22.)*sh*max(0.,dot(g,uMoonDir)+.1)*.9;
  vec3 cc=thread*Lt*body*1.12+(thread*.75+vec3(.05))*S*sheen*(.25+.75*rnd)*body*.95;
  if(em>0.){ float fl=m==7?(.8+.25*vn(vec2(uTime*5.+c.x*3.,c.y*4.))):1.; cc+=alb*em*fl*(m==7?(.35+.95*pow(rnd,2.)*(.6+.8*id)):body); }
  cc*=mix(.22,1.,mix(1.,edge,.85));
  if((m==6||m==10)&&uFlip<=0.&&uMirrorK>0.){ float fr=.12+.88*pow(1.-max(0.,V.y),3.); vec2 suv=gl_FragCoord.xy/uRes+vec2(cx*.0025+(id-.5)*.010,(k.y-.5)*.002); vec3 r=texture(uMirror,clamp(suv,.001,.999)).rgb; float sn=iceSnow; cc=mix(cc,r*(.45+.55*rnd),clamp(fr*1.25*(m==6?1.-sn:1.),0.,.8)); }
  cc=mix(cc,uTint.rgb,uTint.a); cc=sighted(cc); o=vec4(fogged(cc,vP),1.);
}
)";

static const char* VS_SPRITE = R"(
layout(location=0) in vec2 aQ;
layout(location=4) in vec4 iPos; layout(location=5) in vec4 iAnim; layout(location=6) in vec4 iTint; layout(location=7) in vec4 iA; layout(location=8) in vec4 iB;
uniform mat4 uVP; uniform vec3 uEyeV; uniform float uCamYaw,uT,uFlip,uShadowPass; uniform vec4 uCell; uniform vec4 uGrid; uniform vec3 uLightDir;
out vec2 vUV; out vec3 vP; flat out vec3 vBase; flat out vec3 vR,vT; flat out vec4 vTint,vA,vB; out vec2 vQ; layout(location=10) in vec4 iD; flat out float vLive;
void main(){ vLive=iD.y; float face=uShadowPass>0.?atan(uLightDir.x,uLightDir.z):uCamYaw; vec3 T=vec3(sin(face),0.,cos(face)),R=vec3(cos(face),0.,-sin(face)); 
 float rel=iPos.w-uCamYaw; float o=floor(rel/(PI/4.)+.5); o=mod(o,8.); float flip=1.; if(o>4.5){o=8.-o;flip=-1.;}
 float dt=max(0.,uT-iAnim.w); float fr=floor(dt*iAnim.z); fr=iB.y>0.?mod(fr,iAnim.y):min(fr,iAnim.y-1.); float cell=(iAnim.x+fr)*5.+o;
 float col=mod(cell,uGrid.x),row=floor(cell/uGrid.x); vec2 q=aQ; vec2 cq=vec2(flip>0.?q.x:1.-q.x,1.-q.y); vUV=(vec2(col,row)+mix(vec2(.002),vec2(.998),cq))*uGrid.yz;
 float s=iB.x; vec3 w=iPos.xyz+vec3(0.,iB.w,0.)+R*((q.x-.5)*uCell.x*s)+vec3(0.,(q.y*uCell.y-uCell.z)*s,0.); vP=w; vBase=iPos.xyz; vR=R*flip; vT=T; vTint=iTint; vA=iA; vB=iB; vQ=q;
 if(uFlip>0.) w.y=-w.y; gl_Position=uVP*vec4(w,1.);
 if(uShadowPass<=0.&&uFlip<=0.){ vec4 n=uVP*vec4(w+normalize(uEyeV-w)*.55*s,1.); gl_Position.z=n.z/n.w*gl_Position.w; } }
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
in vec2 vUV; in vec3 vP; flat in vec3 vBase; flat in vec3 vR,vT; flat in vec4 vTint,vA,vB; in vec2 vQ; layout(location=0) out vec4 o;
uniform highp sampler2DArray uNrm; uniform sampler2D uPal; uniform vec2 uTexel; uniform float uPitch,uFlip; uniform vec4 uCell; uniform vec4 uSew;
vec4 dye(float k){ if(k<.5||k>127.5) return vec4(0); float m=floor((k-1.)/3.),ink=k-1.-m*3.; return vec4(texelFetch(uPal,ivec2(int(m+.5),int(vA.x+.5)),0).rgb*(ink>1.5?.70:ink>.5?.90:1.),1.); }
vec4 near(vec2 t){ return dye(sheet(ivec2(floor(t)),cellOf(vUV/uTexel*uFine),vA.x)); }
flat in float vLive; uniform float uUnder,uCord;
void main(){ vec3 uv=vec3(vUV,vA.x); vec2 tx=vUV/uTexel*uFine; float far; vec4 c=dye(pick(tx,vA.x,far)); vec4 nn=texture(uNrm,uv); vec2 sp=vQ*vec2(128.,112.); vec2 px=floor(sp); float fw=fwidth(sp.x);
 if(uFlip>0.&&vP.y<-.02) discard;
 // the couched cord around every figure: 1.2 cells outside the silhouette
 const float R=1.25; if(c.a<.5&&(far>R*uFine||vQ.x<.01||vQ.x>.99||vQ.y<.01||vQ.y>.99)) discard;
 vec3 U=vec3(0.,cos(uPitch),0.)-vT*sin(uPitch),K=vec3(0.,sin(uPitch),0.)+vT*cos(uPitch); vec3 V=normalize(uEye-vP);
 if(vB.z<=0.){ float sh=moonShadow(vBase+vec3(0.,.7,0.)+uMoonDir*.75);
  float id2; vec2 cc2,T; vec3 v=nn.xyz*2.-1.; float ang=(v.x>0.?.62:-.62)+(v.y<-.2?.5:0.); vec2 k=stitch(sp,ang,1.,6.5,cc2,T,id2); if(id2*.9>vTint.a||k.y>vTint.a*4.-id2*3.) discard;
  if(c.a<.5){ if(vLive>0.&&far>uCord*uFine) discard; float tw=.55+.45*sin((sp.x+sp.y*1.0)*2.6); vec3 cd=mix(vec3(.030,.022,.050),GOLD*.55,vA.z>1.5?1.:.0); vec3 L=uAmbUp*2.+uMoonCol*sh*.6+pointLights(vP,K,.5); vec3 col=cd*tw*L*1.6+vec3(1.,.85,.6)*pow(tw,6.)*L*(vA.z>1.5?.35:.03); col=mix(col,vec3(2.2,2.3,2.6),vA.y); o=vec4(fogged(sighted(col),vP),1.); return; }
  vec3 n=normalize(vR*v.x+U*v.y+K*v.z); vec3 T3=normalize(vR*T.x+U*T.y),B3=normalize(vR*-T.y+U*T.x); float det=smoothstep(.75,.35,fw); float rnd=sqrt(max(0.,1.-k.x*k.x)); vec3 tn=normalize(n+B3*k.x*.55*det); float body=mix(.92,(.50+.50*rnd)*(.72+.28*smoothstep(0.,.12,k.y)*smoothstep(1.,.88,k.y)),det);
  vec3 alb=c.rgb*c.rgb*vTint.rgb*(.86+.28*id2); vec3 p=vP+n*.10; float dl=max(0.,dot(tn,uMoonDir)*.75+.25); vec3 D,S; silkLights(p,tn,T3,V,.35,D,S); vec3 L=mix(uAmbDown,uAmbUp,n.y*.5+.5)*1.35+uMoonCol*dl*sh+D; float th=dot(T3,normalize(uMoonDir+V)); S+=uMoonCol*pow(max(0.,1.-th*th),20.)*sh*.8;
  vec3 col=alb*L*body*1.15+(alb*.7+vec3(.035))*S*rnd*1.1; float rl=pow(1.-max(0.,dot(n,V)),2.5)*max(0.,dot(n,uMoonDir)+.25); col+=uMoonCol*rl*(.35+.65*sh)*.45*body; col+=c.rgb*c.rgb*nn.a*min(vA.z,1.5)*2.4*(.55+.6*rnd); if(vLive>0.){ float kk=pick(tx,vA.x,far); float big=texelFetch(uPal,ivec2(int((kk-1.)/3.),int(vA.x+.5)),0).a; col*=mix(1.,uUnder,big*(1.-min(1.,nn.a*1.5))); } col=mix(col,vec3(2.2,2.3,2.6),vA.y); col=sighted(col); o=vec4(fogged(col,vP),1.); return; }
 // A vision: the pattern before the silk. Loose basting while it may still change, gold laid down once it will not.
 float cert=vA.w; float dash=step(fract((sp.x-sp.y)*.115+(cert>.5?0.:uTime*.55)),mix(.60,1.,cert)); if(c.a<.5){ float tw=.7+.3*sin((sp.x+sp.y)*2.6); vec3 col=vTint.rgb*(1.55+1.1*cert)*tw*dash; o=vec4(col*vB.z*vTint.a,(.20+.6*dash)*vB.z*vTint.a); return; }
 float lum=dot(c.rgb,vec3(.3,.6,.1)); float row=mod(px.y+floor(cert>.5?0.:(px.x*.0)),cert>.5?2.:4.); float run=step(fract(px.x*.09+px.y*.37+(cert>.5?0.:uTime*.25)),mix(.45,.92,cert)); float fil=step(row,.5)*run; float inner=0.; { vec4 a1=near(tx+vec2(uFine,0)),a2=near(tx+vec2(0,uFine)); inner=step(.16,max(abs(dot(a1.rgb,vec3(.3,.6,.1))-lum),abs(dot(a2.rgb,vec3(.3,.6,.1))-lum)))*a1.a; }
 vec3 col=vTint.rgb*(fil*(.16+.50*lum)*(1.+cert*.9)+inner*.38+.035); o=vec4(col*vB.z*vTint.a,(.36+.14*cert)*vB.z*vTint.a); }
)";
static const char* FS_SPRITE_DEPTH = SHEET_PICK R"(
in vec2 vUV; in vec3 vP; flat in vec3 vBase; flat in vec3 vR,vT; flat in vec4 vTint,vA,vB; in vec2 vQ; uniform vec4 uGrid;
void main(){ float far; vec2 t=vUV/uGrid.yz*vec2(128.,112.)*uFine; if(vTint.a<.4||pick(t,vA.x,far)<.5) discard; }
)";

// The living: a body is a swarm of silk. Each thread belongs to one material of the figure (hair, cloth, skin) for good,
// and uHome says where that material is in every picture: a thread therefore runs down the hair it is part of, and
// goes from pose to pose instead of being cut. No thread is stored anywhere: all of it is worked out here from the time.
static const char* VS_MOTE = R"(
layout(location=0) in vec2 aQ;
layout(location=4) in vec4 iPos; layout(location=5) in vec4 iAnim; layout(location=6) in vec4 iTint; layout(location=7) in vec4 iA; layout(location=8) in vec4 iB; layout(location=9) in vec4 iC; layout(location=10) in vec4 iD;
uniform mat4 uVP; uniform vec3 uEyeV; uniform float uCamYaw,uT,uPitch,uFine; uniform vec4 uCell,uGrid; uniform int uMotes; uniform vec4 uLook;
uniform highp sampler2D uHome,uRows; uniform highp sampler2DArray uNrm,uCol_; uniform sampler2D uPal;
out vec2 vQ; out vec2 vCellP; flat out vec3 vCol,vSpec; flat out vec4 vK; out vec3 vW;
const float ROWS=64.,COLS=16.;
vec2 tex(float cell,float row,float col){ vec2 c=vec2(mod(cell,uGrid.x),floor(cell/uGrid.x)); return texelFetch(uHome,ivec2(int(c.x*COLS+col+.5),int(iA.x*768.+c.y*ROWS+row+.5)),0).rg; }
// where the thread (k down the material, b across it) is in that picture; x < 0 where the material is out of sight
vec2 home(float cell,float r0,float n,float k,float b){ float r=clamp(k*n-.5,0.,n-1.),c=clamp(b*COLS-.5,0.,COLS-1.); float ri=min(floor(r),max(0.,n-2.)),ci=min(floor(c),COLS-2.); vec2 f=vec2(c-ci,min(1.,r-ri)); vec2 p=tex(cell,r0+ri,ci); if(p.x<0.) return vec2(-1.); float o=n>1.5?1.:0.; return mix(mix(p,tex(cell,r0+ri,ci+1.),f.x),mix(tex(cell,r0+ri+o,ci),tex(cell,r0+ri+o,ci+1.),f.x),f.y); }
void none(){ gl_Position=vec4(2.,2.,2.,1.); vQ=vec2(0); vCellP=vec2(0); vCol=vSpec=vec3(0); vK=vec4(0); vW=vec3(0); }
void main(){ float id=float(gl_InstanceID%uMotes)+iD.x*7919.; vec4 h=vec4(h21(vec2(id,1.3)),h21(vec2(id,7.7)),h21(vec2(id,13.1)),h21(vec2(id,29.9)));
 vec3 T=vec3(sin(uCamYaw),0.,cos(uCamYaw)),R=vec3(cos(uCamYaw),0.,-sin(uCamYaw)); float rel=iPos.w-uCamYaw; float o=mod(floor(rel/(PI/4.)+.5),8.),flip=1.; if(o>4.5){o=8.-o;flip=-1.;}
 float dt=max(0.,uT-iAnim.w)*iAnim.z, f0=floor(dt), fr=iB.y>0.?mod(f0,iAnim.y):min(f0,iAnim.y-1.), pr=iB.y>0.?mod(f0+iAnim.y-1.,iAnim.y):clamp(f0-1.,0.,iAnim.y-1.); float cell=(iAnim.x+fr)*5.+o,was=(iAnim.x+pr)*5.+o;
 vec4 m=floor(texelFetch(uRows,ivec2(int(fract(id*.7548776662+.5)*ROWS),int(iA.x+.5)),0)*255.+.5); if(m.y<.5){ none(); return; }
 float share=m.w/255.; float run=iD.y*(.05+.10*h.x)*smoothstep(.02,.10,share)*4./max(4.,m.y*.5); float k=fract(fract(id*.7548776662+.5)*ROWS/m.y-m.x/m.y+uT*run),b=fract(id*.5698402910+.013*sin(uT*.7+h.y*40.)*iD.y);
 vec2 A=home(was,m.x,m.y,k,b),B=home(cell,m.x,m.y,k,b); if(B.x<0.){ none(); return; } float u=A.x<0.?1.:smoothstep(0.,.75,dt-f0); if(iB.y<=0.&&f0>=iAnim.y) u=1.; vec2 p=mix(A,B,u); float dk=.9/max(2.,m.y); vec2 B2=home(cell,m.x,m.y,k<.5?k+dk:k-dk,b); vec2 dir=(k<.5?B2-B:B-B2)*vec2(uCell.x,-uCell.y); dir.x*=flip;
 vec2 at=vec2(mod(cell,uGrid.x),floor(cell/uGrid.x))+B; float in_=0.; { ivec2 e=ivec2(at*uGrid.yz*vec2(textureSize(uCol_,0).xy)); for(int i=0;i<5;i++){ float t=floor(texelFetch(uCol_,ivec3(e+ivec2(i==1?2:i==2?-2:0,i==3?2:i==4?-2:0),int(iA.x+.5)),0).r*255.+.5); if(t>.5&&t<127.5&&abs(floor((t-1.)/3.)-m.z)<.5) in_=1.; } }   // between two sleeves there is no sleeve
 vec4 nn=textureLod(uNrm,vec3(at*uGrid.yz,iA.x),0.); vec3 v=nn.xyz*2.-1.; if(flip<0.) p.x=1.-p.x; vec3 U=vec3(0.,cos(uPitch),0.)-T*sin(uPitch),K=vec3(0.,sin(uPitch),0.)+T*cos(uPitch); vec3 n=normalize(R*flip*v.x+U*v.y+K*max(.2,v.z));
 float s=iB.x; vec3 up=vec3(0.,1.,0.); vec3 w=iPos.xyz+vec3(0.,iB.w,0.)+R*((p.x-.5)*uCell.x*s)+up*(((1.-p.y)*uCell.y-uCell.z)*s);
 float ends=smoothstep(0.,.10,k)*smoothstep(1.,.90,k); float size=mix(1.,ends,step(.0001,run))*in_;
 float hgt=clamp(w.y-iPos.y,0.,2.5); vec3 off=vec3(0); float free=0.;
 // it breathes
 vec2 wv=vec2(vn(vec2(w.y*3.+uT*.8,h.z*9.)),vn(vec2(w.x*3.-uT*.7,h.w*9.+5.)))-.5; off+=(R*wv.x+up*wv.y)*.085*s*iD.y*(.4+h.y);
 // some threads come loose, drift away and are sewn again
 float lo=step(1.-uLook.x*iD.z,h.w); if(lo>0.){ float l=fract(uT*(.22+.2*h.y)+h.z); free=l; float a=h.x*6.28+uT*(1.2+h.y); off+=(R*(sin(a)*.20+.28*l)+up*(.55*l+.05*cos(a))+T*cos(a)*.18)*l*1.35*s; size*=smoothstep(0.,.1,l)*(1.-l); }
 // it trails behind when it runs, the loosest threads most
 float sp=length(iC.xyz); vec3 lag=iC.xyz*(.006+.060*h.z*h.z*h.z+.13*lo*h.x)*(.45+.4*hgt); float ll=length(lag); lag*=min(1.,1.1*s/max(ll,.001)); off-=lag; off+=(R*sin(uT*9.+hgt*4.+h.x*6.)+up*cos(uT*8.+h.y*6.))*min(sp,8.)*.004*h.y*s;
 // struck, it flies apart; dead, it comes undone from one side to the other
 vec3 rd=normalize(vec3(h.x-.5,h.y*.8-.15,h.z-.5)+n*.35); off+=rd*iC.w*(.10+.75*h.w*h.w)*s; float gone=clamp((h.x*.55+.45*(1.-clamp(hgt/1.8,0.,1.))-iTint.w)*3.2+step(iTint.w,.999)*.12,0.,1.)*step(iTint.w,.999); off+=(rd*.5+up*.9+R*.4*sin(uT*2.+h.y*6.))*gone*s; size*=1.-gone; free=max(free,gone);
 if(size<.02){ none(); return; } w+=off; vec3 V=normalize(uEyeV-w);
 vec3 D3=R*dir.x+up*dir.y; float dl0=length(D3); D3=dl0>.0005?D3/dl0:up; float a0=(h.y-.5)*mix(1.2,.42,smoothstep(.03,.12,share)); D3=normalize(D3*cos(a0)+cross(K,D3)*sin(a0)); D3=normalize(mix(D3,normalize(R*sin(h.x*6.3+uT)+up*cos(h.x*6.3+uT)),free*.8)); if(sp>1.) D3=normalize(mix(D3,(dot(D3,iC.xyz)<0.?-1.:1.)*iC.xyz/sp,min(.65,sp*.05)*h.z));
 vec3 S3=normalize(cross(V,D3)); float cp=uCell.x/128.*s; float L=cp*mix(1.7,4.6,smoothstep(.02,.14,share))*(.65+.7*h.z)*uLook.z*(1.+min(.8,ll*1.5)),W=max(cp*uLook.y*(.75+.5*h.x),.55*uLook.w*length(uEyeV-w)); size=sqrt(size);
 vec3 P=w+D3*((aQ.y-.5)*L*size)+S3*((aQ.x-.5)*W*mix(.5,1.,size)*2.); vW=P; vQ=vec2(aQ.x*2.-1.,aQ.y*2.-1.); vec3 ce=P-off-iPos.xyz-vec3(0.,iB.w,0.); vCellP=vec2(dot(P-iPos.xyz-vec3(0.,iB.w,0.),R)/(uCell.x*s),((P.y-iPos.y-iB.w)/s+uCell.z)/uCell.y); if(flip<0.) vCellP.x=-vCellP.x; vCellP.x+=.5; vCellP.y=1.-vCellP.y;
 // one light for the whole thread
 vec3 c=texelFetch(uPal,ivec2(int(m.z+.5),int(iA.x+.5)),0).rgb; vec3 alb=c*c*iTint.rgb*(.62+.75*h.y*h.y+.25*h.x); float sh=moonShadow(iPos.xyz+vec3(0.,.7,0.)+uMoonDir*.75); vec3 tn=normalize(n+S3*(h.x-.5)*.7); float dl=max(0.,dot(tn,uMoonDir)*.75+.25); vec3 D,S; silkLights(w+n*.1,tn,D3,V,.35,D,S); vec3 Li=mix(uAmbDown,uAmbUp,n.y*.5+.5)*1.35+uMoonCol*dl*sh+D; float th=dot(D3,normalize(uMoonDir+V)); S+=uMoonCol*pow(max(0.,1.-th*th),20.)*sh*.8;
 float glint=pow(.5+.5*sin(k*m.y*.55-uT*2.6+h.x*1.2),8.)*smoothstep(.03,.10,share)*iD.y; float rl=pow(1.-max(0.,dot(n,V)),2.5)*max(0.,dot(n,uMoonDir)+.25);
 vCol=alb*Li*1.12+uMoonCol*rl*(.35+.65*sh)*.40+c*c*nn.a*min(iA.z,1.5)*2.4; vCol+=alb*(uAmbUp+uMoonCol*.35)*(free*1.6+glint*.9); vSpec=(alb*.8+vec3(.03))*S*(1.+glint*1.6); vCol=mix(vCol,vec3(2.2,2.3,2.6),iA.y);
 vK=vec4(iA.x,cell,m.z,free); gl_Position=uVP*vec4(P,1.); vec4 q=uVP*vec4(P+V*(.58+.10*h.w-.34*min(1.,free*2.5)*step(.001,free))*s,1.); gl_Position.z=q.z/q.w*gl_Position.w; }
)";
static const char* FS_MOTE = R"(
in vec2 vQ; in vec2 vCellP; flat in vec3 vCol,vSpec; flat in vec4 vK; in vec3 vW; layout(location=0) out vec4 o; uniform highp sampler2DArray uCol_; uniform sampler2D uPal; uniform vec4 uGrid; uniform float uFlip;
void main(){ float e=1.-vQ.y*vQ.y; if(abs(vQ.x)>sqrt(max(0.,e))) discard; if(uFlip>0.&&vW.y<-.02) discard;
 // eyes, mouths, buckles: the small things of a figure stay in sight, no thread lies over them
 if(vCellP.x>0.&&vCellP.x<1.&&vCellP.y>0.&&vCellP.y<1.){ vec2 at=vec2(mod(vK.y,uGrid.x),floor(vK.y/uGrid.x))+vCellP; float t=floor(texelFetch(uCol_,ivec3(at*uGrid.yz*vec2(textureSize(uCol_,0).xy),int(vK.x+.5)),0).r*255.+.5); if(t>.5&&t<127.5&&texelFetch(uPal,ivec2(int((t-1.)/3.),int(vK.x+.5)),0).a<.5) discard; }
 float rnd=sqrt(max(0.,1.-vQ.x*vQ.x)); vec3 c=vCol*(.42+.62*rnd)*(.80+.20*e)+vSpec*rnd*e; o=vec4(fogged(sighted(c),vW),1.); }
)";

// The shadow a lamp throws: the actor's own outline laid on the ground.
static const char* VS_CAST = R"(
layout(location=0) in vec2 aQ;
layout(location=4) in vec4 iPos; layout(location=5) in vec4 iAnim; layout(location=6) in vec4 iTint; layout(location=7) in vec4 iA; layout(location=8) in vec4 iB;
uniform mat4 uVP; uniform float uCamYaw,uT; uniform vec4 uCell,uGrid; out vec2 vUV; flat out vec4 vK; flat out vec4 vTint; out float vQy;
void main(){ vec2 d=iB.zw; float dl=length(d); vec2 D=d/max(dl,.001); vec3 T=vec3(D.x,0.,D.y),R=vec3(D.y,0.,-D.x); float face=atan(-D.x,-D.y);
 float rel=iPos.w-face; float o=floor(rel/(PI/4.)+.5); o=mod(o,8.); float flip=1.; if(o>4.5){o=8.-o;flip=-1.;}
 float dt=max(0.,uT-iAnim.w); float fr=floor(dt*iAnim.z); fr=iB.y>0.?mod(fr,iAnim.y):min(fr,iAnim.y-1.); float cell=(iAnim.x+fr)*5.+o; float col=mod(cell,uGrid.x),row=floor(cell/uGrid.x); vec2 q=aQ; vec2 cq=vec2(flip>0.?q.x:1.-q.x,1.-q.y); vUV=(vec2(col,row)+mix(vec2(.002),vec2(.998),cq))*uGrid.yz;
 float s=iB.x; float y=(q.y*uCell.y-uCell.z)*s; float hh=max(y,-.12); vec3 w=iPos.xyz+vec3(0.,.03,0.)-R*((q.x-.5)*uCell.x*s*(1.+max(y,0.)*.10*dl))+T*(hh*dl); vK=iA; vTint=iTint; vQy=max(0.,y)/1.8; gl_Position=uVP*vec4(w,1.); }
)";
static const char* FS_CAST = SHEET_PICK R"(
in vec2 vUV; flat in vec4 vK; flat in vec4 vTint; in float vQy; layout(location=0) out vec4 o; uniform vec4 uGrid;
void main(){ float far; if(pick(vUV/uGrid.yz*vec2(128.,112.)*uFine,vK.x,far)<.5) discard; float k=vK.y*(1.-vQy*.75); o=vec4(vTint.rgb*k,k); }
)";

static const char* VS_FX = R"(
layout(location=0) in vec2 aQ; layout(location=4) in vec4 iC; layout(location=5) in vec4 iU; layout(location=6) in vec4 iV; layout(location=7) in vec4 iCol; layout(location=8) in vec4 iPar;
uniform mat4 uVP; out vec2 q; flat out vec4 vCol,vPar; flat out float vK; out vec3 vP;
void main(){ q=aQ*2.-1.; vec3 w=iC.xyz+iU.xyz*q.x+iV.xyz*q.y; vP=w; vCol=iCol; vPar=iPar; vK=iC.w; gl_Position=uVP*vec4(w,1.); }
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
in vec2 uv; layout(location=0) out vec4 o; uniform mat4 uInv; uniform vec3 uEye,uTop,uHor,uMoonDir,uMoonCol; uniform float uTime,uStars,uAurora,uDisc,uFlip; uniform float uSight;
// The sky is the bare cloth, with the few things that were sewn on it first.
void main(){ vec4 a=uInv*vec4(uv*2.-1.,1.,1.); vec3 d=normalize(a.xyz/a.w-uEye); if(uFlip>0.) d.y=-d.y; vec2 s=vec2(atan(d.x,d.z)*9.,d.y*10.); float px=length(fwidth(s))*.7; float t=clamp(d.y*1.6+.05,0.,1.); vec3 base=mix(uHor,uTop,pow(t,.55));
 vec2 cc,T; float id; float w=.075; vec3 v=vor(s*.16+vec2(vn(s*.3),0.)*.6); vec2 k=stitch(s,floor(v.z*5.)*.16-.3,w,w*16.,cc,T,id); float band=pow(clamp(cc.y/16.+.05,0.,1.),.55); vec3 c=mix(uHor,uTop,floor(band*9.+id*1.1)/9.)*(.62+.6*id)*(.45+.55*sqrt(max(0.,1.-k.x*k.x)));
 vec2 g=floor(s*1.7); vec2 f=fract(s*1.7)-.5-(h22(g)-.5)*.5; float hs=h21(g+7.); if(hs>.72&&uStars>0.){ float z=(.08+.16*fract(hs*37.)); vec2 r=vec2(f.x+f.y,f.x-f.y)*.7071; float st=max(max(step(abs(f.x),.018)*step(abs(f.y),z),step(abs(f.y),.018)*step(abs(f.x),z)),max(step(abs(r.x),.013)*step(abs(r.y),z*.6),step(abs(r.y),.013)*step(abs(r.x),z*.6))); c+=vec3(.95,.90,.75)*st*uStars*(.55+.45*sin(uTime*1.3+hs*90.)); }
 vec3 mr=normalize(cross(vec3(0,1,0),uMoonDir)),mu=cross(uMoonDir,mr); vec2 mp=vec2(dot(d,mr),dot(d,mu))*step(0.,dot(d,uMoonDir))+step(dot(d,uMoonDir),0.)*9.; float r=length(mp); float R=.085; if(uDisc>0.&&r<R*1.75){ float an=atan(mp.x,mp.y); float ring=fract(r/R*11.); float seam=step(.12,fract(an*4.+floor(r/R*11.)*.5)); if(r<R) c=vec3(2.3,1.75,.85)*(.35+.65*sqrt(max(0.,1.-pow(ring*2.-1.,2.))))*(.55+.45*seam)*uDisc; else if(fract(an*24./6.2832)<.32&&r>R*1.12&&r<R*(mod(floor(an*24./6.2832),2.)>.5?1.7:1.4)) c+=vec3(1.5,1.1,.5)*uDisc; }
 if(uAurora>0.){ for(int i=0;i<3;i++){ float fi=float(i); float tx=floor(s.x*7.+fi*.33); float y=2.4+1.5*fi+1.1*sin(tx*.13+uTime*.22+fi*2.)+.5*sin(tx*.31-uTime*.3); float dd=s.y-y; float ln=2.+3.*h21(vec2(tx,fi)); float cur=step(0.,dd)*step(dd,ln)*(1.-dd/ln); float e=fract(s.x*7.+fi*.33)*2.-1.; cur*=sqrt(max(0.,1.-e*e))*(.4+.6*h21(vec2(tx,fi+3.))); c+=mix(vec3(.08,1.,.55),vec3(.65,.22,1.),clamp(dd/3.5,0.,1.))*cur*uAurora*(.75-.15*fi); } }
 float gl=dot(c,vec3(.25,.6,.15)); c=mix(c,vec3(.30,.34,.72)*gl*.55,uSight); o=vec4(c,1.); }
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
void main(){ vec2 p=uv; float rw=uP1.w; if(rw>0.){ float b=floor(p.y*90.); p.x+=(h21(vec2(b,floor(uTime*30.)))-.5)*.05*rw*step(.6,h21(vec2(b,floor(uTime*17.)))); p.y+=sin(p.y*7.+uTime*40.)*.002*rw; }
 float ab=uP0.w; vec2 c=p-.5; vec3 col; vec2 off=c*ab*.02; if(ab>.001) col=vec3(texture(uHdr,p+off).r,texture(uHdr,p).g,texture(uHdr,p-off).b); else col=texture(uHdr,p).rgb;
 float z=texture(uDepth,p).r; vec4 a=uInv*vec4(p*2.-1.,z*2.-1.,1.); float L=length(a.xyz/a.w-uEye); float coc=clamp((abs(L-uP1.x)-uP1.x*.28)/(uP1.x*.75),0.,1.)*uP1.y; vec3 s1=texture(uSoft,p).rgb,s2=texture(uSoft2,p).rgb; col=mix(col,mix(s1,s2,smoothstep(.4,1.,coc)),smoothstep(0.,.55,coc));
 vec3 bl=texture(uBloom,p).rgb; col+=texture(uAir,p).rgb; col+=max(vec3(0.),bl-.22)*.26*uP0.y; col=mix(col,bl,.025*uP0.y);
 col*=uP0.x; col=col*uGain+uLift*.02; col=aces(col); col=pow(col,vec3(1./2.2)); float g=dot(col,vec3(.3,.6,.1)); col=mix(vec3(g),col,1.12-.25*rw);
 float vg=dot(c*vec2(1.1,1.),c*vec2(1.1,1.)); col*=1.-uP0.z*smoothstep(.10,.62,vg)*.85; float si=uP1.z; col=mix(col,col+vec3(.10,.08,.28)*smoothstep(.08,.5,vg),si); 
 col+=(h21(gl_FragCoord.xy+fract(uTime)*61.)-.5)*.022*uP2.x; if(rw>0.) col*=1.-.18*rw*step(.5,fract(gl_FragCoord.y*.25)); col=mix(col,uFade.rgb,uFade.a); float lb=uP2.y*.105; float ed=min(uv.y,1.-uv.y); if(ed<lb){ vec2 sc=uv*vec2(uRes.x/uRes.y,1.); vec2 w=sc*150.; float we=mod(floor(w.x)+floor(w.y),2.)>.5?1.-abs(fract(w.x)-.5):1.-abs(fract(w.y)-.5); col=vec3(.030,.038,.085)*we; float de=abs(ed-lb+.010); if(de<.0022&&fract(sc.x*26.)<.62) col=vec3(.80,.58,.26)*(1.-de/.0036); } o=vec4(col,1.); }
)";

static const char* VS_UI = R"(
layout(location=0) in vec2 aQ; layout(location=4) in vec4 iR; layout(location=5) in vec4 iUV; layout(location=6) in vec4 iC; layout(location=7) in vec4 iP; uniform vec2 uScreen; out vec2 uv,q; flat out vec4 c,p; flat out vec2 sz;
void main(){ q=aQ; uv=mix(iUV.xy,iUV.zw,aQ); c=iC; p=iP; sz=iR.zw; vec2 s=iR.xy+aQ*iR.zw; vec2 n=vec2(s.x/uScreen.x*2.-1.,1.-s.y/uScreen.y*2.); gl_Position=vec4(n,0.,1.); }
)";
static const char* FS_UI = R"(
in vec2 uv,q; flat in vec4 c,p; flat in vec2 sz; layout(location=0) out vec4 o; uniform sampler2D uFont; uniform float uTime;
void main(){ float a=1.; int k=int(p.x+.5); vec3 col=c.rgb;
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
 vec4 m=lock(s); float f=m.r; vec2 dir=(m.gb-.498)*2.; vec2 side=vec2(-dir.y,dir.x); float g=sin(t*1.7-m.r*5.+p.y*.006)+.55*sin(t*3.1-m.r*9.+p.x*.02)+.8*sin(t*.37)*sin(t*.83); s-=side*g*f*(4.+9.*f)*uLife.y; return s; }
)"
static const char* VS_BUST = R"(layout(location=0) in vec2 aQ; uniform vec4 uRect; uniform vec2 uScreen; out vec2 vP; void main(){ vP=mix(vec2(-30.,-30.),vec2(630.,680.),aQ); vec2 s=uRect.xy+vP*uRect.z; gl_Position=vec4(s.x/uScreen.x*2.-1.,1.-s.y/uScreen.y*2.,0.,1.); })";
static const char* FS_BUST = BUST_WARP R"(
in vec2 vP; layout(location=0) out vec4 o; uniform sampler2D uSheet,uBack; uniform vec4 uCut,uPatch,uK; uniform vec3 uKey; uniform vec2 uSize; uniform float uPass,uSpin;   // uK: new expression 0..1, sewn 0..1, lit 0..1
vec4 on(vec4 a,vec4 b){ return b+a*(1.-b.a); }
vec4 part(vec4 c,vec2 s,vec2 at){ vec2 q=s-uPatch.xy; if(q.x<.5||q.y<.5||q.x>uPatch.z-.5||q.y>uPatch.w-.5) return c; return on(c,texture(uSheet,(at+q)/uSize)); }
void main(){ float t=uTime+uLife.x; vec4 c=vec4(0);
 if(uPass<.5){ vec2 q=vP-vec2(300.,uAt.z)-vec2(3.*sin(t*.61),2.*sin(t*.41+1.)); float r=length(q); if(r>262.) discard; vec2 u=mat2(cos(uSpin),sin(uSpin),-sin(uSpin),cos(uSpin))*q+vec2(300.,uAt.z); c=texture(uBack,u/vec2(600.,680.)); float an=atan(q.y,q.x); float gold=smoothstep(.35,.8,max(c.r,max(c.g,c.b))); c.rgb*=.86+gold*(1.3*pow(max(0.,cos((an-t*.55)*.5)),40.)+.8*pow(max(0.,cos((an+t*.38+2.)*.5)),60.)); c.rgb+=c.a*uKey*.05*smoothstep(250.,60.,r); float id=h21(floor(vec2(r/7.,an*r/22.+h21(vec2(floor(r/7.),2.)))));  if(id>uK.y*1.15) discard; }
 else { vec2 s=bend(vP); if(s.x<.5||s.y<.5||s.x>599.4||s.y>679.4) discard; vec4 b=texture(uSheet,s/uSize); c=part(b,s,uCut.xy); if(uK.x<1.) c=mix(part(b,s,uCut.zw),c,uK.x); if(c.a<.004) discard;
  float R=(s.x*.9+s.y*.42)/4.,rw=floor(R),y=fract(R)*2.-1.,X=(s.y*.9-s.x*.42)/26.+h21(vec2(rw,3.)),x=fract(X); float id=h21(vec2(rw,floor(X)+7.)); if(id>uK.y*1.3-.3*(s.y/680.)*step(uK.y,.999)) discard;
  c.rgb*=.90+.16*sqrt(max(0.,1.-y*y))-.10*smoothstep(.06,0.,min(x,1.-x));
  vec2 hr=hairAt(s); float hair=hr.x*smoothstep(.6,1.,c.a); if(hair>.05){ vec2 d=(lock(s).gb-.498)*2.; d/=max(length(d),.2); float th=0.; for(int i=-5;i<=5;i++) th+=vn((s+d*float(i)*2.6)/1.5); th=smoothstep(.38,.66,th/11.);   // single threads, lying the way the hair falls
   float n=vn(s*vec2(.020,.010)+3.); float run=pow(.5+.5*sin(hr.y*9.-t*1.25+n*5.),6.); c.rgb+=(c.rgb*.85+.05)*hair*run*th; c.rgb*=1.-.10*hair*(1.-th); }
  float band=(s.x*.8+s.y*.6-mod(t*190.,2600.)+300.)/46.; c.rgb+=c.rgb*exp(-band*band)*.15*(1.-.8*inFace(s)); c.rgb*=mix(vec3(1.),uKey,.42); c.rgb*=1.+uLife.w*inFace(s)*(.22*sin(t*9.)+.14*sin(t*23.)+.10*sin(t*3.7)); }
 float L=.62+.38*uK.z; o=vec4(c.rgb*vec3(L,L,L+.05*(1.-uK.z)),c.a); }
)";
// One quad per thread or mote. uKind: 0 threads of the hair, else what floats round them: 1 dust, 2 snow, 3 embers, 4 petals, 5 wind, 6 sparks, 7 crosses.
static const char* VS_STRAND = BUST_WARP R"(
uniform vec4 uRect,uK; uniform vec2 uScreen,uSize; uniform sampler2D uSheet; uniform float uKind,uFront,uSeg; uniform vec3 uMote; out vec2 q; flat out vec4 vC; flat out float vKind;
vec2 fall(vec2 p){ vec2 d=(lock(p).gb-.498)*2.; float l=length(d); return l<.15?vec2(0.,1.):d/l; }
// a loose thread, from the place on the edge where it still holds (s=0) to its free end
vec2 loose(float s,vec2 p,vec2 dir,vec2 d0,float len,float h,float t){ vec2 wind=vec2(dir.x*.9+(.75*sin(t*.21)+.35*sin(t*.57))*min(uLife.y,1.5),dir.y*(dir.y<0.?.22:.6)+.10); vec2 w=mix(d0,normalize(wind+vec2(1e-3)),smoothstep(0.,.85,s)*.86)*len*s; vec2 n=vec2(-dir.y,dir.x); w+=n*(sin(s*4.2-t*1.3+h*40.)*.20+sin(s*8.5-t*2.1+h*90.)*.07)*len*s; return p+w; }
void main(){ vec2 aQ=vec2(float(gl_VertexID&1),float(gl_VertexID/2)/uSeg); float id=float(gl_InstanceID)+uFront*500.; float t=uTime+uLife.x; vec2 p,d=vec2(0.,1.); vec2 z; float a; vec3 c; q=aQ*2.-1.; vKind=uKind; gl_Position=vec4(2.,2.,2.,1.); vC=vec4(0);
 if(uKind<.5){ float l,cy,u=t*(.09+.10*h21(vec2(id,3.)))+h21(vec2(id,5.)),sq=aQ.y; l=fract(u); cy=floor(u); float h=h21(vec2(id,cy+4.)); vec2 e=vec2(h21(vec2(id,cy+1.)),h21(vec2(id,cy+71.)));
  if(mod(id,8.)<4.){ // a thread that runs along the figure: down the hair, or along the stitches of the cloth
   bool in_=false; for(int i=0;i<6&&!in_;i++){ p=vec2(h21(vec2(id*7.+float(i),cy+1.)),h21(vec2(id*7.+float(i),cy+71.)))*vec2(600.,680.); in_=(hairAt(p).x>.8||p.y>uAt.w+165.)&&textureLod(uSheet,p/uSize,0.).a>.95; } if(!in_) return;
   bool cloth=hairAt(p).x<.8; c=textureLod(uSheet,p/uSize,0.).rgb; c=cloth?c*1.2+.02:c*1.5+.06; float go=((l*1.5-.75)+(sq-.5)*.55)*(cloth?60.:130.); d=vec2(-.42,.90); if(cloth) p+=d*go; else for(int i=0;i<8;i++){ d=fall(p); p+=d*go/8.; }
   float on=cloth?step(p.y,676.)*(1.-smoothstep(.1,.4,hairAt(p).x)):smoothstep(.4,.8,hairAt(p).x); a=sin(l*PI)*on*step(.9,textureLod(uSheet,clamp(p,vec2(1.),vec2(599.,679.))/uSize,0.).a)*(cloth?.40:.80); z=vec2(1.1+.5*h,0.); p+=p-bend(p); }
  else { // the edge is never finished: threads come undone, wave, and are sewn in again
   float an=-PI*.5+(e.x*2.-1.)*2.2; vec2 dir=vec2(cos(an),sin(an)),C=vec2(300.,uAt.w+40.); float R=0.; for(int i=0;i<30;i++){ float k=430.-float(i)*13.; vec2 g=C+dir*k; if(g.x>4.&&g.y>4.&&g.x<596.&&g.y<650.&&textureLod(uSheet,g/uSize,0.).a>.95){ R=k-8.; break; } } if(R<=0.) return;
   p=C+dir*R; float hr=hairAt(p).x; if(hr<.5&&(h<.5||p.y<uAt.w+150.)) return; if(dir.y<-.8&&h<.55) return; c=textureLod(uSheet,p/uSize,0.).rgb; vec2 tn=vec2(-dir.y,dir.x); vec2 d0=hr>.4?fall(p):tn*(h>.8?1.:-1.); p+=p-bend(p); float open=smoothstep(0.,.42,l)*smoothstep(1.,.62,l),len=(45.+150.*e.y*e.y)*(.35+.5*min(uLife.y,1.6))*(hr>.4?1.:.6),s0=sq*open;
   vec2 p1=loose(s0+.03,p,dir,d0,len,h,t); p=loose(s0,p,dir,d0,len,h,t); d=normalize(p1-p+vec2(1e-4)); c=c*(1.1+.7*s0)+.02; a=.92*open; z=vec2(1.5*(1.-.7*sq)+.25,0.); }
  a*=smoothstep(.55,1.,uK.y); }
 else { vec4 h=vec4(h21(vec2(id,11.)),h21(vec2(id,17.)),h21(vec2(id,23.)),h21(vec2(id,31.))); vec2 v=vec2(4.,-11.); z=vec2(2.6); a=.75; c=uMote; int k=int(uKind+.5); if(k==2){ v=vec2(-16.,44.); z=vec2(5.5); } else if(k==3){ v=vec2(9.,-58.); z=vec2(1.7,5.); } else if(k==4){ v=vec2(-34.,42.); z=vec2(5.,8.5); } else if(k==5){ v=vec2(520.,18.); z=vec2(1.2,46.); } else if(k==6){ v=vec2(0.); z=vec2(9.,26.); } else if(k==7){ v=vec2(0.); z=vec2(5.); }
  float big=uFront>.5?1.45:.8; z*=big*(.7+.7*h.w); vec2 B=vec2(700.,760.); p=mod(h.xy*B+v*t*(.6+.8*h.z)*big,B)-vec2(50.,40.); p+=vec2(sin(t*(.5+h.z)+h.w*6.),.4*cos(t*(.6+h.x)+h.z*6.))*(k==5?3.:14.); d=vec2(sin(t*(.8+h.x)*.8+h.y*6.),cos(t*(.8+h.x)*.8+h.y*6.)); if(k==3||k==5) d=normalize(v+vec2(sin(t*2.+h.x*6.)*18.,0.)); 
  a*=.55+.45*sin(t*(1.+2.*h.z)+h.w*6.); if(k==6){ float s=t*1.7+h.x*7.,cy=floor(s); p=vec2(300.+300.*sin(cy*2.4+h.y*6.),uAt.z+250.*cos(cy*3.1+h.z*6.)); a=step(fract(s),.16)*(h.w>.5?1.3:.0+.9); d=vec2(sin(cy+h.x*9.),cos(cy+h.x*9.)); } if(k==7){ p=(floor(h.xy*vec2(17.,19.))+.5)*vec2(36.); d=vec2(0.,1.); a=max(0.,sin(t*.9+h.z*6.28))*.55; }
  a*=smoothstep(-46.,40.,p.x)*smoothstep(646.,560.,p.x)*smoothstep(-36.,40.,p.y)*smoothstep(680.,600.,p.y)*uK.y; if(uFront>.5) a*=.8*smoothstep(90.,190.,length((p-vec2(300.,uAt.w))*vec2(1.,.8))); }
 float L=.62+.38*uK.z; vC=vec4(c*L,a); vec2 w=p+d*q.y*z.y+vec2(-d.y,d.x)*q.x*z.x; if(w.y>679.) w.y=679.; vec2 s=uRect.xy+w*uRect.z; gl_Position=vec4(s.x/uScreen.x*2.-1.,1.-s.y/uScreen.y*2.,0.,1.); }
)";
static const char* FS_STRAND = R"(
in vec2 q; flat in vec4 vC; flat in float vKind; layout(location=0) out vec4 o;
void main(){ int k=int(vKind+.5); float r=length(q),a=1.,add=0.; if(k==0) a=(1.-q.x*q.x)*smoothstep(1.,.6,abs(q.y)); else if(k==1){ a=smoothstep(1.,.2,r); add=.8; } else if(k==2){ vec2 d=vec2(q.x+q.y,q.x-q.y)*.7071; a=max(max(step(abs(q.x),.13)*step(abs(q.y),1.),step(abs(q.y),.13)),max(step(abs(d.x),.11)*step(abs(d.y),.72),step(abs(d.y),.11)*step(abs(d.x),.72)))*step(r,1.); } else if(k==3){ a=smoothstep(1.,0.,r); a*=a*2.; add=1.; } else if(k==4){ float w=.95*sqrt(max(0.,1.-q.y*q.y))*(.65+.35*q.y); a=smoothstep(w,w-.18,abs(q.x))*(.75+.25*step(.12,abs(q.x))); } else if(k==5){ a=(1.-q.x*q.x)*smoothstep(1.,-.6,abs(q.y)); add=.5; } else if(k==6){ float y=q.y*3.; float z=abs(fract(y)-.5)*1.4-.35; a=smoothstep(.22,.04,abs(q.x-z*(1.-abs(q.y)))); add=1.; } else { a=max(step(abs(q.x-q.y),.30),step(abs(q.x+q.y),.30))*step(max(abs(q.x),abs(q.y)),.95); }
 a=clamp(a*vC.a,0.,1.); o=vec4(vC.rgb*a,a*(1.-add)); }
)";
static const char* VS_STAMP = R"(layout(location=0) in vec2 aQ; uniform vec4 uS; uniform vec2 uRot; out vec2 q; void main(){ q=aQ*2.-1.; vec2 r=vec2(q.x*uS.z,q.y*uS.w); r=vec2(r.x*uRot.x+r.y*uRot.y,-r.x*uRot.y+r.y*uRot.x); gl_Position=vec4((uS.xy+r)*2.-1.,0.,1.); })";
static const char* FS_STAMP = R"(in vec2 q; layout(location=0) out vec4 o; uniform float uD; void main(){ float r=length(q); o=vec4(uD*smoothstep(1.,.45,r),0.,0.,1.); })";
static const char* FS_FLAT = R"(layout(location=0) out vec4 o; uniform vec4 uC; void main(){ o=uC; })";
}  // namespace st
