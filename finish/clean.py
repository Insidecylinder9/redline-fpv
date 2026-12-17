"""Identify unsupported fragments of the Grigny scan in original bake order.
Weld 0.5 mm cells across atlas seams. Recover separate components only if an
edge or vertex comes within 3 mm of a supported surface. Test both directions
for vertex/face, edge/face and edge/edge. Never modify the archived mesh.
"""
from pathlib import Path
import argparse
import hashlib
import numpy as np

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('triangles', type=Path, help='FlightData/grigny.tri from the V2 pass')
parser.add_argument('mask', type=Path, help='where to write the V2.1 face mask')
args = parser.parse_args()
src = args.triangles
if src.resolve() == args.mask.resolve():
    parser.error('Choose a different filename for the output mask')
if src.stat().st_size % 36 or src.stat().st_size < 824310 * 36:
    parser.error('Expected little-endian float32 triangles from the V2 export')
geo=np.memmap(src,'<f4',mode='r').reshape(-1,3,3)
scan=geo[-824310:]
if hashlib.sha256(scan).hexdigest()!='5dbd3905e9ccd52bdfac26107e9bf76cce0a95a30dbb3ff89f36d68c2ca1eabc':
    parser.error('The scan does not match the original V2 geometry or triangle order')

def groups(precision):
    rounded=np.rint(scan.astype('d')/precision).astype(np.int64)
    key=(rounded[:,:,0]<<42)+(rounded[:,:,1]<<21)+rounded[:,:,2]
    v,idx=np.unique(key.ravel(),return_inverse=True)
    ids=idx.reshape(-1,3)
    roots=np.arange(len(v))
    while True:
        parent=roots[ids]
        pairs=parent.min(1,keepdims=True)
        if np.all(pairs==parent):break
        np.minimum.at(roots,parent,pairs)
        for _ in range(6):roots=roots[roots]
    _,hood,sizes=np.unique(parent[:,0],return_counts=True,return_inverse=True)
    return hood,sizes
tol=.003
bound=tol*tol
def dot(a,b):return np.einsum('ij,ij->i',a,b)
def safe(a,b):
    return np.divide(a,b,out=np.zeros_like(a),where=(b!=0))
def inside(p,a,n):
    tests=[dot(np.cross(a[:,(i+1)%3]-a[:,i],p-a[:,i]),n)>=-1e-18 for i in range(3)]
    return tests[0]&tests[1]&tests[2]
def edge_face(a,b):
    n=np.cross(b[:,1]-b[:,0],b[:,2]-b[:,0])
    valid=dot(n,n)>1e-20
    hits=np.zeros(len(n),bool)
    for k in range(3):
        p=a[:,k];u=a[:,(k+1)%3]-p
        dist=dot(b[:,0]-p,n)
        hits|=(dist*dist<=bound*dot(n,n))&inside(p,b,n)
        d=dot(u,n); t=safe(dist,d)
        hits|=(d!=0)&(t>=0)&(t<=1)&inside(p+u*t[:,None],b,n)
    return hits&valid
def edges(a,b):
    hits=np.zeros(len(a),bool)
    for i in range(3):
        p=a[:,i];u=a[:,(i+1)%3]-p
        aa=dot(u,u)
        for j in range(3):
            q=b[:,j];v=b[:,(j+1)%3]-q
            bb=dot(u,v);cc=dot(v,v);w=p-q
            dd=dot(u,w);ee=dot(v,w)
            # Endpoints against segments, with clamping for corners.
            diff=w-v*safe(ee,cc).clip(0,1)[:,None]
            hits|=dot(diff,diff)<=bound
            diff=w+u*safe(-dd,aa).clip(0,1)[:,None]
            hits|=dot(diff,diff)<=bound
            d=aa*cc-bb*bb
            s=safe(bb*ee-cc*dd,d); t=safe(aa*ee-bb*dd,d)
            diff=w+u*s[:,None]-v*t[:,None]
            hits|=(d>0)&(s>0)&(s<1)&(t>0)&(t<1)&(dot(diff,diff)<=bound)
    return hits
labels,sizes=groups(.0005)
anchor=sizes.argmax()
# Exact geometry for local floor panels only. Omit V2's discarded distant
# terrain. Each ground panel counts as an attachment to the shell.
prior=geo[:-len(scan)]
floor=prior[(prior[:,:,1].max(1)<=-.039)&(prior[:,:,1].min(1)>-2.2)&(np.max(np.abs(prior[:,:,[0,2]]),axis=(1,2))<21)]
f=np.concatenate((scan,floor))
lab=np.r_[labels,np.full(len(floor),anchor)]
lo=f.min(1); hi=f.max(1)
def candidates():
    # Thin X slabs reduce range queries to the local cell. Long floor
    # triangles are always checked. Never approximate a contact with a box.
    pairs=[]
    parts=np.flatnonzero(labels!=anchor)
    slab=np.floor(lo[:,0]*8)
    for key in np.unique(slab[parts]):
        ids=parts[slab[parts]==key]
        use=np.flatnonzero((hi[:,0]>=lo[ids,0].min()-tol)&(lo[:,0]<=hi[ids,0].max()+tol))
        left=lo[use];right=hi[use]; fields=lab[use]
        for i in ids:
            p=lo[i]-tol;q=hi[i]+tol
            other=(fields!=lab[i])
            for d in (2,1,0):other&=(right[:,d]>=p[d])&(left[:,d]<=q[d])
            for j in use[other]:pairs.append((i,j))
    return np.asarray(pairs,dtype=int).reshape(-1,2)
pairs=candidates()
retained={int(anchor)}
if len(pairs):
    a=f[pairs[:,0]].astype('d');b=f[pairs[:,1]].astype('d')
    links=lab[pairs[edge_face(a,b)|edge_face(b,a)|edges(a,b)]]
    while True:
        n=len(retained)
        for i,j in links:
            if i in retained or j in retained:retained.update([int(i),int(j)])
        if n==len(retained):break
keep=np.isin(labels,list(retained)).astype('u1')
print('components',len(sizes),'main',sizes[anchor],'pairs',len(pairs),'floor faces',len(floor))
print('supported',sorted((i,int(sizes[i])) for i in retained))
print('retained',keep.sum(),'removed',len(keep)-keep.sum(),'removed islands',len(sizes)-len(retained))
digest = hashlib.sha256(keep).hexdigest()
if digest != '77095fd7e247b958aa9c35baf5506452195caf14454d1b334b52dfc7c4fd3c56':
    raise ValueError('Contact tests gave a different mask. Check the V2 geometry and input file.')
args.mask.parent.mkdir(parents=True, exist_ok=True)
keep.tofile(args.mask)
print('Wrote', args.mask, 'SHA-256', digest)
