import numpy as np
from PIL import Image
def render(tris,texdir,yaw=0,pitch=0,W=500,H=500,fixed=False):
    """tris: [(tex,[(bone,p,n,uv)x3])]; view along +x of the rotated model"""
    ca,sa=np.cos(np.radians(yaw)),np.sin(np.radians(yaw)); cb,sb=np.cos(np.radians(pitch)),np.sin(np.radians(pitch))
    R=np.array([[cb,0,sb],[0,1,0],[-sb,0,cb]])@np.array([[ca,-sa,0],[sa,ca,0],[0,0,1]])
    P=np.array([[R@v[1] for v in t[1]] for t in tris]); lo=P.reshape(-1,3).min(0); hi=P.reshape(-1,3).max(0)
    sc=0.9*min(W/(hi[1]-lo[1]),H/(hi[2]-lo[2])); c=(lo+hi)/2
    if fixed: sc=W/200; c=np.zeros(3)
    img=np.full((H,W,3),(48,52,58),np.uint8); zb=np.full((H,W),-1e9); cache={}
    for k,(tex,vs) in enumerate(tris):
        if tex not in cache: cache[tex]=np.array(Image.open(f'{texdir}/{tex}').convert('RGB'))
        T=cache[tex]; X=W/2-(P[k,:,1]-c[1])*sc; Y=H/2-(P[k,:,2]-c[2])*sc; D=-P[k,:,0]
        x0,x1=max(int(X.min()),0),min(int(X.max())+1,W-1); y0,y1=max(int(Y.min()),0),min(int(Y.max())+1,H-1)
        den=(Y[1]-Y[2])*(X[0]-X[2])+(X[2]-X[1])*(Y[0]-Y[2])
        if x0>x1 or y0>y1 or abs(den)<1e-9: continue
        gx,gy=np.meshgrid(np.arange(x0,x1+1),np.arange(y0,y1+1))
        a=((Y[1]-Y[2])*(gx-X[2])+(X[2]-X[1])*(gy-Y[2]))/den; b=((Y[2]-Y[0])*(gx-X[2])+(X[0]-X[2])*(gy-Y[2]))/den; g=1-a-b
        d=a*D[0]+b*D[1]+g*D[2]; ok=(a>=-1e-4)&(b>=-1e-4)&(g>=-1e-4)&(d>zb[gy,gx])
        if not ok.any(): continue
        uv=[v[3] for v in vs]
        u=a*uv[0][0]+b*uv[1][0]+g*uv[2][0]; w=a*uv[0][1]+b*uv[1][1]+g*uv[2][1]
        col=T[((1-w)%1*T.shape[0]).astype(int)%T.shape[0],(u%1*T.shape[1]).astype(int)%T.shape[1]].astype(float)
        n=R@np.mean([v[2] for v in vs],0); lam=0.7+0.4*abs(n[0])/(np.linalg.norm(n)+1e-9)
        img[gy[ok],gx[ok]]=np.clip(col[ok]*lam,0,255); zb[gy[ok],gx[ok]]=d[ok]
    return Image.fromarray(img)
