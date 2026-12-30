"""Every picture of the store, from the game's own drawings. cap.py [name...]"""
import sys, warnings; warnings.filterwarnings('ignore')
from PIL import Image, ImageFilter, ImageChops, ImageDraw
import numpy as np, logo
sky=Image.open('f/sky/s00390.png').convert('RGB'); L=Image.LANCZOS
def body(n,flip=False,h=2752):
    m=Image.open(f'BIG_{n}.png').convert('RGBA'); m=m.resize((m.width*h//m.height,h),L); return m.transpose(Image.FLIP_LEFT_RIGHT) if flip else m
def back(w,h,cx=.42,top=.0,zoom=1.0):
    k=max(w/3840,h/1130)*zoom; b=sky.crop((0,0,3840,1230)).resize((int(3840*k)+1,int(1230*k)+1),L); x=int((b.width-w)*cx); y=int((b.height-h)*top); return b.crop((x,y,x+w,y+h))
def tone(im,mul=(1,1,1),dark=0,floor=(14,8,40),start=.45,amount=.8):
    a=np.array(im,np.float32)*np.array(mul); h=a.shape[0]; t=np.clip((np.arange(h)/h-start)/(1-start),0,1)[:,None,None]**1.1*amount; a=a*(1-t)+np.array(floor)*t; return Image.fromarray((a*(1-dark)).clip(0,255).astype(np.uint8))
def put(o,m,x,y,glow=(255,190,110),g=18,shade=.55):
    a=m.split()[3]; pad=g*4; q=Image.new('L',(m.width+2*pad,m.height+2*pad)); q.paste(a,(pad,pad)); b=q.filter(ImageFilter.GaussianBlur(g)); sh=Image.new('RGB',q.size,(10,5,30)); o.paste(sh,(x-pad+g//2,y-pad+g//2),b.point(lambda v:int(v*shade)))
    e=ImageChops.subtract(q.filter(ImageFilter.GaussianBlur(max(1,g//4))),q).point(lambda v:min(255,int(v*1.5))); o.paste(Image.new('RGB',q.size,glow),(x-pad,y-pad),e); o.paste(m.convert('RGB'),(x,y),a)
def title(o,w,cx,bottom,stack=False):
    t=logo_s if stack else logo_w; t=t.resize((int(w),int(t.height*w/t.width)),L); x=int(cx-w/2); y=int(bottom-t.height); a=t.split()[3]; g=max(4,int(w/60)); q=Image.new('L',(t.width+g*8,t.height+g*8)); q.paste(a,(g*4,g*4)); o.paste(Image.new('RGB',q.size,(8,4,28)),(x-g*4,y-g*4),q.filter(ImageFilter.GaussianBlur(g)).point(lambda v:int(v*.75))); o.paste(t.convert('RGB'),(x,y),a)
def flake(r):
    """a snowflake with six arms, of light"""
    n=int(r*2.6); k=3; m=Image.new('L',(n*k,n*k)); d=ImageDraw.Draw(m); c=n*k/2; R=r*k; w=max(2,int(R*.05))
    for a in range(6):
        A=np.pi/6+a*np.pi/3; u=np.array((np.cos(A),np.sin(A))); d.line([(c,c),tuple(c+u*R)],fill=255,width=w)
        for f,l in ((.34,.30),(.58,.30),(.80,.18)):
            for q in (-1,1): B=A+q*np.pi/3; p=c+u*R*f; d.line([tuple(p),tuple(p+np.array((np.cos(B),np.sin(B)))*R*l)],fill=255,width=int(w*.8))
        t=c+u*R; e=R*.05; d.polygon([(t[0]-e,t[1]),(t[0],t[1]-e*1.5),(t[0]+e,t[1]),(t[0],t[1]+e*1.5)],fill=255)
    h=[(c+np.cos(np.pi/6+a*np.pi/3+np.pi/6)*R*.2,c+np.sin(np.pi/6+a*np.pi/3+np.pi/6)*R*.2) for a in range(6)]; d.line(h+[h[0]],fill=255,width=w); return m.resize((n,n),L)
def shine(o,x,y,r):
    f=flake(r); n=f.width; pad=int(r*1.6); q=Image.new('L',(n+2*pad,n+2*pad)); q.paste(f,(pad,pad)); a=np.array(o,np.float32); X,Y=int(x-q.width/2),int(y-q.height/2); yy,xx=np.mgrid[0:a.shape[0],0:a.shape[1]]; dk=np.exp(-(((xx-x)**2+(yy-y)**2)/(r*1.45)**2))*.62; a=a*(1-dk[...,None])+np.array((24,26,92))*dk[...,None]; lay=np.zeros(a.shape[:2],np.float32); halo=np.zeros_like(lay)
    def lay_in(im,t):
        b=np.array(im,np.float32)/255; x0,y0=max(0,X),max(0,Y); x1,y1=min(a.shape[1],X+b.shape[1]),min(a.shape[0],Y+b.shape[0]); t[y0:y1,x0:x1]=b[y0-Y:y1-Y,x0-X:x1-X]
    lay_in(q,lay); lay_in(q.filter(ImageFilter.GaussianBlur(r*.12)),halo); yy,xx=np.mgrid[0:a.shape[0],0:a.shape[1]]; g=np.exp(-(((xx-x)**2+(yy-y)**2)/(r*1.25)**2)); a+=(np.array((70,130,235))*(halo*1.3+g*.42)[...,None]); a*=1-(np.exp(-(((xx-x)**2+(yy-y)**2)/(r*1.1)**2))*.0)[...,None]; a=a*(1-lay[...,None])+np.array((240,250,255))*lay[...,None]; return Image.fromarray(a.clip(0,255).astype(np.uint8))
HAND=(.285,.33)      # over her palm, in her drawing
def floor(o,start,amount=.8):
    a=np.array(o,np.float32); h=a.shape[0]; t=(np.clip((np.arange(h)/h-start)/(1-start),0,1)**.9*amount).clip(0,1)[:,None,None]; return Image.fromarray((a*(1-t)+np.array((12,7,36))*t).astype(np.uint8))
def pair(o,hc,xc,yc,hd,xface,yd,flk=True):
    """Clare touches the right and the upper edge of her drawing; the witch is before her blade, her face at xface"""
    h=o.height; c=body('clare_b',False,int(hc)); put(o,c,int(xc if xc is not None else o.width-c.width),int(yc),(255,170,90),max(4,h//60)); d=body('desiris_a',False,int(hd)); x=int(xface-d.width*.60); put(o,d,x,int(yd),(170,210,255),max(4,h//60),.8)
    return shine(o,x+d.width*HAND[0],yd+d.height*HAND[1],d.height*.115) if flk else o
def wide(w,h,lw,lb,xf=.29,hd=1.0,yd=.04,hc=1.06):
    o=tone(back(w,h,cx=.35),start=.5,amount=.75); o=pair(o,h*hc,None,-h*.03,h*hd,w*xf,h*yd); o=floor(o,.55,.74); title(o,w*lw,w*.5,h*lb); return o
def header(): return wide(920*2,430*2,.66,.965).resize((920,430),L)
def main(): return wide(1232*2,706*2,.74,.955,xf=.285,hd=.88,yd=.14,hc=1.06).resize((1232,706),L)
def small():
    w,h=924,348; o=tone(back(w,h,cx=.5),(.62,.55,.75),start=.3,amount=.6); title(o,w*.975,w*.5,h*.5+(w*.975*logo_w.height/logo_w.width)/2); return o.resize((462,174),L)
def tall(w,h,lw,lb,hc,xf,hd,xd,yd):
    o=tone(back(w,h,cx=.12),start=.4,amount=.7); H=int(h*hc); W=H*960//688; o=pair(o,H,w*xf-W*.605,0,h*hd,w*xd,h*yd,False); a=np.array(o); y=H
    if y<h: a[y:]=(12,7,36); o=Image.fromarray(a)
    o=floor(o,.49,2.2); title(o,w*lw,w*.5,h*lb,True); return o
def vertical(): return tall(748*2,896*2,.80,.97,.74,.70,.62,.25,.10).resize((748,896),L)
def library(): return tall(600*2,900*2,.90,.965,.68,.70,.58,.25,.09).resize((600,900),L)
def hero():
    w,h=3840,1240; o=tone(back(w,h,cx=.5,top=.0),start=.6,amount=.6); return pair(o,h*1.12,None,-h*.02,h*1.0,w*.375,h*.06)
def background(): return tone(back(1438,810,cx=.4),(.42,.36,.62),start=.2,amount=.85)
def icon(n=512):
    s=1024; o=tone(back(s,s,cx=.02,zoom=1.0),(.9,.85,1),start=.5,amount=.5); H=1500; c=body('clare_b',False,H); put(o,c,-740,-20,(255,190,110),12); m=Image.new('L',(s,s),0); ImageDraw.Draw(m).rounded_rectangle((24,24,s-24,s-24),200,fill=255); r=logo.rope_frame(s,24,200) if hasattr(logo,'rope_frame') else None
    e=np.array(m.filter(ImageFilter.GaussianBlur(1)),np.float32); y,x=np.mgrid[0:s,0:s]; ring=Image.new('L',(s,s),0); ImageDraw.Draw(ring).rounded_rectangle((24,24,s-24,s-24),200,outline=255,width=34); k=(np.sin((x+y*.9)*2*np.pi/46)*.5+.5)[...,None]; col=np.array((120,70,20))*(1-k)+np.array((250,200,100))*k; o.paste(Image.fromarray(col.astype(np.uint8)),(0,0),ring); o.putalpha(m); return o.resize((n,n),L)
ALL=dict(header_920x430=header,small_462x174=small,main_1232x706=main,vertical_748x896=vertical,library_600x900=library,hero_3840x1240=hero,background_1438x810=background,icon_512=icon)
if __name__=='__main__':
    logo_w=Image.open('logo.png'); logo_s=Image.open('logo_stack.png')
    for n in sys.argv[1:] or ALL: ALL[n]().save(f'out/{n}.png'); print(n)
