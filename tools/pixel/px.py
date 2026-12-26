"""Pixelmotor: former beregnes punkt for punkt i lav oppløsning og fargelegges fra faste fargeramper."""
import numpy as np
S=24*2**.5; C30=.8660254; 
D=np.array([-C30/2**.5,-.5,-C30/2**.5])           # blikkretning
R=np.array([1,0,-1])/2**.5; U=np.array([-.5/2**.5,C30,-.5/2**.5])
hexc=lambda h:np.array([int(h[i:i+2],16) for i in(1,3,5)],float)
def ramp(s):return np.array([hexc(h) for h in s.split()])
RAMPS={k:ramp(v) for k,v in dict(
 stone='#0e0a14 #1b1420 #2a202d #3d303b #54434a #6e5a58 #8b7467 #a98f78 #c9b08e',
 floor='#100c15 #1d1722 #2d2430 #41353e #594a4d #75625c #927c6c #b0977f #cfb695',
 steel='#0c0d16 #191c2a #2a3042 #414a5e #5e6a7d #8290a0 #acb8c0 #d6dcd8 #fbf7e6',
 red='#17060f #2c0a17 #4a0f1d #6e1622 #941f26 #bb3029 #db5033 #f07f4a',
 gold='#1c0f12 #3b1f17 #64381b #935a20 #c28529 #e6b33e #f8dc72 #fff6c0',
 leather='#120a0f #22131a #381f1f #533024 #70452d #92623c #b58553',
 bone='#1a1118 #33242a #564039 #7f6450 #a78a69 #cdb388 #e8d7ac #fbf3d6',
 dark='#07050b #0c0911 #14101a #1e1824 #2a2230',
 moss='#0f1512 #1a251a #2a3a22 #40542b #5f7437 #86944a',
 blue='#0a0a1c #141632 #1f2652 #2c3c78 #3d5aa0 #5a83c2 #8bb4dc #c4e2f0', green='#0a120f #13221a #1e3725 #2d5230 #44713a #668f45 #94b05c #c8d488',
 skin='#1c0e12 #3c1f20 #6b3a30 #9c6045 #c98a60 #e6b688 #f7dcb4', hair='#26202a #4a4450 #77717a #a5a09f #cfcabd #eeeadb #fffdf2', purple='#120a1a #22122f #3a1d4a #5a2d68 #7f4488 #a868a4 #d29ac0',
 drown='#0a1614 #12282a #1d4240 #2f6259 #4c8570 #78a886 #aecb9e #e0ecc0', ghost='#141830 #252c52 #3d4a7c #5f72a8 #8a9fcc #b6c8e6 #dfeaf8 #ffffff', rust='#120b10 #2a171a #472522 #6b3829 #905030 #b47044 #d69a68',
 crim='#0d0409 #1c0710 #330b18 #521020 #741827 #992a2f #c0503f', bronze='#160d12 #2f1a18 #52301f #7c4c26 #a87035 #cf9a4c #ecc97a #fff0b8', arc='#0e2a4a #175a8a #28a0c8 #6ae0ee #c4fbff #ffffff', slime='#3a5a10 #7aa81c #c4e83c #f2ff9a', eye='#ff7a2a #ffb84a #fff0a0', soul='#0a1a24 #0d3340 #12586a #1d8c8f #3cc4ae #8df0cc #e4fff0', fg='#1c4a14 #3f8a1c #8ac42c #d2ee58 #f6ffb0 #ffffff', fr='#4a0a10 #9a1414 #e03018 #ff6a28 #ffb068 #ffe8c8', fire='#7a1a12 #c23a14 #f0761e #ffb63a #ffe88a #fffbe0', wood='#140b0f #26151a #3f2420 #5c3828 #7d5135 #a07048 #c2955f',
 f_d='#081416 #0f2426 #1a393a #285352 #3d716a #5c9284 #84b39d #b0d0b4 #dcead0', w_d='#071215 #0d2024 #163337 #224a4d #346765 #50877e #77a898 #a5c8ae #d5e4c8', alge='#0a1a14 #123022 #1d4a2e #30683a #4f8a44 #82ad54 #bccf74',
 f_c='#0b0a1a #15142e #232248 #353463 #4c4a82 #6a68a2 #908fc0 #bab9da #e6e4f2', f_c2='#080714 #0e0d22 #171635 #22214b #312f64 #45437f #615f9c #8583b8 #b2b0d6', w_c='#090817 #121128 #1e1d40 #2f2d5a #454277 #615e94 #8582b0 #afacca #dcd9e8', glasb='#0d1f58 #1d46a4 #3f86e0 #92cdf8 #e6f8ff', glasr='#4a0f38 #962058 #dc4c78 #f8a0a4 #ffe8dc', glasg='#6a3a10 #b87420 #f0b840 #fbe68c #fffbe0',
 f_g='#1f0f1c #3d2333 #6a4552 #94707a #b8979a #d3b8b2 #e8d6ca #f6ebdf #fffaf2', f_g2='#1c0c18 #381728 #60283e #8a4256 #ae6670 #cb9092 #e2b9b3 #f2d9d0 #fff2ea', w_g='#1a0a17 #331426 #571f3a #7c3350 #9d4f66 #ba7480 #d3a09f #e8c8c0 #f8e9de',
 f_b='#0c080a #1a1114 #2b1d20 #40302f #58443f #756058 #968074 #b7a595 #d8cbb8', w_b='#0b0507 #190b0e #2c1216 #451c20 #622a2b #82403a #a35e4e #c38768 #e2b88e', iron='#08080b #131318 #212229 #34363e #4c4f58 #6b6f77 #92969a #bfc1be',
 rose='#2a0716 #5a0f2a #951f3c #cc3f50 #ee7a74 #ffc0a8', petrol='#07181e #0d2c34 #164750 #23686c #3c8f88 #74bba8', blood='#12040a #22060e #3a0812 #560d18 #74141c').items()}
RAMPS.update({k:ramp(v) for k,v in dict(
 fur='#0f0b10 #1f181b #362a2a #54423b #776050 #9d836a #c4aa88 #e6d4b2', ink='#07070f #0f101c #1a1c2c #282b40 #3a4058 #535b74 #767f94 #a3abb8', ivory='#17131a #322b33 #57494c #857266 #b09a80 #d6c39e #f0e3c0 #fffaea',
 teal='#07131a #0d2530 #143d49 #1c5a62 #2b7d7c #4aa497 #83cbb2 #cdeed6', feather='#06070d #0e1019 #181c2a #262d42 #37435f #526587 #7f97b2 #b8cad4', bright='#10121c #232839 #3c4558 #5d6a7e #8796a6 #b3c0c6 #dbe4e0 #ffffff').items()})
MN=list(RAMPS); MI={k:i for i,k in enumerate(MN)}
BAY=np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])/16-.47
# --- SDF ---
ln=lambda v:np.sqrt((v*v).sum(-1))
def ell(c,r):
    c=np.array(c,float);r=np.array(r,float)
    def f(p):q=p-c;k0=ln(q/r);k1=ln(q/(r*r))+1e-9;return k0*(k0-1)/k1
    return f
def cap(a,b,ra,rb=None):
    a=np.array(a,float);b=np.array(b,float);rb=ra if rb is None else rb
    def f(p):ba=b-a;h=np.clip(((p-a)@ba)/(ba@ba+1e-12),0,1);return ln(p-a-h[:,None]*ba)-(ra+(rb-ra)*h)
    return f
def box(c,h,r=.0,rot=None):
    c=np.array(c,float);h=np.array(h,float)
    def f(p):
        q=p-c
        if rot is not None:q=q@rot
        q=abs(q)-h+r;return ln(np.maximum(q,0))+np.minimum(q.max(-1),0)-r
    return f
def tor(c,R0,r,sc=(1,1,1)):
    c=np.array(c,float);s=np.array(sc,float)
    def f(p):q=(p-c)/s;return np.hypot(np.hypot(q[:,0],q[:,2])-R0,q[:,1])-r
    return f
def cone(y0,y1,r0,r1,c=(0,0),sq=1.,fold=0,n=9,ph=0,wall=None):
    def f(p):
        x=p[:,0]-c[0];z=(p[:,2]-c[1])/sq;y=p[:,1];h=np.clip((y-y0)/(y1-y0),0,1);r=np.hypot(x,z);a=np.arctan2(x,z)
        R1=r0+(r1-r0)*h+fold*(1-h)*np.sin(a*n+ph);d=r-R1
        if wall:d=abs(d)-wall
        return np.maximum(d*.8,np.maximum(y0-y,y-y1))
    return f
cut=lambda f,g:(lambda p:np.maximum(f(p),-g(p)))
inter=lambda f,g:(lambda p:np.maximum(f(p),g(p)))
def rx(a):c,s=np.cos(a),np.sin(a);return np.array([[1,0,0],[0,c,-s],[0,s,c]])
def ry(a):c,s=np.cos(a),np.sin(a);return np.array([[c,0,s],[0,1,0],[-s,0,c]])
def rz(a):c,s=np.cos(a),np.sin(a);return np.array([[c,-s,0],[s,c,0],[0,0,1]])
def xf(f,rot,t):
    t=np.array(t,float);return lambda p:f((p-t)@rot)
class Buf:
    def __init__(s,w,h,ox,oy):
        s.w,s.h,s.ox,s.oy=w,h,ox,oy; n=(h,w)
        s.z=np.full(n,1e9);s.m=np.full(n,-1);s.n=np.zeros(n+(3,));s.p=np.zeros(n+(3,));s.t=np.zeros(n);s.id=np.zeros(n,int);s.em=np.zeros(n);s.sp=np.zeros(n)
        yy,xx=np.mgrid[0:h,0:w]; sx=xx+.5-ox; sy=yy+.5-oy
        s.O=(sx/S)[...,None]*R-(sy/S)[...,None]*U
    def put(s,mask,z,m,n,p,t,oid,em=0,sp=0):
        k=mask&(z<s.z); s.z[k]=z[k]; s.m[k]=(m[k] if isinstance(m,np.ndarray) else m); s.n[k]=n[k] if n.ndim==3 else n; s.p[k]=p[k]; s.t[k]=t[k]; s.id[k]=oid
        s.em[k]=em[k] if isinstance(em,np.ndarray) else em; s.sp[k]=sp[k] if isinstance(sp,np.ndarray) else sp
    def scr(s,p): p=np.array(p,float);return s.ox+(p@R)*S, s.oy-(p@U)*S
_id=[1]
def draw(B,parts,pos=(0,0,0),yaw=0,rad=1.3,hgt=2.1,scale=1.,split=True):
    """parts: [(sdf, materiale, {tex,em,sp,g})]"""
    pos=np.array(pos,float);cx,cy=B.scr(pos+np.array([0,hgt/2,0]));w=int(rad*S)+4;h=int((hgt/2*C30+rad*.6)*S)+4
    x0,x1=max(0,int(cx)-w),min(B.w,int(cx)+w);y0,y1=max(0,int(cy)-h),min(B.h,int(cy)+h)
    if x0>=x1 or y0>=y1:return
    sl=(slice(y0,y1),slice(x0,x1));O=B.O[sl].reshape(-1,3);rot=ry(yaw)
    to=lambda P:((P-pos)@rot)/scale
    base=((pos+np.array([0,hgt/2,0]))@D);O=O+D*(base-(O@D)-2.6)[:,None];o=to(O);d=(D@rot)
    t=np.zeros(len(o));act=np.arange(len(o))
    def ev(p):
        a=np.stack([f[0](p) for f in parts]);i=a.argmin(0);return a[i,np.arange(len(p))],i
    hit=np.zeros(len(o),bool)
    for _ in range(70):
        dd,_i=ev(o[act]+d*t[act,None]);t[act]+=np.maximum(dd*.8,.0015);done=dd<.004;hit[act[done]]=True;act=act[~done&(t[act]<5.4/scale)]
        if not len(act):break
    k=np.flatnonzero(hit)
    if not len(k):return
    p=o[k]+d*t[k,None];_,i=ev(p);e=.012;n=np.stack([ev(p+np.eye(3)[a]*e)[0]-ev(p-np.eye(3)[a]*e)[0] for a in range(3)],-1);n/=ln(n)[:,None]+1e-9
    sh=(y1-y0,x1-x0)
    def full(v,fill=0):
        a=np.full((sh[0]*sh[1],)+v.shape[1:],fill,dtype=float);a[k]=v;return a.reshape(sh+v.shape[1:])
    tex=np.zeros(len(k));em=np.zeros(len(k));sp=np.zeros(len(k));mat=np.zeros(len(k),int);gid=np.zeros(len(k),int);oid=_id[0];_id[0]+=100
    for j,q in enumerate(parts):
        s=i==j
        if not s.any():continue
        opt=q[2] if len(q)>2 else {}
        m=q[1]; mat[s]=MI[m]; 
        if 'tex' in opt:
            r=opt['tex'](p[s],n[s]); 
            if isinstance(r,tuple):tex[s]=r[0];mm=mat[s];mm[r[1]]=MI[r[2]];mat[s]=mm
            else:tex[s]=r
        em[s]=opt.get('em',0);sp[s]=opt.get('sp',0);gid[s]=oid+opt.get('g',j)
    W=(p*scale)@rot.T+pos;N=n@rot.T
    sub=Buf.__new__(Buf)
    for a in('z','m','n','p','t','id','em','sp'):setattr(sub,a,getattr(B,a)[sl])
    zz=full((W@D),1e9);mk=np.zeros(sh[0]*sh[1],bool);mk[k]=True;mk=mk.reshape(sh)
    kk=mk&(zz<sub.z);sub.z[kk]=zz[kk];sub.m[kk]=full(mat.astype(float))[kk].astype(int);sub.n[kk]=full(N)[kk];sub.p[kk]=full(W)[kk];sub.t[kk]=full(tex)[kk];sub.id[kk]=full(gid.astype(float))[kk].astype(int);sub.em[kk]=full(em)[kk];sub.sp[kk]=full(sp)[kk]
def shade(B,lights,amb=.16,dith=.5,bg='#07050c',sprite=None,shadow=None):
    v=np.full(B.z.shape,amb);warm=np.zeros(B.z.shape);N=B.n;v=v+amb*.5*N[...,1]+(B.id>=20000)*(.05+.17*np.clip(N@np.array([.45,.5,.74]),0,1))
    cool=np.zeros(B.z.shape)
    for (lp,I,rad,*tn) in lights:
        L=np.array(lp)-B.p;dist=ln(L);L=L/(dist[...,None]+1e-6);lam=np.clip((N*L).sum(-1)*.85+.15,0,1);f=I*np.clip(1-dist/rad,0,1)**1.4;c=lam*f;H=L-D;H/=ln(H)[...,None];s=np.clip((N*H).sum(-1),0,1)**18*B.sp*f
        v+=c+s
        if tn:cool+=c
        else:warm+=c
    rim=np.array([-.55,.6,.1]);rim=rim/np.linalg.norm(rim);v+=.20*np.clip((N@rim),0,1)**2     # kald kant
    if shadow is not None:v=v*shadow
    v=np.clip(v+B.t*np.clip(.35+v,.3,1.1),0,.999);v=np.where(B.em>0,B.em,v)
    # mørke konturer mellom deler, lys kant øverst
    z=B.z;ids=B.id;edge=np.zeros(z.shape,bool);out=np.zeros(z.shape,bool);chars=(ids>=100)
    for dy,dx in((0,1),(1,0),(0,-1),(-1,0)):
        nz=np.roll(z,(dy,dx),(0,1));ni=np.roll(ids,(dy,dx),(0,1))
        far=(z-nz>.03);edge|=(ni!=ids)&far&(ni>=100)&chars&(ni//100==ids//100);out|=(ni>=100)&(ni//100!=ids//100)&(z-nz>.05)
    for e in(edge,out):e[0]=e[-1]=False;e[:,0]=e[:,-1]=False
    H,W=z.shape;yy,xx=np.mgrid[0:H,0:W];b=BAY[yy%4,xx%4]
    col=np.tile(hexc(bg),(H,W,1))
    for i,nm in enumerate(MN):
        s=B.m==i
        if not s.any():continue
        r=RAMPS[nm];n=len(r);dd=np.where(chars[s],.0,dith);q=np.floor(v[s]*n+b[s]*dd).astype(int);q=np.where(edge[s],np.minimum(q-2,1),q);q=np.clip(q,0,n-1);col[s]=r[q]
    # varm tone i tre trinn
    w=np.floor(np.clip(warm*2.6+b*.5*(~chars),0,3))/3;w=np.where((B.em>0)|(B.m<0),0,w)[...,None];col=col*(1+w*np.array([.16,.0,-.20]))+w*np.array([10,2,-4])
    w=np.floor(np.clip(cool*2.8+b*.5*(~chars),0,3))/3;w=np.where((B.em>0)|(B.m<0),0,w)[...,None];col=col*(1+w*np.array([-.38,.10,.12]))+w*np.array([-6,10,10])
    k=out&(B.em==0);col[k]=col[k]*.0+hexc('#0b0610')
    return np.clip(col,0,255)
def save(col,path,z=4):
    from PIL import Image
    im=Image.fromarray(col.astype(np.uint8));im=im.resize((im.width*z,im.height*z),0)
    if path:im.save(path)
    return im
