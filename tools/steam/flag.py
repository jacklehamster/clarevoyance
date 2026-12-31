"""flag.py FOLDER - the thumbnails of the two trailers (thumb_en.jpg, thumb_fr.jpg): the still, and a small sewn flag in the corner that YouTube leaves free.
flag.py FOLDER NAME STILL X Y "ENGLISH" "FRENCH" - those of a short film (NAME_en.jpg, NAME_fr.jpg): a picture of it, its title in the middle of X, Y ("|" starts a new line)"""
from PIL import Image, ImageDraw, ImageFilter, ImageFont
import sys
own = len(sys.argv) > 2
b=Image.open(sys.argv[3] if own else 'docs/steam/trailer_1920x1080.jpg').convert('RGB').resize((1920,1080))
W,H,S=216,144,4
def fr():
    f=Image.new('RGB',(W*S,H*S),(250,248,240)); d=ImageDraw.Draw(f); d.rectangle((0,0,W*S//3,H*S),fill=(30,58,150)); d.rectangle((2*W*S//3,0,W*S,H*S),fill=(206,40,52)); return f
def uk():
    w,h=W*S,H*S; f=Image.new('RGB',(w,h),(26,44,120)); d=ImageDraw.Draw(f); wh=(250,248,240); rd=(200,30,48)
    import math
    def band(x0,y0,x1,y1,t,c,off=0):
        L=math.hypot(x1-x0,y1-y0); nx,ny=-(y1-y0)/L,(x1-x0)/L; a=off-t/2; e=off+t/2
        d.polygon([(x0+nx*a,y0+ny*a),(x1+nx*a,y1+ny*a),(x1+nx*e,y1+ny*e),(x0+nx*e,y0+ny*e)],fill=c)
    c=(w/2,h/2)
    for p in ((0,0),(w,0),(w,h),(0,h)): band(*c,*p,h*.2,wh)
    for p in ((0,0),(w,0),(w,h),(0,h)): band(*c,*p,h*.067,rd,h*.0333)
    d.rectangle((0,h*.5-h*.167,w,h*.5+h*.167),fill=wh); d.rectangle((w*.5-h*.167,0,w*.5+h*.167,h),fill=wh)
    d.rectangle((0,h*.4,w,h*.6),fill=rd); d.rectangle((w*.5-h*.1,0,w*.5+h*.1,h),fill=rd); return f
def patch(f):
    m=12; P=Image.new('RGBA',((W+2*m)*S,(H+2*m)*S)); d=ImageDraw.Draw(P); d.rounded_rectangle((0,0,P.width-1,P.height-1),16*S,fill=(24,20,58,255))
    k=Image.new('L',f.size); ImageDraw.Draw(k).rounded_rectangle((0,0,f.width-1,f.height-1),7*S,fill=255); P.paste(f,(m*S,m*S),k)
    # threads: fine lines, as if the flag were sewn; and a gold stitch round it, as on the covers
    t=Image.new('RGBA',P.size); q=ImageDraw.Draw(t)
    for y in range(m*S,(H+m)*S,3*S): q.line((m*S,y,(W+m)*S,y+S),fill=(0,0,30,34),width=S)
    P.alpha_composite(t); d=ImageDraw.Draw(P); g=(236,190,92,255); r=6*S; n=12*S
    for x in range(14*S,P.width-20*S,n*3//2): d.line((x,r,x+n-2*S,r),fill=g,width=2*S+2); d.line((x,P.height-r,x+n-2*S,P.height-r),fill=g,width=2*S+2)
    for y in range(14*S,P.height-20*S,n*3//2): d.line((r,y,r,y+n-2*S),fill=g,width=2*S+2); d.line((P.width-r,y,P.width-r,y+n-2*S),fill=g,width=2*S+2)
    return P.resize((P.width//S,P.height//S),Image.LANCZOS)
def title(i,t):
    x,y=int(sys.argv[4]),int(sys.argv[5]); m=Image.new('L',i.size); f=ImageFont.truetype('/System/Library/Fonts/Supplemental/STIXTwoText.ttf',150); f.set_variation_by_axes([700]); ImageDraw.Draw(m).multiline_text((x,y),t.replace('|','\n'),font=f,fill=255,anchor='mm',align='center',spacing=26)
    k=m.filter(ImageFilter.GaussianBlur(34)).point(lambda v:min(255,int(v*2.2))); i.paste((8,5,26,255),(0,0),k.point(lambda v:int(v*.8))); e=m.filter(ImageFilter.MaxFilter(9)); i.paste((206,152,58,255),(0,0),e); i.paste((250,244,230,255),(0,0),m)
for k,(n,f) in enumerate((('en',uk()),('fr',fr()))):
    i=b.copy().convert('RGBA'); p=patch(f); x,y=i.width-p.width-44,44; s=Image.new('L',i.size); s.paste(p.split()[3],(x+4,y+8)); s=s.filter(ImageFilter.GaussianBlur(12)).point(lambda v:int(v*.7)); i.paste((10,6,30,255),(0,0),s); i.alpha_composite(p,(x,y))
    if own: title(i,sys.argv[6+k])
    i.convert('RGB').save(f"{sys.argv[1]}/{sys.argv[2] if own else 'thumb'}_{n}.jpg",quality=92)
