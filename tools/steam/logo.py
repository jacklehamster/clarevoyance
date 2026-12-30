"""The title, sewn: satin stitch, with a thread of gold round it. make(size) -> RGBA"""
from PIL import Image, ImageDraw, ImageFont, ImageFilter
import numpy as np
D='/System/Library/Fonts/Supplemental/'
def edt(m):
    try:
        from scipy.ndimage import distance_transform_edt as e; return e(m)
    except Exception:
        d=np.zeros(m.shape,np.float32); im=Image.fromarray((m*255).astype(np.uint8)); k=0
        while True:
            a=np.array(im)>127
            if not a.any() or k>40: break
            d+=a; im=im.filter(ImageFilter.MinFilter(3)); k+=1
        return d
def mask(t,size,track,var='Bold',up=1.):
    f=ImageFont.truetype(D+'STIXTwoText.ttf',size); f.set_variation_by_name(var); w=int(sum(f.getlength(c)+track for c in t)-track)+size; im=Image.new('L',(w,int(size*1.5)),0); d=ImageDraw.Draw(im); x=size/2
    for i,c in enumerate(t):
        d.text((x,size*.1),c,font=f,fill=255); x+=f.getlength(c)+track+(f.getlength(t[i:i+2])-f.getlength(c)-f.getlength(t[i+1:i+2]) if i+1<len(t) else 0)
    return im.resize((im.width,int(im.height*up)),Image.LANCZOS) if up!=1 else im      # up: letters taller than they are wide, before they are sewn
def sew(im,dark,light,size,seed=1,ang=.55):
    m=np.array(im,np.float32)/255; h,w=m.shape; e=edt(m>.5); y,x=np.mgrid[0:h,0:w].astype(np.float32); p=max(2.2,size/42)
    u=x*np.cos(ang)+y*np.sin(ang); v=-x*np.sin(ang)+y*np.cos(ang); row=np.floor(v/p); r=np.random.default_rng(seed); j=r.random(8192)
    f=(v/p-row); th=np.sin(np.pi*f)**.6; tone=j[(row.astype(int)*7919)%8192]; seg=np.sin((u/(size*.16)+tone*7)*2*np.pi)*.5+.5
    gy,gx=np.gradient(np.array(Image.fromarray(np.clip(e*255/max(e.max(),1),0,255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(size/90)),np.float32)); bev=np.clip((-gx*.6-gy)*size/900,-1,1)
    k=np.clip(.30+.42*th+.12*(tone-.5)+.14*seg+.34*bev,0,1)[...,None]; c=np.array(dark)*(1-k)+np.array(light)*k; return np.dstack([c,m*255])
def rope(im,wide,size,a=(250,196,92),b=(120,70,20)):
    m=np.array(im.filter(ImageFilter.MaxFilter(int(wide)*2+1)).filter(ImageFilter.GaussianBlur(1.2)),np.float32)/255; h,w=m.shape; y,x=np.mgrid[0:h,0:w]; s=np.sin((x+y*.9)*2*np.pi/(size/11))*.5+.5; c=np.array(b)*(1-s[...,None])+np.array(a)*s[...,None]; return np.dstack([c,m*255])
def over(o,l): a=l[...,3:]/255; o[...,:3]=o[...,:3]*(1-a)+l[...,:3]*a if o[...,3].min()>254 else (o[...,:3]*o[...,3:]/255*(1-a)+l[...,:3]*a)/np.maximum(a+o[...,3:]/255*(1-a),1e-4); o[...,3:]=(a+o[...,3:]/255*(1-a))*255; return o
def line(t,size,track,dark,light,shade=(8,6,28),up=1.):
    im=mask(t,size,track,up=up); h=np.zeros((im.height,im.width,4),np.float32); w=max(2,size/26); g=im.filter(ImageFilter.MaxFilter(int(w*2)*2+1)).filter(ImageFilter.GaussianBlur(size/60)); sh=np.zeros_like(h); sh[...,:3]=shade; sh[...,3]=np.array(g); h=over(h,sh)
    return over(over(h,rope(im,w*.9,size)),sew(im,dark,light,size))
def crop(a): im=Image.fromarray(a.clip(0,255).astype(np.uint8),'RGBA'); return im.crop(im.getbbox())
def make(size=300,stack=False,up=1.,low=.50,track=.62,cords=False):
    """up: how much taller the letters are; low, track: the size of SOLSTICE and the room between its letters (Steam wants the title on a third of the picture)"""
    top=crop(line('CLAREVOYANCE',size,size*.02,(150,158,214),(255,252,240),up=up)); s2=int(size*low); bot=crop(line('SOLSTICE',s2,s2*track,(176,92,20),(255,214,110),up=up))
    if stack: s2=int(size*.80); bot=crop(line('SOLSTICE',s2,s2*.42,(176,92,20),(255,214,110))); parts=[top,bot]; gap=[.05]      # for the tall pictures: the name is never cut in two (the user)
    else: parts=[top,bot]; gap=[.0]
    W=max(p.width for p in parts); H=sum(p.height for p in parts)+int(sum(gap)*size); o=Image.new('RGBA',(W,H)); y=0
    for p,g in zip(parts,gap+[0]): o.alpha_composite(p,((W-p.width)//2,y)); y+=p.height+int(g*size)
    if cords:      # a cord above and one below, for the tall pictures
        k=int(size*.16); e=int(size*.05); q=Image.new('RGBA',(W,H+2*(k+e))); q.alpha_composite(o,(0,k+e))
        for y in (e,q.height-2*e): b=Image.new('L',(W,q.height),0); ImageDraw.Draw(b).line((k,y,W-k,y),fill=255,width=3); q.alpha_composite(Image.fromarray(rope(b,size*.018,size).clip(0,255).astype(np.uint8),'RGBA'))
        o=q
    return o
if __name__=='__main__':
    a=make(300); b=make(300,True); make(300,up=1.18,low=.58).save('logo_h.png'); make(300,up=1.35,low=.70,track=.55).save('logo_m.png'); make(300,up=2.10,low=.98,track=.42,cords=True).save('logo_v.png'); make(300,up=2.78,low=.98,track=.42,cords=True).save('logo_l.png'); a.save('logo.png'); b.save('logo_stack.png'); o=Image.new('RGB',(max(a.width,b.width)+40,a.height+b.height+60),(70,50,110)); o.paste(a,(20,20),a); o.paste(b,(20,a.height+40),b); o.thumbnail((1800,1400)); o.save('logo_see.png'); print(a.size,b.size)
