"""Hvor likt blir lagene lagt sammen av spillet, en figur tegnet i ett stykke? Alle bilder, i alle bevegelser og retninger.
Kjør: tests/look <mappe> og så python3 tools/pixel/gear_check.py <mappe> [alle]. Uten «alle» prøves hvert 23. bilde (rundt ett minutt). Med «alle» tar det rundt tjue. Sett 0 til 3 er hele sjeldenheter, 4 er blandet, og 5 har gear på alle ti plassene."""
import sys,time;from multiprocessing import Pool
import gear as G,export;from gear import np
from see import lit
SETS=[(k,)*4 for k in range(4)]+[(1,2,3,0)]*2
def ark(h,n):
    f=open(f'{sys.argv[1]}/{h}{n}.ark','rb');W,H,c=map(int,f.readline().split());F=[tuple(map(int,f.readline().split())) for _ in range(c)]
    return np.frombuffer(f.read(),np.uint8).reshape(3,H,W).transpose(1,2,0),F
def full(im,ox,oy):
    A=np.zeros((170,170,3),np.uint8);A[...,0]=255;y,x=oy+125,ox+85;A[y:y+im.shape[0],x:x+im.shape[1]]=im;return lit(A.astype(int)).clip(0,255).astype(int)
def one(a):
    h,n,an,d,i,k=a;P=[]
    for q in ['body']+list(zip(G.SLOTS,SETS[n]))+([(s,j%4) for j,s in enumerate(G.MORE)] if n==5 else [('own_shoulder',SETS[n][2]),('own_cape',0 if h=='warrior' else SETS[n][2])]):G.SEL[0]=q;P+=export.hero(G.FIG[h],an,i)
    G.SEL[0]=None;r=export.raw(P,d*np.pi/4,1.,170,170,85,125,rad=1.75,hgt=2.75);im,F=S[h,n];x,y,w,g,ox,oy=F[k]
    A,B=full(r['im'],r['ox'],r['oy']),full(im[y:y+g,x:x+w],ox,oy);bg=(52,42,58);m=(A!=bg).any(-1)|(B!=bg).any(-1);return a,int(m.sum()),int(((abs(A-B).max(-1)>40)&m).sum())
if __name__=='__main__':
    t=time.time();S={(h,n):ark(h,n) for h in G.HEROES for n in range(6)};J=[]
    for h in G.HEROES:
        for n in range(6):
            k=0
            for an,(c,dr) in G.ANIM[h].items():
                for d in range(dr):
                    for i in range(c):J.append((h,n,an,d,i,k));k+=1
    if 'alle' not in sys.argv:J=J[::23]
    with Pool() as p:R=p.map(one,J,4)
    for h in G.HEROES:
        for n in range(6):q=[r for r in R if r[0][:2]==(h,n)];w=max(q,key=lambda r:r[2]/r[1]);print(h,n,len(q),'bilder, ulikt %.1f %%, verst %.1f %%'%(100*sum(r[2] for r in q)/sum(r[1] for r in q),100*w[2]/w[1]),w[0][2:5],flush=True)
    print(round(time.time()-t),'s')
