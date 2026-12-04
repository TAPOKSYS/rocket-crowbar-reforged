import numpy as np, re
class SMD:
    def __init__(s, path=None):
        s.nodes=[]; s.frames=[]; s.tris=[]
        if not path: return
        L=[l.strip() for l in open(path,encoding='latin-1').read().replace('\r','').split('\n')]
        i=L.index('nodes')+1
        while L[i]!='end':
            m=re.match(r'(\d+)\s+"(.*)"\s+(-?\d+)',L[i]); s.nodes.append([m[2],int(m[3])]); i+=1
        i=L.index('skeleton')+1
        while L[i]!='end':
            if L[i].startswith('time'): s.frames.append({})
            else:
                a=L[i].split(); s.frames[-1][int(a[0])]=[float(x) for x in a[1:7]]
            i+=1
        if 'triangles' in L:
            i=L.index('triangles')+1
            while L[i]!='end':
                tex=L[i]; vs=[]
                for v in L[i+1:i+4]:
                    a=v.split(); vs.append((int(a[0]),np.array(a[1:4],float),np.array(a[4:7],float),np.array(a[7:9],float)))
                s.tris.append((tex,vs)); i+=4
    def idx(s,n): return [x[0] for x in s.nodes].index(n)
    def save(s,path):
        o=['version 1','nodes']+[f'{i} "{n}" {p}' for i,(n,p) in enumerate(s.nodes)]+['end','skeleton']
        for t,f in enumerate(s.frames):
            o.append(f'time {t}')
            o+=[f'{i} '+' '.join(f'{x:.6f}' for x in f[i]) for i in sorted(f)]
        o.append('end')
        if s.tris:
            o.append('triangles')
            for tex,vs in s.tris:
                o.append(tex)
                for b,p,n,uv in vs:
                    o.append(f'{b} '+' '.join(f'{x:.6f}' for x in (*p,*n,*uv)))
            o.append('end')
        open(path,'w').write('\n'.join(o)+'\n')
def local(v):
    x,y,z,a,b,c=v
    ca,sa,cb,sb,cc,sc=np.cos(a),np.sin(a),np.cos(b),np.sin(b),np.cos(c),np.sin(c)
    R=np.array([[cc,-sc,0],[sc,cc,0],[0,0,1]])@np.array([[cb,0,sb],[0,1,0],[-sb,0,cb]])@np.array([[1,0,0],[0,ca,-sa],[0,sa,ca]])
    M=np.eye(4); M[:3,:3]=R; M[:3,3]=(x,y,z); return M
def params(M):
    R=M[:3,:3]; b=-np.arcsin(np.clip(R[2,0],-1,1))
    if abs(R[2,0])<0.99999: a=np.arctan2(R[2,1],R[2,2]); c=np.arctan2(R[1,0],R[0,0])
    else: a=0; c=np.arctan2(-R[0,1],R[1,1])
    return [*M[:3,3],a,b,c]
def world(smd,f=0):
    W=[None]*len(smd.nodes); fr=dict(smd.frames[0]); fr.update(smd.frames[f])
    def get(i):
        if W[i] is None:
            p=smd.nodes[i][1]; M=local(fr[i]); W[i]=M if p<0 else get(p)@M
        return W[i]
    for i in range(len(W)): get(i)
    return W
