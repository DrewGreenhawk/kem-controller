import numpy as np, math, struct, os, glob
from PIL import Image, ImageDraw, ImageFont, ImageFilter
W,H=320,480
JB=10; SC=10; HOLD=8; N=JB+SC+HOLD      # sequential write, then hold+spin
SPIN=30
def load_font(sz):
    try:
        f=ImageFont.truetype("fonts/DancingScript[wght].ttf",sz)
        try: f.set_variation_by_axes([700])
        except Exception: pass
        return f
    except Exception: return ImageFont.truetype("fonts/Pacifico-Regular.ttf",sz)
def render_word(text,maxw,maxh):
    sz=96
    while sz>12:
        f=load_font(sz); im=Image.new("RGBA",(maxw+80,maxh+80),(0,0,0,0)); d=ImageDraw.Draw(im)
        bb=d.textbbox((0,0),text,font=f); tw,th=bb[2]-bb[0],bb[3]-bb[1]
        if tw<=maxw and th<=maxh: break
        sz-=2
    im=Image.new("RGBA",(tw+20,th+20),(0,0,0,0)); d=ImageDraw.Draw(im)
    d.text((10-bb[0],10-bb[1]),text,font=f,fill=(255,255,255,255))
    a=np.array(im); a[:,:,3]=np.where(a[:,:,3]>110,255,0).astype(np.uint8); a[:,:,0:3]=255
    im=Image.fromarray(a,'RGBA'); ys,xs=np.where(a[:,:,3]>10)
    return im.crop((xs.min(),ys.min(),xs.max()+1,ys.max()+1))
jb=render_word("Jailbreak",290,120); sc=render_word("Success",250,120)

# BIG full-face bat with soft red glow for flair (fits once the dead `swarm`
# binary is removed from flash, freeing ~470K).
from PIL import ImageEnhance
base=Image.open("bat_clean.png").convert("RGB")
TW=292; TH=int(base.height*TW/base.width)
baseR=base.resize((TW,TH),Image.LANCZOS)
_a=np.array(baseR)
_alpha=((_a[:,:,0].astype(int)+_a[:,:,1]+_a[:,:,2])>40).astype(np.uint8)*255
masterI=Image.merge("RGBA",(*baseR.split(),Image.fromarray(_alpha,'L')))
_red=(_a[:,:,0]>60).astype(np.uint8)*255
glowI=Image.fromarray(np.dstack([_red,(_red*0.12).astype(np.uint8),(_red*0.10).astype(np.uint8)]).astype(np.uint8),'RGB')
glowI=glowI.resize((TW+18,TH+18)).filter(ImageFilter.GaussianBlur(6))
glowI=ImageEnhance.Brightness(glowI).enhance(0.38)
BAT_TOP=116; BAT_REGION=252
def bat_frame(i):
    s=1.0+0.035*math.sin(2*math.pi*i/SPIN)   # gentle breathe, always full-face
    w=max(8,int(round(TW*s))); h=max(8,int(round(TH*s)))
    return masterI.resize((w,h),Image.LANCZOS)
def reveal(fr,word,cy,p):
    if p<=0: return
    w=word.width; rw=max(1,int(round(w*p))); c=word.crop((0,0,rw,word.height))
    fr.paste(c,((W-w)//2,cy),c)
frames=[]
for i in range(N):
    fr=Image.new("RGB",(W,H),(0,0,0))
    gx=(W-glowI.width)//2; gy=BAT_TOP+(BAT_REGION-glowI.height)//2; fr.paste(glowI,(gx,gy))
    bf=bat_frame(i); fr.paste(bf,((W-bf.width)//2, BAT_TOP+(BAT_REGION-bf.height)//2), bf)
    jp = min(1.0, i/float(JB))
    sp = min(1.0, max(0.0, (i-JB)/float(SC)))
    reveal(fr,jb,16,jp); reveal(fr,sc,H-sc.height-20,sp)
    frames.append(fr)
frames[-1].save("splash_preview.png")
g=[f.convert("P",palette=Image.ADAPTIVE,colors=32,dither=Image.Dither.NONE) for f in frames]
g[0].save("splash_preview.gif",save_all=True,append_images=g[1:],duration=50,loop=0)
print("N",N,"gif KB",os.path.getsize("splash_preview.gif")//1024)

# ---- device RLE frames (RGB565, posterized reds for compact runs) ----
import struct as _st
def to565_poster(fr):
    a=np.array(fr).astype(np.uint16)
    r=a[:,:,0]; g=a[:,:,1]; b=a[:,:,2]
    # posterize red to 8 levels so gradient bat compresses but DG shading survives
    r=((r>>6)<<6)  # 4 red levels: compact runs
    return ((r>>3)<<11)|((g>>2)<<5)|(b>>3)
def rle(frame565):
    flat=frame565.flatten(); out=bytearray(); i=0; n=len(flat)
    while i<n:
        v=int(flat[i]); j=i+1
        while j<n and int(flat[j])==v and (j-i)<65535: j+=1
        out+=_st.pack('<HH', j-i, v); i=j
    return out
import shutil
od="colordeploy/splash"; shutil.rmtree(od,ignore_errors=True); os.makedirs(od)
tot=0
for i,fr in enumerate(frames):
    data=rle(to565_poster(fr))
    open("%s/frame%03d.rle"%(od,i),"wb").write(data); tot+=len(data)
print("RLE frames",len(frames),"total KB",tot//1024)
