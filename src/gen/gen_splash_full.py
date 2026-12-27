import numpy as np, math, random, os
from PIL import Image, ImageDraw, ImageFont, ImageFilter
random.seed(7)
W,H=320,480
# ---- bat ----
bat=Image.open("bat_dg.png").convert("RGBA")
a=np.array(bat); lum=a[:,:,:3].max(2); a[:,:,3]=np.where(lum>22,255,0).astype(np.uint8)
bat=Image.fromarray(a,'RGBA'); bat=bat.crop(bat.getbbox())
BW=286; BH=int(bat.height*BW/bat.width); bat=bat.resize((BW,BH),Image.LANCZOS)
ecy=210; ox=(W-BW)//2; oy=ecy-BH//2; ecx=W//2
# ---- text renderers ----
def fit(text,path,maxw,axes=None):
    s=140
    while s>12:
        f=ImageFont.truetype(path,s)
        if axes:
            try: f.set_variation_by_axes(axes)
            except: pass
        d=ImageDraw.Draw(Image.new("RGB",(10,10)))
        bb=d.textbbox((0,0),text,font=f)
        if bb[2]-bb[0]<=maxw: return f
        s-=2
    return f
def word(text,path,maxw,axes=None):
    f=fit(text,path,maxw,axes)
    d=ImageDraw.Draw(Image.new("RGB",(10,10))); bb=d.textbbox((0,0),text,font=f)
    im=Image.new("RGBA",(bb[2]-bb[0]+24,bb[3]-bb[1]+24),(0,0,0,0))
    ImageDraw.Draw(im).text((12-bb[0],12-bb[1]),text,font=f,fill=(255,255,255,255))
    al=np.array(im)[:,:,3]; ys,xs=np.where(al>40)
    return im.crop((xs.min()-2,ys.min()-2,xs.max()+3,ys.max()+3))
jb=word("Jailbreak","fonts/DancingScript[wght].ttf",300,[700])
su=word("SUCCESS","fonts/RussoOne.ttf",250)
jb_x=(W-jb.width)//2; jb_y=oy-26-jb.height
su_x=(W-su.width)//2; su_y=oy+BH+34
# pen-tip path along the cursive ink
jbA=np.array(jb)[:,:,3]; cent=[]
for x in range(jb.width):
    col=np.where(jbA[:,x]>60)[0]; cent.append(int(col.mean()) if len(col) else None)
for x in range(jb.width):
    if cent[x] is None: cent[x]=cent[x-1] if x>0 and cent[x-1] is not None else jb.height//2
# ---- shards + sparks for the blast ----
TS=15; tiles=[]
for ty in range(0,BH,TS):
    for tx in range(0,BW,TS):
        c=bat.crop((tx,ty,min(tx+TS,BW),min(ty+TS,BH)))
        if c.size[0]<2 or c.size[1]<2 or c.getextrema()[3][1]==0: continue
        cx=ox+tx+c.size[0]/2; cy=oy+ty+c.size[1]/2; dx=cx-ecx; dy=cy-ecy; d=math.hypot(dx,dy)+1
        ang=math.atan2(dy,dx)+random.uniform(-0.35,0.35); spd=(2.2+d*0.085)*random.uniform(0.8,1.5)
        tiles.append([c,cx,cy,math.cos(ang)*spd,math.sin(ang)*spd-1.3,random.uniform(-22,22)])
sparks=[[ecx,ecy,math.cos(a)*s,math.sin(a)*s,random.uniform(2,5)] for a,s in [(random.uniform(0,6.28),random.uniform(4,15)) for _ in range(60)]]
# ---- phases ----
P_BAT,P_JB,P1,P_SU,P_HOLD,P_EXP,P_END=4,11,1,5,2,14,2
def bat_layer(fr,alpha=255,scale=1.0):
    b=bat
    if scale!=1.0:
        b=bat.resize((max(1,int(BW*scale)),max(1,int(BH*scale))),Image.LANCZOS)
    if alpha<255:
        ar=np.array(b); ar[:,:,3]=(ar[:,:,3]*alpha//255); b=Image.fromarray(ar,'RGBA')
    fr.paste(b,((W-b.width)//2,ecy-b.height//2),b)
frames=[]
def draw_jb(fr,prog):
    if prog<=0: return
    rx=int(jb.width*min(1,prog))
    crop=jb.crop((0,0,rx,jb.height)); fr.paste(crop,(jb_x,jb_y),crop)   # no pen dot
def draw_su(fr,prog):
    if prog<=0: return
    sc=1.0+(1-prog)*0.6; bl=(1-prog)*4
    s=su.resize((int(su.width*sc),int(su.height*sc)),Image.LANCZOS)
    if bl>0.3: s=s.filter(ImageFilter.GaussianBlur(bl))
    ar=np.array(s); ar[:,:,3]=(ar[:,:,3]*min(1,prog)).astype(np.uint8); s=Image.fromarray(ar,'RGBA')
    fr.paste(s,((W-s.width)//2, su_y+su.height//2 - s.height//2),s)
# P_BAT: bat phases in
for i in range(P_BAT):
    fr=Image.new("RGBA",(W,H),(0,0,0,255)); p=(i+1)/P_BAT
    bat_layer(fr,alpha=int(255*p),scale=1.15-0.15*p); frames.append(fr)
# P_JB: write Jailbreak
for i in range(P_JB):
    fr=Image.new("RGBA",(W,H),(0,0,0,255)); bat_layer(fr); draw_jb(fr,(i+1)/P_JB); frames.append(fr)
# P1 pause
for i in range(P1):
    fr=Image.new("RGBA",(W,H),(0,0,0,255)); bat_layer(fr); draw_jb(fr,1.0); frames.append(fr)
# P_SU: SUCCESS phases in
for i in range(P_SU):
    fr=Image.new("RGBA",(W,H),(0,0,0,255)); bat_layer(fr); draw_jb(fr,1.0); draw_su(fr,(i+1)/P_SU); frames.append(fr)
# P_HOLD full composition
for i in range(P_HOLD):
    fr=Image.new("RGBA",(W,H),(0,0,0,255)); bat_layer(fr); draw_jb(fr,1.0); draw_su(fr,1.0); frames.append(fr)
# P_EXP: everything blows up
for t in range(1,P_EXP+1):
    fr=Image.new("RGB",(W,H),(0,0,0)); d=ImageDraw.Draw(fr,'RGBA')
    tf=max(0.0,1-(t-1)/4)                      # text fades fast as blast hits
    if tf>0:
        o=fr.convert("RGBA"); draw_jb(o,1.0); draw_su(o,1.0)
        oa=np.array(o); oa[:,:,3]=(oa[:,:,3]*tf).astype(np.uint8)
        fr=Image.alpha_composite(fr.convert("RGBA"),Image.fromarray(oa,'RGBA')).convert("RGB"); d=ImageDraw.Draw(fr,'RGBA')
    for rk,col in ((1.0,(255,150,40)),(0.7,(255,90,30))):
        R=int(t*17*rk); al=max(0,180-t*9)
        if al>0: d.ellipse([ecx-R,ecy-int(R*0.7),ecx+R,ecy+int(R*0.7)],outline=(*col,al),width=max(1,6-t//3))
    for c,cx,cy,vx,vy,sp in tiles:
        fade=max(0.0,1-t/(P_EXP*1.05))
        if fade<=0: continue
        nx=cx+vx*t; ny=cy+vy*t+0.14*t*t; rc=c.rotate(sp*t,expand=True,resample=Image.BILINEAR)
        if fade<1:
            ra=np.array(rc); ra[:,:,3]=(ra[:,:,3]*fade).astype(np.uint8); rc=Image.fromarray(ra,'RGBA')
        fr.paste(rc,(int(nx-rc.width/2),int(ny-rc.height/2)),rc)
    for s in sparks:
        x=s[0]+s[2]*t; y=s[1]+s[3]*t+0.14*t*t; r=s[4]*max(0,1-t/P_EXP)
        if r>0.4:
            col=(255,255,200) if t<4 else (255,max(0,170-t*4),40)
            d.ellipse([x-r,y-r,x+r,y+r],fill=(*col,max(0,255-t*10)))
    if t<=4:
        ov=Image.new("RGBA",(W,H),(255,255,255,int(235*max(0,1-(t-1)/4))))
        fr=Image.alpha_composite(fr.convert("RGBA"),ov).convert("RGB")
    frames.append(fr.convert("RGBA"))
for i in range(P_END): frames.append(Image.new("RGBA",(W,H),(0,0,0,255)))
frames=[f.convert("RGB") for f in frames]
g=[f.convert("P",palette=Image.ADAPTIVE,colors=128) for f in frames]
g[0].save("splash_full_preview.gif",save_all=True,append_images=g[1:],duration=55,loop=0)
print("total frames",len(frames),"gif KB",os.path.getsize("splash_full_preview.gif")//1024)

# ---- device RLE frames ----
import struct as _st, shutil
def to565(fr):
    a=np.array(fr).astype(np.uint16); r=a[:,:,0];g=a[:,:,1];b=a[:,:,2]
    r=(r>>4)<<4; g=(g>>4)<<4; b=(b>>4)<<4           # light posterize (keeps orange/yellow/white)
    return ((r>>3)<<11)|((g>>2)<<5)|(b>>3)
def rle(f):
    flat=f.flatten(); out=bytearray(); i=0; n=len(flat)
    while i<n:
        v=int(flat[i]); j=i+1
        while j<n and int(flat[j])==v and j-i<65535: j+=1
        out+=_st.pack('<HH',j-i,v); i=j
    return out
od="colordeploy/splash"; shutil.rmtree(od,ignore_errors=True); os.makedirs(od)
tot=0
for i,fr in enumerate(frames):
    data=rle(to565(fr)); open("%s/frame%03d.rle"%(od,i),"wb").write(data); tot+=len(data)
print("RLE frames",len(frames),"total KB",tot//1024)
