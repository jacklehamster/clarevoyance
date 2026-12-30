"""Every picture of the store, from the game's own portraits (the user: they are the best of its art). cap.py [name...]
Work in an empty folder: big.py clare determined C.png, clare surprised G.png (both with ALONE=1), desiris calm D.png (all with COVER=1), doctor calm M.png, spell.py H.png, then
logo.py, and one frame of the sunset (chapter 0, `place edge`, `camera 14.5 .045 0 -5.6 2.6`), 3840 wide, without text nor Clare (`stance away`), as f/sky/s00390.png."""
import sys, warnings; warnings.filterwarnings('ignore')
from PIL import Image, ImageFilter, ImageChops, ImageDraw
import numpy as np, logo
sky=Image.open('f/sky/s00390.png').convert('RGB'); L=Image.LANCZOS
BUST={}
def cord(m, wide, a, b_, dash=0):
    """the couched thread round somebody, as the game sews it"""
    al=m.split()[3]; w=max(1,int(wide)); pad=w*3; q=Image.new('L',(m.width+2*pad,m.height+2*pad)); q.paste(al,(pad,pad)); o=np.array(q.filter(ImageFilter.GaussianBlur(w*.9)),np.float32)/255; k=np.clip((o-.03)*30,0,1); y,x=np.mgrid[0:q.height,0:q.width]
    if dash: gy,gx=np.gradient(np.array(q.filter(ImageFilter.GaussianBlur(w*3)),np.float32)); n=np.hypot(gx,gy)+1e-3; an=np.arctan2(y-q.height*.45,x-q.width*.5); s_=np.clip(np.sin(an*dash)*6+1.5,0,1); k=k*s_*(np.array(q)<128)
    s_=np.sin((x+y*.9)*2*np.pi/(w*3.4))*.5+.5; c=np.array(b_)*(1-s_[...,None])+np.array(a)*s_[...,None]; return Image.fromarray(np.dstack([c,k*255]).astype(np.uint8)),pad
def bust(k,h):
    """C clare, G the same one second later, D desiris; h: the height of the picture"""
    if k not in BUST:
        from scipy.ndimage import binary_fill_holes, binary_dilation
        a=np.array(Image.open(k+'.png').convert('RGBA')); f=np.pad(a[...,3]>127,((0,1),(0,0)),constant_values=True); hole=binary_dilation(binary_fill_holes(f)[:-1]&~f[:-1],iterations=6)&(a[...,3]<250); t=a[...,3:]/255.; a[...,:3]=np.where(hole[...,None],a[...,:3]*t+np.array((24,14,56))*(1-t),a[...,:3]); a[...,3]=np.where(hole,255,a[...,3]); BUST[k]=Image.fromarray(a)
    m=BUST[k]; return m.resize((m.width*h//m.height,h),L)
def sew_on(o,k,h,x,y,shade=.6):
    m=bust(k,h); x,y=int(x),int(y); w=max(2,h/210); a=m.split()[3]; g=max(3,int(h/28)); q=Image.new('L',(m.width+g*6,m.height+g*6)); q.paste(a,(g*3,g*3)); o.paste(Image.new('RGB',q.size,(8,4,34)),(x-g*3+g//3,y-g*3+g//3),q.filter(ImageFilter.GaussianBlur(g)).point(lambda v:int(v*shade)))
    c,p=cord(m,w,*(((255,206,104),(92,48,22)) if k=='C' else ((206,240,255),(40,60,150)))); o.paste(c.convert('RGB'),(x-p,y-p),c.split()[3]); o.paste(m.convert('RGB'),(x,y),a)
def ghost(o,h,x,y,strong=.80):
    """what she will be in one second: blue, seen through, a dashed line round her"""
    m=bust('G',h); x,y=int(x),int(y); r=np.array(m,np.float32); lum=(r[...,:3]@np.array([.3,.59,.11]))/255; e=np.abs(lum-np.array(Image.fromarray((lum*255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(h/300)),np.float32)/255); t=np.clip(lum*1.05+e*1.5,0,1)[...,None]
    c=np.array((16,44,150))*(1-t)+np.array((176,226,255))*t; al=r[...,3]*(strong*(.62+.5*t[...,0])).clip(0,1); o.paste(Image.fromarray(c.astype(np.uint8)),(x,y),Image.fromarray(al.astype(np.uint8))); d,p=cord(m,max(2,h/230),(226,246,255),(200,232,255),74); o.paste(d.convert('RGB'),(x-p,y-p),d.split()[3])
def back(w,h,cx=.42,top=.0,zoom=1.0):
    k=max(w/3840,h/1130)*zoom; b=sky.crop((0,0,3840,1230)).resize((int(3840*k)+1,int(1230*k)+1),L); x=int((b.width-w)*cx); y=int((b.height-h)*top); return b.crop((x,y,x+w,y+h))
def tone(im,mul=(1,1,1),dark=0,floor=(14,8,40),start=.45,amount=.8):
    a=np.array(im,np.float32)*np.array(mul); h=a.shape[0]; t=np.clip((np.arange(h)/h-start)/(1-start),0,1)[:,None,None]**1.1*amount; a=a*(1-t)+np.array(floor)*t; return Image.fromarray((a*(1-dark)).clip(0,255).astype(np.uint8))
def put(o,m,x,y,glow=(255,190,110),g=18,shade=.55):
    a=m.split()[3]; pad=g*4; q=Image.new('L',(m.width+2*pad,m.height+2*pad)); q.paste(a,(pad,pad)); b=q.filter(ImageFilter.GaussianBlur(g)); sh=Image.new('RGB',q.size,(10,5,30)); o.paste(sh,(x-pad+g//2,y-pad+g//2),b.point(lambda v:int(v*shade)))
    e=ImageChops.subtract(q.filter(ImageFilter.GaussianBlur(max(1,g//4))),q).point(lambda v:min(255,int(v*1.5))); o.paste(Image.new('RGB',q.size,glow),(x-pad,y-pad),e); o.paste(m.convert('RGB'),(x,y),a)
def title(o,w,cx,bottom,stack=False,t=None):
    t=t or (logo_s if stack else logo_w); t=t.resize((int(w),int(t.height*w/t.width)),L); x=int(cx-w/2); y=int(bottom-t.height); a=t.split()[3]; g=max(4,int(w/60)); q=Image.new('L',(t.width+g*8,t.height+g*8)); q.paste(a,(g*4,g*4)); o.paste(Image.new('RGB',q.size,(8,4,28)),(x-g*4,y-g*4),q.filter(ImageFilter.GaussianBlur(g)).point(lambda v:int(v*.75))); o.paste(t.convert('RGB'),(x,y),a)
def floor(o,start,amount=.8,end=1):
    a=np.array(o,np.float32); h=a.shape[0]; t=(np.clip((np.arange(h)/h-start)/(end-start),0,1)**.9*amount).clip(0,1)[:,None,None]; return Image.fromarray((a*(1-t)+np.array((12,7,36))*t).astype(np.uint8))
def man(o,h,x,y,day=(255,238,206)):
    """the elegant man: nobody sewed him. No cord; a daylight that is not of this sky"""
    m=bust('M',int(h)); x,y=int(x),int(y); lack=o.height-y-m.height
    if 0<lack<h*.2: q=np.array(m); m=Image.fromarray(np.vstack([q[:-6],np.repeat(q[-7:-6],lack+6,0)]))      # his suit goes down to the edge of the picture
    g=max(4,int(h/22)); a=m.split()[3]; q=Image.new('L',(m.width+g*8,m.height+g*8)); q.paste(a,(g*4,g*4)); e=q.filter(ImageFilter.GaussianBlur(g*1.5)); o.paste(Image.new('RGB',q.size,(26,10,62)),(x-g*4,y-g*4),e.point(lambda v:int(v*.9))); w=max(1,int(h/260)); e=q.filter(ImageFilter.GaussianBlur(w*2)); o.paste(Image.new('RGB',q.size,day),(x-g*4,y-g*4),e.point(lambda v:min(255,int(v*1.2)))); o.paste(m.convert('RGB'),(x,y),a)
def spell(o,h,x,y):
    """the hand of Desiris (spell.py), open round a snowflake: h, how tall the picture of the hand is; x, y: where the flake turns"""
    m=Image.open('H.png'); k=h/m.height; m=m.resize((int(m.width*k),int(h)),L); fx,fy=int(300/960*m.width),int(250/688*m.height); X,Y=int(x-fx),int(y-fy); n=int(h*.40); q=int(h*.95)
    d=Image.new('L',(m.width,m.height)); d.paste(m.split()[3]); sh=Image.new('L',o.size); sh.paste(d,(X+int(h*.012),Y+int(h*.016))); sh=sh.filter(ImageFilter.GaussianBlur(h*.022)); o.paste(Image.new('RGB',o.size,(14,8,46)),(0,0),sh.point(lambda v:int(v*.6)))
    q=int(h*1.15); n=int(h*.70); y-=h*.06; box=(int(x)-q//2,int(y)-q//2); f=Image.open('H_needle.png').resize((n,n),L); e=Image.open('H_glow.png').resize((n,n),L); a=Image.new('L',(q,q)); a.paste(e,((q-n)//2,(q-n)//2)); f2=Image.new('RGBA',(q,q)); f2.paste(f,((q-n)//2,(q-n)//2))
    dk=Image.radial_gradient('L').resize((q,q)).point(lambda v:int(max(0,1-v/165)**1.2*225)); o.paste(Image.new('RGB',(q,q),(16,10,60)),box,dk); o.paste(m.convert('RGB'),(X,Y),m.split()[3])      # a little night round it, behind her fingers
    r=Image.radial_gradient('L').resize((q,q)).point(lambda v:int(max(0,1-v/170)**2.0*150)); g=ImageChops.add(a.filter(ImageFilter.GaussianBlur(h*.020)).point(lambda v:min(255,int(v*1.9))),r)
    base=o.crop((box[0],box[1],box[0]+q,box[1]+q)); lit=ImageChops.screen(base,Image.merge('RGB',[g.point(lambda v,c=c:int(v*c)) for c in (.36,.66,1)])); lit.paste(f2.convert('RGB'),(0,0),f2.split()[3]); o.paste(lit,box); return o
def three(o,hc,xc,yc,hd,xd,yd,hm=0,ym=0,xm=None,gx=-.10,gy=-.03,fade=None,sp=None):
    """the two of them, and he in the middle, behind. (Her ghost was tried beside her: too small to be understood, the user found)"""
    man(o,hm,(o.width*.5 if xm is None else xm)-hm*.415,ym)
    if fade: o=floor(o,*fade)
    sew_on(o,'D',int(hd),xd,yd); sew_on(o,'C',int(hc),xc,yc); return spell(o,*sp) if sp else o
def wide(w,h,lw,lb,lo,dark=(.52,1.,.86),sx=.618,sy=.60,sh=.56,xm=.462,xc=.0,xd=.60,hc=1.02,hd=.95,yc=.08,yd=.055,hm=.95,ym=-.01):
    o=tone(back(w,h,cx=.35),start=.5,amount=.6); o=three(o,h*hc,w*xc,h*yc,h*hd,w*xd,h*yd,h*hm,h*ym,w*xm,sp=(h*sh,w*sx,h*sy)); o=floor(o,*dark); title(o,w*lw,w*.5,h*lb,t=lo); return o
def header(): return wide(920*2,430*2,.93,.975,logo_h,dark=(.55,1.,.87),hc=.86,hd=.80,yc=.02,yd=.0,hm=.78,xc=.03,xd=.60,sx=.60,sy=.44,sh=.44,xm=.47).resize((920,430),L)
def main(): return wide(1232*2,706*2,.93,.97,logo_m,xc=-.02,xd=.575,hc=.82,hd=.78,yd=.045,yc=.055,hm=.80,ym=-.01,sx=.60,sy=.47,sh=.44,xm=.46).resize((1232,706),L)
def small():
    w,h=924,348; o=tone(back(w,h,cx=.5),(.62,.55,.75),start=.3,amount=.6); title(o,w*.975,w*.5,h*.5+(w*.975*logo_w.height/logo_w.width)/2); return o.resize((462,174),L)
def tall(w,h,lw,lb,dark=(.53,1.,.68),hc=.62,yc=.235,hm=.56,ym=.0,xc=-.13,xd=.43,sx=.475,sy=.585,lo=None):
    o=tone(back(w,h,cx=.12),start=.4,amount=.5); o=three(o,h*hc,w*xc,h*yc,h*hc*.97,w*xd,h*(yc-.005),h*hm,h*ym,fade=(ym+hm*.84,1.0,ym+hm*.99),sp=(h*.46,w*sx,h*sy)); o=floor(o,*dark); title(o,w*lw,w*.5,h*lb,t=lo or logo_v); return o
def vertical(): return tall(748*2,896*2,.95,.975,hc=.56,yc=.135,hm=.49,ym=-.03,sy=.455,xc=-.10,xd=.45).resize((748,896),L)
def library(): return tall(600*2,900*2,.95,.975,dark=(.51,1.,.655),hc=.50,yc=.155,hm=.43,ym=.004,xc=-.11,xd=.43,sy=.445,lo=logo_l).resize((600,900),L)
HERO_X,HERO_K,HERO_SKY=.133,.85,330      # where the three of them stand, how large, and where the sunset is cut
def hero():
    """no words in it: Steam puts library_logo_1280.png over its lower left corner (the user: it covered somebody). Nobody stands there, only the forest and its lamps.
    In a small window Steam cuts the sides: only the 1720 x 760 pixels in the middle are always seen, so the three faces are in them"""
    w,h=3840,1240; k=HERO_K; X=lambda x:w*(HERO_X+k*x); Y=lambda y:h*(1-k*(1-y)-.055); o=tone(sky.crop((0,HERO_SKY,w,HERO_SKY+h)),start=.55,amount=.6)
    return three(o,h*k,X(.215),Y(.10),h*k*.98,X(.51),Y(.09),h*k*.90,Y(.0),xm=X(.492),sp=(h*k*.50,X(.508),Y(.775)))
def background(): return tone(back(1438,810,cx=.4),(.42,.36,.62),start=.2,amount=.85)
def icon(n=512):
    s=1024; o=tone(back(s,s,cx=.02,zoom=1.0),(.9,.85,1),start=.5,amount=.5); sew_on(o,'C',1380,-150,40); m=Image.new('L',(s,s),0); ImageDraw.Draw(m).rounded_rectangle((24,24,s-24,s-24),200,fill=255); r=logo.rope_frame(s,24,200) if hasattr(logo,'rope_frame') else None
    e=np.array(m.filter(ImageFilter.GaussianBlur(1)),np.float32); y,x=np.mgrid[0:s,0:s]; ring=Image.new('L',(s,s),0); ImageDraw.Draw(ring).rounded_rectangle((24,24,s-24,s-24),200,outline=255,width=34); k=(np.sin((x+y*.9)*2*np.pi/46)*.5+.5)[...,None]; col=np.array((120,70,20))*(1-k)+np.array((250,200,100))*k; o.paste(Image.fromarray(col.astype(np.uint8)),(0,0),ring); o.putalpha(m); return o.resize((n,n),L)
ALL=dict(header_920x430=header,small_462x174=small,main_1232x706=main,vertical_748x896=vertical,library_600x900=library,hero_3840x1240=hero,background_1438x810=background,icon_512=icon)
if __name__=='__main__':
    logo_w=Image.open('logo.png'); logo_s=Image.open('logo_stack.png'); logo_h,logo_m,logo_v,logo_l=[Image.open(f'logo_{k}.png') for k in 'hmvl']
    for n in sys.argv[1:] or ALL: ALL[n]().save(f'out/{n}.png'); print(n)
