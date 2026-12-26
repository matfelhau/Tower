"""Seks plasser til på figuren (sak 113, senere puljer): skuldre, kappe, hansker, belte, bein og håndledd. Like for alle heltene, i fire sjeldenheter.
Samme utseende som ikonene i gikon5.py. Brukes av gear.py. Delene legges utenpå det helten har fra før. Skuldre og kappe tar i tillegg bort de helten hadde."""
from types import SimpleNamespace as NS
from cast import *
from ranger import hips,place
SLOTS=('shoulder','cape','gloves','belt','legs','wrist')
def points(f):
    """Punktene en cap eller ell er laget av."""
    return [np.asarray(c.cell_contents,float) for c in f.__closure__ if np.ndim(c.cell_contents)==1 and len(c.cell_contents)==3]
M4=[('leather','rust','iron',None),('steel','gold','blue','arc'),('ink','bone','iron','fire'),('gold','bronze','ivory','arc')]
CM=[('rust','leather','fur'),('blue','gold','blue'),('ink','bone','fur'),('red','gold','red')]
def skulder(sh,T,k,r=1.,ut=.025):
    m,t,x,gl=M4[k];P=[]
    for i,s in enumerate((-1,1)):
        v=lambda a,b,c:sh[i]+T@np.array([s*a,b,c],float)
        for j in range(3):
            c=v(ut+.028*j,.055-.055*j,0);rr=(.142-.010*j)*r
            P.append((ell(c,(rr,rr*.70,rr*1.08)),m,dict(sp=.8 if k else .2,g=100+j*2+i,tex=lambda p,n,y=c[1],rr=rr:(np.where(p[:,1]<y-rr*.30,.1,0),p[:,1]<y-rr*.40,t))))
        if k==0:P+=[(ell(v(ut+.10*np.sin(a),.02,.135*np.cos(a)),(.020,)*3),x,dict(g=108,sp=1)) for a in(-.6,.2,1.)]
        if k==1:P+=[(ell(v(ut+.05,.06,.125),(.032,.036,.025)),gl,dict(em=.55,g=108))]
        if k==2:P+=[(cap(v(ut+a,.11,0),v(ut+a*1.7+.03,.27-abs(a-.04)*.9,-.02),.032,.004),'bone',dict(g=108)) for a in(-.04,.04,.11)]
        if k==3:P+=[(cap(v(ut+.05,.11,0),v(ut+.15,.33,-.03),.042,.006),x,dict(g=108,sp=.8)),(ell(v(ut+.05,.05,.13),(.034,.038,.026)),gl,dict(em=.65,g=109))]
    return P
def kappe(J,k,wide=.205,length=1.02,back=-.17,slope=.17,flare=1.,top=1.37):
    m,t,kr=CM[k];top=top-J.crouch
    def f(p):
        y=np.clip((top-p[:,1])/length,0,1);x=p[:,0];z=back-slope*y-J.walk*.23*y*y-.045*np.sin(x*21+J.t+y*3)*y+.35*x*x;tear=.985-(.10*abs(np.sin(x*16+1))+.05*np.sin(x*42) if k in(0,2) else .02*abs(np.sin(x*10)));return np.maximum(np.maximum(abs(p[:,2]-z)*.55-.012,abs(x)-wide*(1+flare*y)),np.maximum(p[:,1]-top,((top-p[:,1])/length-tear)*.6))
    def tx(p,n):
        y=np.clip((top-p[:,1])/length,0,1);x=p[:,0];r=.22*np.sin(x*21+J.t+y*3+1.2);e=(abs(x)>wide*(1+flare*y)-.030)|((y>.90)&(k in(1,3)));h=np.hypot(x,(y-.42)*length)
        if k==1:e|=(h<.105)&(h>.065)
        if k==3:e|=(abs(x)+abs((y-.40)*length)*.7<.085)|((abs(abs(x)-wide*(1+flare*y)*.62)<.014)&(y>.35))
        return r,e,t
    P=[(f,m,dict(g=30,tex=tx))]
    for s in(-1,1):P.append((cap(np.array([s*.165,top+.01,.02]),np.array([s*.06,top+.02,-.135]),.052),kr,dict(g=31,tex=lambda p,n:.24*np.sin(p[:,0]*60+p[:,1]*40+p[:,2]*50)*(k in(0,2)))))
    P.append((cap(np.array([-.05,top+.02,-.14]),np.array([.05,top+.02,-.14]),.052),kr,dict(g=31)));return P
def hanske(arm,k,erme=False):
    """arm: (albue, hånd) for hver side. erme: kappeermet dekker underarmen, så bare hånden og en krage synes."""
    m,t,x,gl=M4[k];P=[]
    for i,(e,h) in enumerate(arm):
        v=h-e;v=v/(np.linalg.norm(v)+1e-9);L=np.linalg.norm(h-e);P.append((ell(h,(.070 if not erme else .060,)*3),m,dict(g=110+i,sp=.6*(k>0),tex=lambda p,n:np.where((p[:,0]*28)%1<.2,-.25,.03))))
        if not erme:P+=[(cap(h-v*.045,h-v*L*.62,.072,.082),m,dict(g=112+i,sp=.8*(k>0))),(lambda p,c=h-v*L*.62,v=v:np.maximum(np.linalg.norm(p-c,axis=1)-.108,abs((p-c)@v)-.020),t,dict(g=114,sp=.9))]
        if gl:P.append((ell(h+np.array([0,.03,.055 if not erme else .045]),(.026,.026,.026)),gl,dict(em=.6,g=116)))
        if k==2:P+=[(cap(h+v*.05+np.array([a,0,0]),h+v*.13+np.array([a*1.3,.0,0]),.018,.004),'bone',dict(g=117)) for a in(-.035,0,.035)]
    return P
BM=[('leather','iron','iron',None),('blue','gold','gold','arc'),('dark','bone','bone','fire'),('gold','bronze','ivory','arc')]
LM=[('leather','rust','iron',None,'rust'),('steel','gold','gold','arc','blue'),('ink','bone','iron','fire','dark'),('gold','bronze','ivory','arc','ivory')]
def belte(up,T,k,y,r,sq):
    """Bred reim med stor spenne foran, så den synes på to til tre piksler."""
    m,t,x,gl=BM[k];c=up(0,y,0);q=lambda p:(p-c)@T;v=lambda a,b,d:c+T@np.array([a,b,d],float);z=r/sq+.018
    P=[(lambda p:np.maximum(abs(np.hypot(q(p)[:,0],q(p)[:,2]*sq)-r)-.026,abs(q(p)[:,1])-.048)*.8,m,dict(g=120,sp=.5,tex=lambda p,n:(np.where((np.arctan2(q(p)[:,0],q(p)[:,2])*5)%1<.16,-.3,.05),abs(q(p)[:,1])>.034,t) if k!=3 else np.where((np.arctan2(q(p)[:,0],q(p)[:,2])*5)%1<.16,-.3,.05)))]
    if k==0:P+=[(lambda p:np.maximum(box((0,0,z),(.066,.062,.022),.008)(q(p)),-box((0,0,z),(.034,.030,.05),0)(q(p))),t,dict(g=121,sp=1)),(ell(v(r*.86,-.075,z*.45),(.058,.070,.050)),'rust',dict(g=122,tex=lambda p,n:np.where(q(p)[:,1]>-.055,.25,0)))]
    if k==1:P+=[(ell(v(0,0,z),(.078,.074,.034)),t,dict(g=121,sp=1)),(ell(v(0,0,z+.026),(.042,.040,.024)),gl,dict(em=.6,g=122))]
    if k==2:P+=[(ell(v(0,.012,z),(.074,.068,.048)),'bone',dict(g=121)),(ell(v(0,-.058,z+.006),(.040,.032,.030)),'bone',dict(g=122,tex=lambda p,n:np.where((q(p)[:,0]*38+.5)%1<.3,-.6,0)))]+[(ell(v(s*.031,.010,z+.042),(.018,.020,.016)),gl,dict(em=.75,g=123)) for s in(-1,1)]
    if k==3:P+=[(cap(v(.05*np.sin(a),.05*np.cos(a),z),v(.125*np.sin(a),.125*np.cos(a),z),.024,.006),x,dict(g=121,sp=.8)) for a in np.arange(8)*np.pi/4]+[(ell(v(0,0,z+.012),(.058,.058,.030)),t,dict(g=122,sp=1)),(ell(v(0,0,z+.034),(.032,.032,.020)),gl,dict(em=.7,g=123))]
    return P
def bein(ledd,k,r=(.107,.086)):
    """ledd: (hofte, kne, fremover) for hver side"""
    m,t,x,gl,st=LM[k];P=[]
    for i,(h,kn,fr) in enumerate(ledd):
        v=kn-h;fr=fr/np.linalg.norm(fr);u=lambda p,h=h,v=v:(p-h)@v/(v@v);s=2*i-1
        P.append((cap(h,kn,*r),m,dict(g=130+i,sp=.6*(k>0),tex=(lambda p,n,u=u:np.where((u(p)*4)%1<.16,-.3,.04)) if k else (lambda p,n:.12*np.sin(p[:,1]*42)))))
        P.append((ell(kn+fr*.040+[0,.012,0],(.082,.090,.074)),t if k else 'iron',dict(g=132+i,sp=.9)))
        if k==0:P.append((ell(h+v*.62+fr*.075,(.052,.056,.034)),t,dict(g=134,tex=lambda p,n:.15)))
        if gl:P.append((ell(kn+fr*.106+[0,.014,0],(.030,.034,.024)),gl,dict(em=.65,g=135)))
        if k==2:P.append((cap(kn+fr*.09+[0,.05,0],kn+fr*.20+np.array([s*.03,.12,0]),.030,.005),'bone',dict(g=136)))
        if k==3:P.append((cap(kn+fr*.09+[0,.06,0],kn+fr*.10+np.array([0,.17,0]),.034,.006),x,dict(g=136)))
    return P
def skjort(k,ph):
    """Tryllemannens kappe dekker beina. Der henger beina som to plater foran på hver side av stripen."""
    m,t,x,gl,st=LM[k];lo,hi=.40,.93;P=[]
    for s in(-1,1):
        def av(p,s=s):   # avstand fra midten av platen, målt rundt kroppen
            y=np.clip((hi-p[:,1])/(hi-lo),0,1);return abs(np.arctan2(p[:,0],p[:,2]*.92)-s*.80)*(.205+.115*y),.105+.045*y
        def f(p,av=av):
            y=p[:,1];d,w=av(p);return np.maximum(cone(.09,1.0,.372,.200,sq=.92,fold=.012,n=9,ph=ph,wall=.022)(p),np.maximum(d-w,np.maximum(lo+.06*np.clip(d/w,0,1.2)-y,y-hi))*.8)
        def tx(p,n,av=av):
            y=p[:,1];d,w=av(p);return np.where((y*9.5)%1<.17,-.35,.05)+.12*(d<.02),(d>w-.026)|(y<lo+.05+.06*d/w),t
        P.append((f,m,dict(g=130+(s>0),sp=.6*(k>0),tex=tx)));c=np.array([s*.205,.62,.225])
        P.append((ell(c,(.058,.064,.034)),t if k else 'iron',dict(g=132+(s>0),sp=.9)))
        if gl:P.append((ell(c+[0,0,.030],(.030,.034,.020)),gl,dict(em=.65,g=135)))
        if k==2:P.append((cap(c+[0,.03,.01],c+np.array([s*.05,.13,.07]),.028,.005),'bone',dict(g=136)))
        if k==3:P.append((cap(c+[0,.05,.0],c+np.array([0,.17,-.01]),.030,.006),x,dict(g=136)))
    return P
def handledd(arm,k,r=(.086,.092),til=.62,fra=.24):
    m,t,x,gl=M4[k];P=[]
    for i,(e,h) in enumerate(arm):
        v=h-e;L=np.linalg.norm(v)+1e-9;v=v/L;a,b=h-v*L*fra,h-v*L*til;s=2*i-1;mid=(a+b)/2;ut=np.array([s*.6,.25,.75]);ut=ut-v*(ut@v);ut/=np.linalg.norm(ut)
        w=lambda p,a=a,b=b:(p-a)@(b-a)/((b-a)@(b-a))
        P.append((lambda p,a=a,b=b,w=w:np.maximum(cap(a,b,*r)(p),np.maximum(-w(p),w(p)-1)*L*(til-fra)),m,dict(g=140+i,sp=.8*(k>0),tex=lambda p,n,w=w:np.where(abs(w(p)-.5)<.10,-.25,.05))))
        for c,rr in((a,r[0]),(b,r[1])):P.append((lambda p,c=c,rr=rr,v=v:np.maximum(np.linalg.norm(p-c,axis=1)-rr-.020,abs((p-c)@v)-.019),t,dict(g=142,sp=.9)))
        if k==0:P+=[(cap(mid+ut*(r[0]+.004)-v*.03,mid+ut*(r[0]+.004)+v*.03,.020),'ivory',dict(g=143))]
        if gl:P.append((ell(mid+ut*(r[0]+.006),(.034,)*3),gl,dict(em=.65,g=144)))
        if k==2:P+=[(cap(mid+ut*r[0]*.3+np.array([s*.07,0,-.02])+v*j*.06,mid+np.array([s*.20,.05,-.03])+v*j*.07,.026,.004),'bone',dict(g=145)) for j in(-1,1)]
        if k==3:P.append((cap(b+ut*r[1]*.7,b+ut*r[1]*.9-v*.15+np.array([s*.05,.03,0]),.030,.005),x,dict(g=145)))
    return P
def arms(P,fore,hand):
    F=[points(p[0])[:2] for p in P if p[2].get('g') in fore];H=[points(p[0])[0] for p in P if p[2].get('g') in hand];return list(zip([f[0] for f in F],H))
def warrior(s,k,P,L):
    T=L['T'];J=NS(t=L['t'],walk=L['walk'],crouch=L['crouch'])
    if s=='shoulder':return skulder((L['shR'],L['shL']),T,k)
    if s=='cape':return kappe(J,k)
    if s=='gloves':return hanske(arms(P,(62,64),(68,70)),k)
    if s=='belt':return belte(L['up'],T,k,.875,.205,1.22)
    if s=='wrist':return handledd(arms(P,(62,64),(68,70)),k)
    R=bein([(*points(p[0])[:2],np.array([0,0,1.])) for p in P if p[2].get('g') in(0,2)],k);c=L['crouch'];_,t,_,_,st=LM[k]
    f=cone(.60-c,.86-c,.262,.198,sq=.82,fold=.012,n=8,ph=L['s']*L['walk'])
    return R+[(lambda p:np.maximum(f(p),-box((0,.6,.25),(.105,.5,.16))(p)),st,dict(g=137,tex=lambda p,n:(.1*np.sin(p[:,0]*40),p[:,1]<.63-c,t)))]
def wizard(s,k,P,L):
    up=L['up'];arm=arms(P,(59,61),(62,64)) if s in('gloves','wrist') else None
    if s=='shoulder':return skulder((up(-.21,1.30,0),up(.21,1.30,0)),np.eye(3),k,.92)
    if s=='cape':return kappe(NS(t=L['t'],walk=L['walk']*.6,crouch=0),k,back=-.19,slope=.24,length=1.10,wide=.21,flare=.75,top=1.41)
    if s=='gloves':return hanske(arm,k,True)
    if s=='belt':return belte(up,np.eye(3),k,.93,.212,1.12)
    if s=='wrist':return handledd(arm,k,(.112,.098),.66,.22)
    return skjort(k,L['s']*L['walk']*1.3)
def hunter(s,k,q,W,B):
    arm=[(q['el'+n],q['ha'+n]) for n in 'RL']
    if s=='shoulder':return skulder(W.sh,q['T'],k,.95)
    if s=='cape':return place(kappe(NS(t=B.t,walk=B.walk,crouch=0.),k,back=-.16,length=.86,flare=.8,wide=.2,top=1.39),q)
    if s=='gloves':return hanske(arm,k)
    if s=='belt':return place(belte(lambda a,b,c:np.array([a,b,c],float),np.eye(3),k,.915,.200,1.16),q,hips(q))
    if s=='wrist':return handledd(arm,k,(.074,.082))
    return bein([(q['hi'+n],q['kn'+n],q['toe'+n]) for n in 'RL'],k,(.100,.082))
