"""Lit contact sheet of a baked sheet:  preview.py name out.png [first] [count] [zoom]"""
import sys
from PIL import Image
import numpy as np
name,out=sys.argv[1:3]; first=int(sys.argv[3]) if len(sys.argv)>3 else 0; cnt=int(sys.argv[4]) if len(sys.argv)>4 else 40; z=int(sys.argv[5]) if len(sys.argv)>5 else 2
c=np.asarray(Image.open(f"art/solstice/{name}_c.png")).astype(float)/255; n=np.asarray(Image.open(f"art/solstice/{name}_n.png")).astype(float)/255
v=n[...,:3]*2-1; L=np.array([-.5,.5,.7]);L/=np.linalg.norm(L); d=np.clip((v*L).sum(-1),0,1)
rim=np.clip((v*np.array([.8,.45,-.2])).sum(-1),0,1)**2
bg=np.array([.10,.13,.24]); lit=c[...,:3]*(np.array([.30,.36,.58])+d[...,None]*np.array([1.,.82,.6])*.9)+rim[...,None]*np.array([.2,.3,.5])+c[...,:3]*n[...,3:]*.9
im=np.where(c[...,3:]>.5,np.clip(lit,0,1),bg)
W,H=128,112; cols=10; rows=(cnt+cols-1)//cols; o=np.zeros((rows*H,cols*W,3))+bg
for i in range(cnt):
    j=first+i; y,x=j//16*H,j%16*W
    if y+H<=im.shape[0]: o[i//cols*H:(i//cols+1)*H,i%cols*W:(i%cols+1)*W]=im[y:y+H,x:x+W]
Image.fromarray((o*255).astype('uint8')).resize((cols*W*z//1,rows*H*z),0).save(out)
