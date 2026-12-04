import sys,os,struct,numpy as np
from PIL import Image
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from smd import SMD
from render_smd import render
W_,ST=sys.argv[1:3]
m=SMD(ST+'/d_headcrab/reference.smd')
for res,wd,ht in (('2560',96,48),('1280',64,32)):
    src=open(f'{W_}/rcr/snark/res/sprites/{res}/hud_d_snark_chain.spr','rb').read()
    head=bytearray(src[:40]); n=struct.unpack_from('<H',src,40)[0]; pal=src[40:42+3*n]
    im=render(m.tris,ST+'/d_headcrab',160,25,wd*8,ht*8)
    a=np.array(im).astype(int); mask=(np.abs(a-np.array((48,52,58))).sum(2)>6).astype(np.uint8)*255
    sil=Image.fromarray(mask); sil=sil.crop(sil.getbbox()); s=min((wd-2)/sil.width,(ht-2)/sil.height)
    sil=sil.resize((max(1,int(sil.width*s)),max(1,int(sil.height*s))),Image.LANCZOS)
    cv=Image.new('L',(wd,ht),0); cv.paste(sil,((wd-sil.width)//2,(ht-sil.height)//2))
    P=np.frombuffer(pal[2:],np.uint8).reshape(-1,3).astype(int)
    lum=P.sum(1)/3.0; top=lum.max()
    want=np.array(cv,float)/255*top
    pix=np.abs(want[...,None]-lum[None,None,:]).argmin(2).astype(np.uint8)
    fw,fh=(128,64) if res=='2560' else (64,32)
    full=np.full((fh,fw),pix[0,0],np.uint8); full[:ht,:wd]=pix
    struct.pack_into('<2i',head,20,fw,fh)
    struct.pack_into('<f',head,16,float(np.hypot(fw/2,fh/2)))
    frame=struct.pack('<5i',0,-fw//2,fh//2,fw,fh)+full.tobytes()
    os.makedirs(f'{W_}/rcr/satchel/res/sprites/{res}',exist_ok=True)
    open(f'{W_}/rcr/satchel/res/sprites/{res}/hud_d_headcrab.spr','wb').write(bytes(head)+pal+frame)
    print(res,'type/format',struct.unpack_from('<2i',src,8),'size',struct.unpack_from('<2i',src,20),'palette top',top,'len',len(src))
    cv.resize((wd*4,ht*4),Image.NEAREST).save(f'{ST}/../icon_{res}.png')
