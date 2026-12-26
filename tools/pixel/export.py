"""Lager spriteark: R=materiale (+64 indre kant, 250 kontur), G=tone eller glød, B=normal (4+4 bit)."""
import base64,io,json,sys,time
from multiprocessing import Pool
from PIL import Image
from cast import *
from ranger import ranger
from rest import rest,warrior_rest,wizard_rest
from evne_pose import nova,regn,NOVA,REGN
EM={MI[k] for k in('eye','fire','soul','arc','slime')}
import os;OUT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..','assets')
def raw(P,yaw,sc,W,H,ox,oy,rad=1.3,hgt=2.1,depth=False):
    b=Buf(W,H,ox,oy);px._id[0]=20000;draw(b,P,yaw=yaw,scale=sc,rad=rad*sc,hgt=hgt*sc);z=b.z;ids=b.id;m=b.m
    if not(m>=0).any():return None
    edge=np.zeros(z.shape,bool);out=np.zeros(z.shape,bool);zo=np.full(z.shape,1e9)
    for dy,dx in((0,1),(1,0),(0,-1),(-1,0)):
        nz=np.roll(z,(dy,dx),(0,1));ni=np.roll(ids,(dy,dx),(0,1));edge|=(ni!=ids)&(m>=0)&(ni>0)&(z-nz>.03);o=(m<0)&(ni>0);out|=o;zo=np.where(o,np.minimum(zo,nz),zo)
    key=np.array([.55,.68,.48]);key/=np.linalg.norm(key);hv=key-D;hv/=np.linalg.norm(hv);sp=np.clip(b.n@hv,0,1)**20*b.sp*.55
    t=b.t+sp;G=np.clip(np.round((t+1)*110),0,255);e=np.isin(m,list(EM));G=np.where(e,np.clip(b.em,0,1)*255,G)
    R_=np.where(m>=0,m+64*(edge&~e),255);R_=np.where(out,250,R_);nb=np.clip(np.round((b.n[...,0]+1)*7.5),0,15)*16+np.clip(np.round((b.n[...,2]+1)*7.5),0,15)
    q=(R_==250)|(edge&~e);G=np.where(q,0,np.where(e,np.round(G/12)*12,np.round(G/6)*6)).clip(0,255);nb=np.where(R_==250,0,nb)
    im=np.stack([R_,G,nb],-1).astype(np.uint8);k=R_!=255;ys,xs=np.where(k);y0,y1,x0,x1=ys.min(),ys.max()+1,xs.min(),xs.max()+1
    r=dict(im=im[y0:y1,x0:x1],ox=int(x0-ox),oy=int(y0-oy))
    if depth:zz=np.where(m>=0,z,zo);r['z']=np.clip(np.round((np.where(k,zz,0)[y0:y1,x0:x1]+2.2)*55),0,255).astype(np.uint8)
    return r
def pack(frames,wmax=1024):
    order=sorted(range(len(frames)),key=lambda i:-frames[i]['im'].shape[0]);x=y=h=0;pos=[None]*len(frames)
    for i in order:
        H_,W_=frames[i]['im'].shape[:2]
        if x+W_>wmax:x=0;y+=h;h=0
        pos[i]=(x,y);x+=W_;h=max(h,H_)
    dep='z' in frames[0];A=np.zeros((y+h,wmax*(2 if dep else 1),3),np.uint8);A[...,0]=255;meta=[]
    for f,(x,y) in zip(frames,pos):
        H_,W_=f['im'].shape[:2];A[y:y+H_,x:x+W_]=f['im'];meta.append([x,y,W_,H_,f['ox'],f['oy']])
        if dep:A[y:y+H_,wmax+x:wmax+x+W_,1]=f['z']
    return A,meta
def png(A):
    b=io.BytesIO();Image.fromarray(A).save(b,'PNG',optimize=True);return 'data:image/png;base64,'+base64.b64encode(b.getvalue()).decode()
def write(name,A,obj):
    s=f"(self.ASSETS=self.ASSETS||{{}}).{name}={json.dumps(obj,separators=(',',':'))};\nASSETS.{name}.png='{png(A)}';\n";open(f'{OUT}/{name}.js','w').write(s);return len(s)
SWING=dict(lean=[-.08,-.17,-.20,.10,.30,.34,.28,.18,.08,.02],squash=[1,.97,.96,.97,.93,.93,.95,.97,.99,1],twist=[.05,.16,.22,-.05,-.2,-.24,-.18,-.1,-.04,0]) # tar sats, slår gjennom, henter seg inn
FOE=dict(lean=[-.03,-.09,-.15,-.17,.22,.27,.15,.04],squash=[1,.99,.97,.96,.95,.94,.97,1])
def en(f,blade_=False):
    # blade_: sverdet heves og hugges ned
    def g(a,i):
        if a=='walk':t=2*np.pi*i/8;return body(f(t,1.1),.05,.035*abs(np.cos(t)),.12*np.sin(t))
        if a=='atk':return body(f(0,0,([.15,.45,.8,1,-.9,-1.25,-.8,-.25] if blade_ else [.1,.25,.4,.55,.66,.78,.88,.96])[i]),FOE['lean'][i],0,0,FOE['squash'][i])
        return f(i*np.pi/2,0,0.)
    return g
REST=dict(rest=(6,8),stroll=(12,8),draw=(6,8),drawgo=(6,8)) # The Hearth: våpenet er vekk. draw trekker det, og baklengs settes det bort
def hero(f,a,i):
    if a=='nova':return nova(i)
    if a=='regn':return regn(i)
    if f is ranger:return ranger(a,i)
    if a in REST:return rest(warrior_rest if f is warrior else wizard_rest,a,i)
    if a=='idle':return body(f(i*np.pi/3,0,None,np.sin(i*np.pi/3)),0,.012*np.sin(i*np.pi/3))
    if a=='walk':t=np.pi*i/6;return body(f(t,1.25),.13,.05*abs(np.cos(t))-.01,.15*np.sin(t),.985)
    if a=='roll':
        # kaster seg fram lavt over gulvet, glir og reiser seg
        return body(f([5.2,1.2,1.4,1.55,1.65,1.75,2.2,2.8][i],[.6,1.7,1.9,1.9,1.85,1.7,1.2,.7][i]),[.18,.38,.47,.48,.45,.38,.24,.10][i],0,[0,.2,.3,.3,.25,.2,.1,0][i],[.86,.84,.82,.82,.83,.85,.88,.95][i])
    m=int(a[3:] or 0);k=([.08,.2,.3,.38,.47,.56,.66,.78,.9,.97] if f is warrior else [.14,.28,.42,.5,.55,.62,.7,.8,.9,.97])[i];w=1. if f is warrior else .55;tw=0 if f is warrior else 1
    P=f(0,0,k,0,m) if f is warrior else f(0,0,k)
    return body(P,SWING['lean'][i]*w*(1.35 if m==2 else 1),(.06 if m==2 and i in(1,2) else 0),SWING['twist'][i]*tw*w,SWING['squash'][i])
E8=dict(idle=(4,8),walk=(8,8),atk=(8,8));CR=dict(E8,die=(6,4));HERO=dict(idle=(6,8),walk=(12,8),atk=(10,8),roll=(8,8),**REST)
CAST={'warrior':(warrior,dict(HERO,atk1=(10,8),atk2=(10,8)),1.),'wizard':(wizard,dict(HERO,nova=(NOVA,8)),1.),'hunter':(ranger,dict(HERO,atk=(12,8),regn=(REGN,8)),1.),
 'skjelett':(skeleton,CR,1.),'bueskytter':(archer,CR,1.),'druknet':(drowned,E8,1.),'gjenferd':(ghost,E8,1.),'gast':(ghoul,CR,1.),'kaller':(cultist,CR,1.05),'gravvakt':(guard,CR,1.08),'skalle':(skull,E8,1.),'dukke':(dummy,dict(idle=(1,8)),1.),
 'vokter':(warden,CR,1.4),'klokkeren':(boss,CR,1.75),
 'm_warrior':(minne('warrior'),CR,1.1),'m_wizard':(minne('wizard'),CR,1.1),'m_hunter':(minne('hunter'),CR,1.1)}
HER=('warrior','wizard','hunter')
def job(a):
    nm,an,d,i=a;f,A,sc=CAST[nm]
    if an=='die':P=crumble(f(0,0,0.),(i+1)/6)
    else:P=hero(f,an,i) if nm in HER else en(f,nm in('skjelett','vokter','gravvakt','m_warrior'))(an,i)
    W_=int(170*sc);return raw(P,d*(np.pi/4 if A[an][1]==8 else np.pi/2),sc,W_,W_,W_//2,int(W_*.74),rad=1.75,hgt=2.75)
def pj(a):
    nm,i=a;f=CAST[nm][0];return raw(hero(f,'idle',i),.62,2.6,300,300,150,230,rad=1.4,hgt=2.4)
def fange(a):
    # The Endless Cells: figurene og bildene deres står i prisoner.py
    from prisoner import frame,ARK
    nm,an,d,i=a;A,sc=ARK[nm];return raw(frame(nm,an,i),d*(np.pi/4 if A[an][1]==8 else np.pi/2),sc,300,300,150,215,rad=1.75,hgt=2.75)
def kor(a):
    # The Choirmaster og sangerne: figurene står i choir.py
    from choir import frame,ARK
    nm,an,d,i=a;A,sc=ARK[nm];return raw(frame(nm,an,i),d*(np.pi/4 if A[an][1]==8 else np.pi/2),sc,420,420,210,320,rad=2.1,hgt=3.7)
def dronning(a):
    # The Drowned Queen: figuren står i queen.py
    from queen import frame,ARK
    nm,an,d,i=a;A,sc=ARK[nm];return raw(frame(an,i),d*(np.pi/4 if A[an][1]==8 else np.pi/2),sc,420,420,210,300,rad=2.1,hgt=3.4)
def navngitt(a):
    # The Named Dead: ett ark for hvert par av krefter, i named.py
    from named import frame,ARK
    nm,an,d,i=a;A,sc=ARK[nm];return raw(frame(nm,an,i),d*(np.pi/4 if A[an][1]==8 else np.pi/2)+(.4 if an=='die' else 0),sc,300,300,150,215,rad=1.75,hgt=2.75)
def tyv(a):
    # The Grave Robber, i robber.py
    from robber import frame,ARK
    nm,an,d,i=a;A,sc=ARK[nm];return raw(frame(an,i),d*(np.pi/4 if A[an][1]==8 else np.pi/2),sc,300,300,150,215,rad=1.75,hgt=2.75)
if __name__=='__main__':
    from prisoner import ARK
    from choir import ARK as KOR
    from queen import ARK as DRONNING
    from named import ARK as NAVN
    from robber import ARK as TYV
    OWN={n:fange for n in ARK}|{n:kor for n in KOR}|{n:dronning for n in DRONNING}|{n:navngitt for n in NAVN}|{n:tyv for n in TYV};ARK={**ARK,**KOR,**DRONNING,**NAVN,**TYV}
    import os;os.makedirs(OUT,exist_ok=True);t=time.time();names=[a for a in ARK if a in NAVN] if 'named' in sys.argv else [a for a in sys.argv[1:] if a in CAST or a in ARK] if len(sys.argv)>1 else [*CAST,*ARK]
    with Pool(4) as p:
        for nm in names:
            A=ARK[nm][0] if nm in ARK else CAST[nm][1];J=[(nm,an,d,i) for an,(n,k) in A.items() for d in range(k) for i in range(n)];F=p.map(OWN.get(nm,job),J,chunksize=8);im,meta=pack(F);idx={};c=0
            for an,(n,k) in A.items():idx[an]=[c,n,k];c+=n*k
            print(nm,im.shape,write(nm,im,dict(a=idx,f=meta))//1024,'kB',round(time.time()-t),flush=True)
        if len(sys.argv)<2 or 'portrett' in sys.argv:
            F=p.map(pj,[(n,i) for n in HER for i in range(6)]);im,meta=pack(F);print('portrett',im.shape,write('portrett',im,dict(f=meta))//1024)
    json.dump
    open(f'{OUT}/palette.js','w').write('(self.ASSETS=self.ASSETS||{}).pal='+json.dumps({k:[int(c[0])|int(c[1])<<8|int(c[2])<<16 for c in v] for k,v in RAMPS.items()},separators=(',',':'))+';\n')
