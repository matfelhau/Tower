import re,base64,io,numpy as np
from PIL import Image
from px import *
def load(n):
    s=open(__import__('os').path.join(__import__('os').path.dirname(__import__('os').path.abspath(__file__)),'../../assets',n+'.js')).read();return np.asarray(Image.open(io.BytesIO(base64.b64decode(re.search(r"base64,([^']+)'",s)[1])))).astype(int)
def lit(A,v0=.42):
    R_,G,B_=A[...,0],A[...,1],A[...,2];out=np.zeros(A.shape);m=np.where(R_<128,R_%64,0);nx=(B_>>4)/7.5-1;nz=(B_&15)/7.5-1;ny=np.sqrt(np.clip(1-nx*nx-nz*nz,0,1));v=np.where(B_>0,.14+.12*ny+.5*np.clip(nx*.5+ny*.6+nz*.6,0,1),v0);t=G/110-1;v=v+t*np.clip(.35+v,.3,1.1);EM=[MI[k] for k in('eye','fire','soul','arc','slime','fr','fg')];v=np.where(np.isin(m,EM),G/255,v)
    for i,n in enumerate(MN):
        k=(R_<128)&(m==i);r=RAMPS[n];q=np.floor(np.clip(v[k],0,.999)*len(r)).astype(int);q=np.where(R_[k]>=64,np.minimum(q-2,1),q);out[k]=r[np.clip(q,0,len(r)-1)]
    out[R_==250]=(11,6,16);out[R_==255]=(52,42,58);return out
if __name__=='__main__':
    t=lit(load('tex'));t=np.concatenate([np.concatenate([t[i*192:(i+1)*192,:192],t[960+i*84:960+(i+1)*84][::-1][:, :264].repeat(1,0) if 0 else np.pad(t[960+i*84:960+(i+1)*84][::-1],((0,108),(0,0),(0,0)))],1) for i in range(5)]);save(t,'tex.png',2);p=load('props');save(lit(p[:,:512]),'props.png',3)
