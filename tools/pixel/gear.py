"""Gear som synes på figuren (sak 113): våpen, hode, bryst og føtter i fire sjeldenheter til Warrior, Wizard og Hunter. De seks andre plassene er i gear_more.py.
Hver plass tegnes for seg med dybde, i alle bevegelser og åtte retninger. Spillet legger lagene sammen når helten bytter gear (Core/Look.cpp).
Figurene i chars.py, cast.py, ranger.py, rest.py og evne_pose.py er ikke endret. common er klærne og våpnene heltene har fra før.
Kjør: python3 tools/pixel/gear.py (rundt en halvtime), eller med «warrior», «wizard», «hunter» eller «portrett» (det store bildet i Character) for bare den delen. Skriver unreal/Content/Tower/gear.bin. Formatet står i tools/pixel/GEAR.md."""
import os,struct,sys,time,zlib;from multiprocessing import Pool
import export,evne_pose,ranger as rg
from cast import *
from ranger import NIGHTWOOD,armsP,belt,bowP,cape,cuir,dim,frame,hips,hoodF,leaves,pauldron,place,quivP,tassets
import hunter_pose as hp
import gear_more as more
GRADES=('common','rare','epic','legend');SLOTS=('weapon','helm','chest','boots');OWN=('own_shoulder','own_cape');MORE=more.SLOTS;HEROES=('warrior','wizard','hunter')
SEL=[None]   # None: hele figuren som før. 'body': alt som ikke er gear. (plass, 0 til 3): bare den plassen. own_shoulder og own_cape hører til brystplaten, og byttes ut av egne skuldre og kappe
V=lambda *v:np.array(v,float)
def joints(f,*a,**k):
    """Kaller figuren og gir også tilbake leddene den regnet ut (de lokale variablene)."""
    L={}
    def spy(fr,ev,arg):
        if ev=='return' and fr.f_code is f.__code__:L.update(fr.f_locals)
    old=sys.getprofile();sys.setprofile(spy)
    try:P=f(*a,**k)
    finally:sys.setprofile(old)
    return P,L
def points(f):
    """Punktene en cap eller ell er laget av."""
    return [np.asarray(c.cell_contents,float) for c in f.__closure__ if np.ndim(c.cell_contents)==1 and len(c.cell_contents)==3]
# ================================================ Warrior
WARRIOR=dict(helm=(40,41,42,43),chest=(20,21)+tuple(range(72,78)),weapon=(50,51,52,53,95,96),boots=(3,5,6,8,9,11))
def ramme(h,dr,up):
    dr=np.array(dr,float);dr/=np.linalg.norm(dr);up=np.array(up,float);up-=dr*(up@dr);up/=np.linalg.norm(up);sd=np.cross(dr,up);M=np.stack([sd,dr,up],1);return M,(lambda a,b,c:h+sd*a+dr*b+up*c)
rough=lambda p:np.where((np.sin(p[:,0]*61+p[:,2]*47)*np.sin(p[:,1]*71))>.86,-.2,0)
def oyne(L,z=.112,em=.75,mat='eye'):return [(ell(L['hc']+L['HY']@np.array([x,.012,z]),(.024,.017,.022)),mat,dict(em=em,g=42)) for x in(-.048,.048)]
def grep_(e,M,h,a,b,mat='leather',g=52):return (cap(e(0,a,0),e(0,b,0),.024),mat,dict(g=g,tex=lambda p,n:np.where(((p-h)@M)[:,1]%.05<.02,-.2,.1)))
def own(P,s):return [(f,m,dict(o,own=s)) for f,m,o in P]
def skuldre(L,mat,r=1.,tex=None,rim=None,spike=False,plates=2):
    P=[]
    for sd,sh in((-1,L['shR']),(1,L['shL'])):
        c=sh+np.array([sd*.025,.045,0])
        for j in range(plates):
            y=c[1]-.055*j;rr=(.125-.008*j)*r
            P.append((ell(np.array([c[0]+sd*.02*j,y,c[2]]),(rr,rr*.66,rr*1.08)),mat,dict(sp=.6,g=72+j*2+(sd>0),tex=lambda p,n,y=y:((tex(p) if tex else 0)+np.where(p[:,1]<y-.045,.2,0),(p[:,1]<y-.040)&(rim is not None),rim or 'gold'))))
        if spike:P+=[(cap(c+np.array([sd*(.03+.05*k),.05-.02*k,.0]),c+np.array([sd*(.10+.10*k),.20-.06*k,-.01]),.028,.004),'bone',dict(g=76+(sd>0))) for k in(0,1)]
    return own(P,'own_shoulder')
# ------------------------------------------------ The Gravewarden: jernhatt, brynje og øks
def grav(L):
    hc,HY,up,crouch,hR,dr,nr=(L[k] for k in('hc','HY','up','crouch','hR','dr','nr'));q=lambda p:(p-hc)@HY;mail=lambda p,n:np.where((np.floor(p[:,1]*42)+np.floor(np.arctan2(p[:,0]-hc[0],p[:,2]-hc[2])*10))%2==0,-.2,.05)
    def hat(p):
        v=q(p)@rx(-.16)-[0,.035,-.01];r=np.hypot(v[:,0],v[:,2]);sk=np.maximum(ell((0,.055,0),(.138,.125,.15))(v),.055-v[:,1]);br=np.maximum(abs(v[:,1]-.055+.9*np.clip(r-.13,0,1)**1.3)-.014,r-.205)*.7;return np.minimum(sk,br)
    helm=[(hat,'iron',dict(sp=.9,g=40,tex=lambda p,n:.14+rough(p)+np.where(abs(q(p)[:,0])<.013,.25,0)+np.where(np.hypot(q(p)[:,0],q(p)[:,2])>.185,.2,0))),(lambda p:np.maximum(ell((0,-.05,-.005),(.125,.175,.135))(q(p)),-ell((0,-.005,.13),(.088,.085,.09))(q(p))),'steel',dict(g=43,tex=mail)),(ell(hc,(.10,.12,.10)),'dark',dict(g=41))]+oyne(L,.098)
    stud=lambda p,n:(np.where((p[:,1]*15)%1<.10,-.3,.02)+rough(p),(np.hypot(((p[:,0]*15)%1-.5),((p[:,1]*15)%1-.55))<.22)&(p[:,2]>-.1),'bronze')
    chest=[(ell(up(0,1.16,0),(.232,.22,.172)),'leather',dict(g=20,sp=.2,tex=stud)),(ell(up(0,.97,0),(.187,.15,.142)),'leather',dict(g=21,tex=stud)),
        (inter(cap(up(-.22,1.36,.0),up(.20,.95,.0),.034),lambda p:-1e3+0*p[:,0]),'leather',dict(g=20))][:2]+[(lambda p:np.maximum(abs((p-up(0,1.16,0))@np.array([.72,.69,0]))-.030,ell(up(0,1.14,0),(.248,.25,.188))(p)),'wood',dict(g=72,tex=lambda p,n:np.where(abs((p-up(0,1.16,0))@np.array([.72,.69,0]))>.021,.25,-.05)))]+skuldre(L,'iron',.98,lambda p:.12+rough(p))
    M,e=ramme(hR,dr,nr);k=lambda p:(p-hR)@M
    def ax(p):
        v=k(p);x=v[:,0];y=v[:,1]-.70;r=np.hypot(x-.02,y);bl=np.maximum(np.maximum(np.hypot(x+.06,y)-.27,-x+.015),abs(y)-(.055+.75*np.clip(x,0,1)));return np.maximum(bl,abs(v[:,2])-.030*np.clip(1.15-x*4.2,.12,1))*.6
    wep=[(cap(e(0,-.22,0),e(0,.86,0),.022),'wood',dict(g=50,tex=lambda p,n:.15*np.sin(k(p)[:,1]*50))),(ax,'steel',dict(sp=1,g=51,tex=lambda p,n:np.where(np.hypot(k(p)[:,0]+.06,k(p)[:,1]-.70)>.235,.35,-.12)+rough(p))),(cap(e(-.03,.70,0),e(-.13,.70,0),.036,.012),'steel',dict(g=51,sp=.7)),(cap(e(0,.62,0),e(0,.79,0),.034),'iron',dict(g=52,tex=lambda p,n:.2+0*p[:,0])),grep_(e,M,hR,-.10,.08)]
    return dict(helm=helm,chest=chest,weapon=wep)
# ------------------------------------------------ The Emberforged: hornhjelm, sprukket jern med glør, tungt sverd
def glo(L):
    hc,HY,up,crouch,hR,dr,nr=(L[k] for k in('hc','HY','up','crouch','hR','dr','nr'));q=lambda p:(p-hc)@HY
    def hel(p):
        v=q(p);h=np.minimum(ell((0,.01,0),(.130,.150,.148))(v),cone(-.19,.02,.105,.130,sq=1.12)(v));sl=np.minimum.reduce([box((s*.052,.010-0*s,.13),(.040,.017,.09))(v) for s in(-1,1)]+[box((s*.038,-.105,.13),(.007,.045,.09))(v) for s in(-1,0,1)]);return np.maximum(h,-sl)
    helm=[(hel,'iron',dict(sp=1,g=40,tex=lambda p,n:-.13+rough(p)+np.where(abs(q(p)[:,0])<.014,.35,0)+np.where(abs(q(p)[:,1]-.052)<.012,.3,0))),(ell(hc,(.108,.13,.118)),'fire',dict(em=.45,g=41))]
    for s in(-1,1):
        pt=[hc+HY@np.array(v) for v in((s*.105,.07,.0),(s*.19,.10,.01),(s*.245,.17,.03),(s*.255,.26,.06),(s*.225,.33,.09))];helm+=curve(pt,lambda u:.042*(1-u)+.010,'bone',43,tex=lambda p,n:.12*np.sin(p[:,1]*90)-.1);helm.append((tor(hc+HY@np.array([s*.115,.075,.0]),.030,.018),'gold',dict(g=42)))
    crack=lambda p:np.abs(np.sin(p[:,0]*17+2.2*np.sin(p[:,1]*13+1))*.5+np.sin(p[:,1]*15+1.7*np.sin(p[:,0]*19))*.5)<.055
    ct=lambda p,n:(-.10+rough(p)+np.where(abs(p[:,0])<.012,.2,0),crack(p)&(p[:,2]>.02),'fire')
    chest=[(ell(up(0,1.17,0),(.242,.222,.182)),'iron',dict(sp=.8,g=20,tex=ct)),(ell(up(0,.97,0),(.188,.15,.143)),'iron',dict(g=21,tex=lambda p,n:-.12+np.where(p[:,1]%.06<.018,-.3,0))),(ell(up(0,1.20,.172),(.040,.040,.025)),'fire',dict(em=.7,g=72))]+skuldre(L,'iron',1.12,lambda p:-.13+rough(p),'gold',True)
    M,e=ramme(hR,dr,nr);k=lambda p:(p-hR)@M;Ln=1.12
    def bl(p):
        v=k(p);y=v[:,1];w=(.080+.020*np.sin(y*14))*np.clip((Ln-y)/.20,0,1);return np.maximum(np.maximum(abs(v[:,0])+abs(v[:,2])*1.8-w,.1-y),y-Ln)*.55
    bt=lambda p,n:(np.where(k(p)[:,0]>0,.10,-.10)+rough(p),(abs(k(p)[:,0]+.012*np.sin(k(p)[:,1]*30))<.017)&(k(p)[:,1]<.95),'fire')
    wep=[(bl,'iron',dict(sp=1,g=50,tex=bt)),(cap(e(-.15,.13,0),e(0,.08,0),.022,.034),'gold',dict(sp=.6,g=51)),(cap(e(.15,.13,0),e(0,.08,0),.022,.034),'gold',dict(sp=.6,g=51)),grep_(e,M,hR,-.17,.08),(ell(e(0,-.20,0),(.046,)*3),'fire',dict(em=.6,g=53))]
    return dict(helm=helm,chest=chest,weapon=wep)
# ------------------------------------------------ The Bell Knight: hjelm som en klokke, bronse, klokkehammer
def klokke(L):
    hc,HY,up,crouch,hR,dr,nr=(L[k] for k in('hc','HY','up','crouch','hR','dr','nr'));q=lambda p:(p-hc)@HY
    def bell(v,s=1.):
        y=v[:,1]/s;r=np.hypot(v[:,0],v[:,2])/s;h=np.clip(y/.36,0,1);R1=.198-.066*h**.45-.085*h**5;return np.maximum(np.maximum(r-R1,-y),y-.36)*.6*s
    band=lambda v,s=1.:np.where(v[:,1]/s<.045,.25,0)-np.where(abs(v[:,1]/s-.075)<.009,.4,0)+np.where(abs(v[:,1]/s-.24)<.013,.28,0)-np.where(abs(v[:,1]/s-.215)<.008,.35,0)
    o=np.array([0,-.175,.0])
    def hel(p):v=q(p)-o;return np.maximum(bell(v),-np.minimum(box((0,.185,.16),(.086,.015,.11))(v),box((0,.10,.16),(.012,.075,.13))(v)))
    helm=[(hel,'bronze',dict(sp=1,g=40,tex=lambda p,n:band(q(p)-o)+rough(p)-.05)),(ell(hc,(.105,.13,.115)),'dark',dict(g=41)),(lambda p:(np.hypot(np.hypot(q(p)[:,0],q(p)[:,1]-.215)-.040,q(p)[:,2])-.015),'gold',dict(g=43,sp=.8))]+oyne(L,.118,.8,'arc')
    ct=lambda p,n:(-.05+np.where(abs(p[:,1]+crouch-1.03)<.012,-.35,0)+np.where(abs(p[:,1]+crouch-1.055)<.012,.28,0)+np.where(abs(p[:,1]+crouch-1.29)<.012,-.3,0)+rough(p),(abs(np.hypot(p[:,0],(p[:,1]+crouch-1.17))-.068)<.012)&(p[:,2]>.05),'gold')
    chest=[(ell(up(0,1.17,0),(.245,.222,.185)),'bronze',dict(sp=.9,g=20,tex=ct)),(ell(up(0,.97,0),(.188,.15,.143)),'bronze',dict(g=21,tex=lambda p,n:-.12+np.where(p[:,1]%.07<.018,-.3,0))),(cap(up(0,1.165,.18),up(0,1.215,.185),.020),'arc',dict(em=.6,g=72))]+skuldre(L,'bronze',1.10,lambda p:-.05+rough(p),'gold',False,3)
    M,e=ramme(hR,dr,nr);k=lambda p:(p-hR)@M;c=np.array([0,.60,0])
    def flip(p):v=k(p)-c;return np.stack([v[:,0],v[:,1],v[:,2]],1)
    wep=[(cap(e(0,-.24,0),e(0,.64,0),.022),'wood',dict(g=50,tex=lambda p,n:.15*np.sin(k(p)[:,1]*50))),(lambda p:bell(flip(p),.86),'bronze',dict(sp=1,g=51,tex=lambda p,n:band(flip(p),.86)+rough(p))),(cap(e(0,.90,0),e(0,1.0,0),.030,.012),'gold',dict(g=53,sp=.8)),(cap(e(0,.52,0),e(0,.60,0),.034),'gold',dict(g=52)),grep_(e,M,hR,-.12,.08),(ell(e(0,-.26,0),(.036,)*3),'bronze',dict(g=53))]
    return dict(helm=helm,chest=chest,weapon=wep)
sprekk=lambda p,n:(lambda g:(np.where(g,.3,.14),g,'fire'))(abs(np.sin(p[:,1]*23+2*np.sin(p[:,2]*18+p[:,0]*7)))<.24)
def boots_warrior(P,k):
    m,t=[None,('iron','leather'),('dark','bone'),('gold','bronze')][k];out=[]
    for f,mm,q in P:
        g=q.get('g')
        if g in(3,5):
            kn,an=points(f)[:2];s=g-4;v=an-kn;q2=dict(q,sp=.9);q2['tex']=sprekk if k==2 else (lambda p,n:np.where(abs(p[:,1]-.17)<.012,-.3,.05));out.append((cap(kn+v*.12,an,.090,.074),m,q2))
            out.append((cap(kn+v*.13,kn+v*.22,.104,.100),t,dict(g=80+g,sp=.8,tex=(lambda p,n:.15*np.sin(p[:,0]*60)))))
            if k==2:out+=[(cap(kn+v*.55+V(0,0,-.06),kn+v*.42+V(s*.03,0,-.21),.034,.006),'bone',dict(g=84)),(cap(kn+v*.55+V(s*.06,0,0),kn+v*.40+V(s*.19,0,-.02),.034,.006),'bone',dict(g=84))]
            if k==3:out+=[(ell(kn+v*.42+V(0,0,.085),(.030,.050,.025)),'arc',dict(em=.6,g=84))]
        elif g in(6,8):out.append((f,m if k!=2 else 'dark',dict(q,sp=1)))
        elif g in(9,11):
            c=points(f)[0];out.append((ell(c+V(0,.005,.01),(.086,.072,.170)),m,dict(q,sp=.8,tex=sprekk if k==2 else q['tex'])))
            if k==2:out.append((cap(c+V(0,.02,.13),c+V(0,.09,.29),.036,.005),'bone',dict(g=84)))
            if k==3:out.append((ell(c+V(0,.02,.17),(.045,.045,.045)),t,dict(g=85,sp=1)))
            if k==1:out.append((lambda p,c=c:np.maximum(ell(c+V(0,.005,.01),(.093,.079,.177))(p),abs(p[:,2]-c[2]-.03)-.022),t,dict(g=85)))
        else:out.append((f,mm,q))
    return out
# ================================================ Wizard
WIZARD=dict(helm=(45,46),chest=(20,21,22,26,27,59,61),weapon=(50,51,53),boots=(0,2))
def farge(P,g,sw,tone=0.,uten=()):
    """Samme deler i nytt stoff. Mønsteret i stoffet beholdes."""
    out=[]
    for f,m,o in P:
        if o.get('g') not in g or o['g'] in uten:continue
        o=dict(o);T=o.get('tex')
        def tx(p,n,T=T):
            r=T(p,n) if T else 0*p[:,0]
            return (r[0]+tone,r[1],sw.get(r[2],r[2])) if isinstance(r,tuple) else r+tone
        o['tex']=tx;out.append((f,sw.get(m,m),o))
    return out
def hatt(L,mat,trim,pts,rr,br=.265,tone=0.,wave=.02,low=0.):
    ho,HT=L['ho'],L['HT'];k=lambda p:(p-ho)@HT;P=[]
    def brim(p):v=k(p);r=np.hypot(v[:,0],v[:,2]);return np.maximum(abs(v[:,1]+(.20+low)*r*r-wave*np.sin(np.arctan2(v[:,0],v[:,2])*3))-.013,r-br)*.8
    P.append((brim,mat,dict(g=45,tex=lambda p,n:(tone+np.where(np.hypot(k(p)[:,0],k(p)[:,2])>br-.02,.15,-.03),np.hypot(k(p)[:,0],k(p)[:,2])>br-.015,trim))))
    q=[ho+HT@np.array(v,float) for v in pts]
    for i in range(len(q)-1):P.append((cap(q[i],q[i+1],rr[i],rr[i+1]),mat,dict(g=46,tex=lambda p,n:(tone+.13*np.sin(p[:,1]*50),(k(p)[:,1]<.052)&(k(p)[:,1]>.0),trim))))
    return P,(lambda *v:ho+HT@np.array(v,float))
def stav(L):
    hR,dr,sd,a=L['hR'],L['dr'],np.cross(L['dr'],[0,0,1.]),L['a'];sd/=np.linalg.norm(sd)+1e-9;nn=np.cross(sd,dr);top=hR+dr*.62
    return hR,dr,sd,nn,a,top,[hR-dr*(.92-.45*a),hR-dr*.45*(1-.4*a)+sd*.015,hR,hR+dr*.35-sd*.015,top]
def lys(c,h=.09,r=.022):return [(cap(c,c+np.array([0,h,0]),r,r*.9),'ivory',dict(g=47)),(ell(c+np.array([0,h+.035,0]),(.017,.034,.017)),'fire',dict(em=.85,g=48))]
def candle(L,P):
    h,at_=hatt(L,'ivory','rust',[(0,0,0),(0,.10,-.005),(0,.19,-.02),(.005,.27,-.05),(.01,.34,-.09)],[.135,.115,.088,.058,.016],tone=-.20,wave=.012)
    for x,z,g_ in((-.17,.09,.10),(.18,.06,.07),(-.09,.19,.06),(.15,-.13,.09)):h+=lys(at_(x,-.005,z),g_,.024)
    c=farge(P,WIZARD['chest'],dict(blue='ivory',purple='rust',gold='rust',arc='fire'),-.22);up=L['up']
    hR,dr,sd,nn,a,top,st=stav(L);w=curve(st+[top+dr*.10],.022,'wood',50,tex=lambda p,n:.18*np.sin(p[:,1]*60));hk=[top+dr*.10,top+dr*.17+sd*.06,top+dr*.15+sd*.14,top+dr*.08+sd*.155];w+=curve(hk,.016,'iron',51);d=np.array([0,-1.,0]);q=hk[-1]+d*.12
    w+=[(cap(q+[0,.075,0],q+[0,.11,0],.055,.015),'bronze',dict(g=51,sp=.8)),(cap(q-[0,.07,0],q-[0,.085,0],.052),'bronze',dict(g=51,sp=.8)),(ell(q,(.046,.065,.046)),'fire',dict(em=.72+.2*a,g=53))]+[(cap(q+np.array([np.cos(t)*.05,.07,np.sin(t)*.05]),q+np.array([np.cos(t)*.05,-.07,np.sin(t)*.05]),.008),'bronze',dict(g=51)) for t in(.4,2,3.5,5.1)]
    return dict(helm=h,chest=c,weapon=w)
def drowned(L,P):
    h,at_=hatt(L,'petrol','bronze',[(0,0,0),(0,.10,-.005),(0,.19,-.02),(-.01,.27,-.05),(-.03,.33,-.10),(-.05,.34,-.17),(-.06,.30,-.22)],[.135,.115,.092,.07,.05,.033,.018],br=.30,tone=.05,wave=.035,low=.10)
    for s in(-1,1):h+=curve([at_(s*.10,.05,.06),at_(s*.17,.13,.05),at_(s*.20,.23,.06)],lambda u:.022-.012*u,'rose',47)+curve([at_(s*.17,.13,.05),at_(s*.245,.17,.05)],lambda u:.016-.006*u,'rose',47)+curve([at_(s*.185,.18,.05),at_(s*.14,.25,.08)],lambda u:.013-.005*u,'rose',47)
    c=farge(P,WIZARD['chest'],dict(blue='petrol',purple='drown',gold='bronze',arc='soul'),.05)
    hR,dr,sd,nn,a,top,st=stav(L);w=curve(st,.022,'drown',50,tex=lambda p,n:-.15+.18*np.sin(p[:,1]*60));
    for x in(-1,0,1):w+=curve([top,top+sd*x*.10+dr*.04,top+sd*x*.105+dr*(.20 if x else .24)],lambda u:.022,'bronze',51)+[(cap(top+sd*x*.105+dr*(.18 if x else .22),top+sd*x*.105+dr*(.30 if x else .36),.034,.004),'bronze',dict(sp=1,g=51))]
    w.append((ell(top+dr*.02+nn*.0,(.052,)*3),'soul',dict(em=.6+.3*a,g=53)));return dict(helm=h,chest=c,weapon=w)
def star(L,P):
    h,at_=hatt(L,'purple','gold',[(0,0,0),(0,.12,0),(0,.24,-.01),(0,.35,-.03),(0,.44,-.05)],[.135,.110,.078,.045,.012],br=.235,wave=.0)
    o=at_(0,.20,-.01);M=L['HT']@rx(-1.15);h+=[(lambda p:(np.hypot(np.hypot(((p-o)@M)[:,0],((p-o)@M)[:,1])-.205,((p-o)@M)[:,2])-.013),'gold',dict(g=47,sp=1,em=.2)),(ell(at_(0,.46,-.055),(.036,)*3),'arc',dict(em=.8,g=48))]+[(ell(o+M@np.array([np.cos(t)*.205,np.sin(t)*.205,0]),(.028,)*3),'arc',dict(em=.7,g=48)) for t in(.6,2.7,4.7)]
    c=farge(P,WIZARD['chest'],dict(blue='purple',purple='ink',gold='gold'));up=L['up'];sp=np.random.default_rng(5)
    hR,dr,sd,nn,a,top,st=stav(L);w=curve(st,.022,'ink',50,sp=.6);cc=top+dr*.13
    for ax,bx in((sd,dr),(nn*.8+sd*.6,dr),(sd,nn*.9+dr*.45)):
        ax=ax/np.linalg.norm(ax);bx=bx-ax*(bx@ax);bx/=np.linalg.norm(bx);nz=np.cross(ax,bx);w.append(((lambda p,ax=ax,bx=bx,nz=nz:np.hypot(np.hypot((p-cc)@ax,(p-cc)@bx)-.115,(p-cc)@nz)-.0125),'gold',dict(g=51,sp=1)))
    w.append((ell(cc,(.052,)*3),'arc',dict(em=.65+.3*a,g=53)));return dict(helm=h,chest=c,weapon=w)
def boots_wizard(P,k):
    m,t=[None,('leather','ivory'),('moss','gold'),('purple','gold')][k];out=[]
    for f,mm,q in P:
        g=q.get('g')
        if g in(0,2) and mm=='leather':
            c=points(f)[0];a,b,d,e=c+V(0,-.005,.05),c+V(0,.0,.17),c+V(0,.05,.245),c+V(0,.125,.235)
            out+=[(ell(c+V(0,.005,.01),(.080,.066,.14)),m,dict(q)),(cap(a,b,.066,.050),m,dict(q)),(cap(b,d,.050,.034),m,dict(q)),(cap(d,e,.034,.018),m,dict(q)),(ell(e,(.034,.034,.034)),t,dict(g=80+g,sp=1)),(lambda p,c=c:np.maximum(ell(c+V(0,.005,.02),(.088,.074,.16))(p),abs(p[:,2]-c[2]-.09)-.020),t,dict(g=81,sp=.6))]
            if k==1:out+=[(cap(c+V(0,.05,.10),c+V(0,.12,.10),.022,.020),'ivory',dict(g=84)),(ell(c+V(0,.155,.10),(.018,.036,.018)),'fire',dict(em=.85,g=85))]
            if k==2:out+=[(ell(c+V(0,.065,.10),(.034,.030,.034)),'soul',dict(em=.7,g=84)),(cap(c+V((g-1)*.06,.03,.05),c+V((g-1)*.16,.11,.05),.022,.010),'red',dict(g=85))]
            if k==3:out+=[(ell(c+V(0,.065,.10),(.036,.034,.036)),'arc',dict(em=.75,g=84))]
        else:out.append((f,mm,q))
    return out

def select(P,L,groups,sets,boots,extra,red=()):
    """red: gruppene til kappen helten har på kroppen fra før"""
    q=SEL[0]
    if q is None:return P
    if q=='body':gone=sum(groups.values(),());return [p for p in P if p[2].get('g') not in gone+red]
    s,k=q
    if s in MORE:return extra(s,k,P,L)
    if s=='own_cape':return [p for p in P if p[2].get('g') in red] if k==0 else []
    if s=='own_shoulder' or s=='chest':
        R=sets[k](L,P)['chest'] if k else [(f,m,dict(o,own='own_shoulder') if 72<=o['g']<80 else o) for f,m,o in P if o.get('g') in groups['chest']]
        return [p for p in R if (p[2].get('own')=='own_shoulder')==(s=='own_shoulder')]
    own=[p for p in P if p[2].get('g') in groups[s]]
    if not k:return own
    return boots(own,k) if s=='boots' else sets[k](L,P)[s]
def warrior_sel(f):
    def h(*a,**kw):
        P,L=joints(f,*a,**kw)
        if not L.get('out',True):L=dict(L,hR=L['hs'],dr=L['ds'],nr=(1,0,0)) # våpenet henger ved hoften i The Hearth
        return select(P,L,WARRIOR,(None,)+tuple((lambda S:lambda L,P:S(L))(S) for S in(grav,glo,klokke)),boots_warrior,more.warrior,(30,31))
    return h
def wizard_sel(f):
    def h(*a,**kw):P,L=joints(f,*a,**kw);return select(P,L,WIZARD,(None,candle,drowned,star),boots_wizard,more.wizard)
    return h
# ================================================ Hunter
def gevir(W,P,mat='bone'):
    for s in(-1,1):
        a=[W.hp(s*.09,.13,.02),W.hp(s*.17,.22,.02),W.hp(s*.22,.33,.0),W.hp(s*.20,.44,.03)];P+=curve(a,lambda u:.024-.014*u,mat,47)+curve([a[1],W.hp(s*.25,.24,.09)],lambda u:.015-.007*u,mat,47)+curve([a[2],W.hp(s*.31,.38,.05)],lambda u:.013-.006*u,mat,47)
HS=dict(
 wolf=dict(helm=dict(hood='fur',ex='orer'),chest=dict(body='leather',trim='iron',skirt='fur',neck='',paL=(1.05,'fur',2),paR=(1.05,'fur',2),cape='leather'),weapon=dict(bow='bone',fl=('fur','ivory'))),
 thorn=dict(helm=dict(hood='moss',ex='gevir'),chest=dict(body='moss',trim='bronze',skirt='rust',paL=(1.10,'wood',4),paR=(1.0,'wood',3),cape='moss'),weapon=dict(bow='moss',glow='slime',fl=('green','hair'))),
 grave=dict(helm=dict(hood='ink',ex='maske'),chest=dict(body='iron',trim='steel',skirt='ink',neck='cowl',paL=(1.15,'steel',4),paR=(1.0,'steel',3),cape='ink',strap='leather'),weapon=dict(bow='iron',glow='arc',qm='iron',fl=('feather','hair'))))
def boots_hunter(P,q,k):
    m,kr=[None,('leather','fur'),('moss','rust'),('ink','iron')][k]
    for j in range(len(P)):
        f,mm,o=P[j]
        if o['g'] in(4,5,7,8):P[j]=(f,m,o)
    for i,n in enumerate('RL'):
        kn,an,ft,to=(q[x+n] for x in('kn','an','ft','toe'));v=an-kn;fr=to/np.linalg.norm(to)
        P+=[(cap(kn+v*.10,an,.082,.064),m,dict(g=4+i,sp=.3,tex=lambda p,n,kn=kn,v=v:(lambda h:np.where((h*6)%1<.25,-.22,.05))((p-kn)@v/(v@v)))),(cap(kn+v*.08,kn+v*.20,*( (.112,.104) if k==1 else (.098,.094))),kr,dict(g=80+i,sp=.7*(k==3),tex=lambda p,n:.22*np.sin(p[:,0]*70+p[:,1]*50+p[:,2]*60)*(k<3)))]
        for u in(.55,.85):P.append((lambda p,c=kn+v*u,w=v/np.linalg.norm(v):np.maximum(ln(p-c)-.088,abs((p-c)@w)-.020),['','iron','leather','steel'][k],dict(g=82,sp=1)))
        if k==1:P+=[(cap(ft+to*.11+V(x,.0,0),ft+to*.19+V(x*1.5,-.02,0),.022,.005),'ivory',dict(g=84)) for x in(-.035,.0,.035)]
        if k==2:P+=[(ell(kn+v*.38+fr*.075,(.034,.036,.034)),'slime',dict(em=.7,g=84))]
        if k==3:P+=[(lambda p,kn=kn,v=v,fr=fr:np.maximum(cap(kn+v*.24,kn+v*.95,.096,.078)(p),.02-(p-kn)@fr),'steel',dict(g=84,sp=1,tex=lambda p,n:np.where((p[:,1]*12)%1<.2,-.35,.03))),(ell(kn+v*.42+fr*.095,(.028,.036,.028)),'arc',dict(em=.75,g=85))]

LOOK=(None,'wolf','thorn','grave')
def extra(W,ex):
    P=[];hp_,q=W.hp,W.q
    if ex=='gevir':gevir(W,P)
    if ex=='orer':
        for s in(-1,1):P+=[(cap(hp_(s*.085,.13,-.02),hp_(s*.125,.235,-.03),.045,.008),'fur',dict(g=47,tex=lambda p,n:.1+.1*np.sin(p[:,1]*60)))]
        P+=[(cap(hp_(0,.135,.10),hp_(0,.10,.215),.055,.034),'fur',dict(g=48)),(ell(hp_(0,.108,.242),(.020,.016,.016)),'dark',dict(g=49))]+[(ell(hp_(s*.05,.165,.115),(.014,.012,.014)),'eye',dict(em=.6,g=49)) for s in(-1,1)]
    if ex=='maske':P+=[(lambda p:np.maximum(ell((0,-.045,.035),(.100,.105,.105))(q(p)),np.maximum(q(p)[:,1]+.012,.05-q(p)[:,2])),'bone',dict(g=47,sp=.4,tex=lambda p,n:np.where((abs((q(p)[:,0]*34)%1-.5)<.17)&(q(p)[:,1]<-.07),-.45,.08)))]
    return P
def cowl(J,P,mat,trim,lo=1.17,r=.255):P.append((cone(lo,1.42,r,.115,sq=.85,fold=.020,n=6),mat,dict(g=39,tex=lambda p,n:(-.03+.15*np.sin(rg.an(p)*6),p[:,1]<lo+.028,trim))))
_dress=rg.dress
def dress(q,o):
    """Samme klær i samme rekkefølge som dress() i ranger.py, men hver plass for seg."""
    sel=SEL[0]
    if sel is None:return _dress(q,o)
    slot,k=(None,0) if sel=='body' else sel;o=dict(o);ex=None
    W,B=frame(q)
    if slot in MORE:return more.hunter(slot,k,q,W,B)
    if k and slot!='boots':o.update(HS[LOOK[k]]['chest' if slot in OWN else slot]);ex=o.pop('ex',None)
    P=[];c=o['cape'];hood=o.get('hood',c)
    if slot in(None,'boots'):
        rg.legsP(P,q,o['th'],o['boot'],o['boot'],o.get('cuff'),o.get('knee'));P=[p for p in P if (p[2]['g']<3)==(slot is None)]
        if k:boots_hunter(P,q,k)
    if slot=='chest' or slot in OWN:
        b=[];h=[];cuir(B,b,o['body'],o['trim']);tassets(B,h,o['skirt'],o['trim'],o.get('sl',.29),8);belt(B,h,'leather','gold');kp=[];cape(kp,B,c,1.38,.20,o.get('cl',.80),o.get('ct',0),rag=1.7,flare=.75);b+=own(kp,'own_cape');b.append((cap(B.up(-.18,1.33,.10),B.up(.15,1.0,.14),.026),o.get('strap','rust'),dict(g=25)))
        if o.get('neck','leaves')=='leaves':leaves(B,b,c)
        if o.get('neck')=='cowl':cowl(B,b,c,o['trim'])
        for s,kk,m,n_ in((1,)+o['paL'],(-1,)+o['paR']):sk=[];pauldron(sk,B,s,m,kk,n_,'gold',lift=.06,out=.045);b+=own(sk,'own_shoulder')
        P+=[p for p in dim(place(b,q)+place(h,q,hips(q)),(c,),o['dim']) if p[2].get('own','chest')==slot]
    if slot is None:armsP(P,q,o['arm'],o['fore'],'leather',o.get('guard'))
    if slot=='weapon':quivP(P,q,o.get('qm','leather'),'gold',o['fl']);bowP(P,q,o['bow'],'gold',glow=o.get('glow'))
    if slot in(None,'helm'):
        H=[];hoodF(W,H,hood,None,1.09,(.12,-.32),face=o.get('face',.03),eye=o['eye'],brow=o.get('brow','leather'),mask='ink');P+=[p for p in H if (p[2]['g']==45)==(slot=='helm')]
        if slot=='helm':P=dim(P+extra(W,ex),(hood,),o['dim'])
    return P
rg.dress=dress
for n in('warrior','warrior_rest'):setattr(export,n,warrior_sel(getattr(export,n)))
for n in('wizard','wizard_rest'):setattr(export,n,wizard_sel(getattr(export,n)))
evne_pose.wizard_nova=wizard_sel(evne_pose.wizard_nova)
# ================================================ lagene
FIG=dict(warrior=export.warrior,wizard=export.wizard,hunter=export.ranger);ANIM={h:export.CAST[h][1] for h in HEROES}
LAYERS=['body']+[(s,k) for s in SLOTS+OWN+MORE for k in range(4)] # et lag uten piksler blir ikke med i filen
layer_name=lambda h,q:h+'_body' if q=='body' else f'{h}_{q[0]}_{GRADES[q[1]]}'
def near(r,q):
    """Beina ligger så tett utenpå kroppen at dybden kan bli lik. De flyttes to hakk fram, så de vinner."""
    if r and q[0]=='legs':r['z']=np.where(r['im'][...,0]!=255,np.maximum(r['z'].astype(int)-2,0),r['z']).astype(r['z'].dtype)
    return r
def shot(h,q,an,d,i):
    """Ett bilde av ett lag, med dybde. q=None gir hele figuren slik den er i dag."""
    SEL[0]=q;P=export.hero(FIG[h],an,i);SEL[0]=None
    return near(export.raw(P,d*np.pi/4,1.,170,170,85,125,rad=1.75,hgt=2.75,depth=True),q) if P else None
def big(h,q,i,k=1.):
    """Det store bildet i Character, tegnet som pj() i export.py. k=1.5 gir den store utgaven, til skjermer der ett punkt i vinduet er to piksler. Dybden flyttes litt, så det som er nærmest, får plass i én byte."""
    SEL[0]=q;P=export.hero(FIG[h],'idle',i);SEL[0]=None
    if not P:return None
    def far(b,*a,**kw):draw(b,*a,**kw);b.z+=1.2 if k==1 else 2.4
    old=export.draw;export.draw=far
    try:return near(export.raw(P,.62,2.6*k,int(460*k),int(460*k),int(230*k),int(350*k),rad=2.,hgt=2.9,depth=True),q)
    finally:export.draw=old
def key(r):
    """Dybden som avgjør hva som er foran. Konturen ligger litt bak figuren."""
    return r['z'].astype(int)+2*(r['im'][...,0]==250)
def stack(L):
    """Legger lagene sammen: minste dybde vinner, og ved likhet det første laget."""
    L=[r for r in L if r];x0=min(r['ox'] for r in L);y0=min(r['oy'] for r in L);x1=max(r['ox']+r['im'].shape[1] for r in L);y1=max(r['oy']+r['im'].shape[0] for r in L)
    A=np.zeros((y1-y0,x1-x0,3),np.uint8);A[...,0]=255;Z=np.full(A.shape[:2],999)
    for r in L:
        h,w=r['im'].shape[:2];y,x=r['oy']-y0,r['ox']-x0;z=key(r);k=(r['im'][...,0]!=255)&(z<Z[y:y+h,x:x+w]);A[y:y+h,x:x+w][k]=r['im'][k];Z[y:y+h,x:x+w][k]=z[k]
    return dict(im=A,ox=x0,oy=y0)
def hide(r,body):
    """Tar bort piksler som kroppen alltid dekker, og skjærer bildet til."""
    if not r:return None
    h,w=r['im'].shape[:2];Z=np.full((h,w),999);bh,bw=body['im'].shape[:2];dy,dx=body['oy']-r['oy'],body['ox']-r['ox'];y0,y1,x0,x1=max(0,dy),min(h,dy+bh),max(0,dx),min(w,dx+bw)
    if y1>y0 and x1>x0:c=np.where(body['im'][...,0]!=255,key(body),999);Z[y0:y1,x0:x1]=c[y0-dy:y1-dy,x0-dx:x1-dx]
    k=(r['im'][...,0]!=255)&(key(r)<Z)
    if not k.any():return None
    ys,xs=np.where(k);a,b,c,d=ys.min(),ys.max()+1,xs.min(),xs.max()+1;im=r['im'].copy();im[~k]=(255,0,0);z=np.where(k,r['z'],0)
    return dict(im=im[a:b,c:d],z=z[a:b,c:d].astype(np.uint8),ox=r['ox']+int(c),oy=r['oy']+int(a))
def job(a):
    h,an,d,i=a;L=[shot(h,q,an,d,i) for q in LAYERS];return [L[0]]+[hide(r,L[0]) for r in L[1:]]
def job_big(a):
    h,i,k=a;L=[big(h,q,i,k) for q in LAYERS];return [L[0]]+[hide(r,L[0]) for r in L[1:]]
def pack(h,R):
    """R: ett sett lag per bilde, i samme rekkefølge som bildene i assets/<helt>.js."""
    used=[(j,q) for j,q in enumerate(LAYERS) if any(r[j] for r in R)];out=bytearray(b'GEAR'+struct.pack('<HH',len(used),len(R)))
    for j,q in used:
        F=[r[j] for r in R];n=layer_name(h,q).encode();raw=bytearray()
        for c in range(4):
            for r in F:
                if not r:continue
                p=(r['z'] if c==3 else r['im'][...,c]).copy();p[r['im'][...,0]==255]=255 if c==0 else 0
                if c==3:p=np.diff(p.astype(np.int16),axis=1,prepend=0).astype(np.uint8) # dybden lagres som forskjellen fra pikselen til venstre
                raw+=p.tobytes()
        z=zlib.compressobj(9,zlib.DEFLATED,-15);z=z.compress(bytes(raw))+z.flush()
        out+=struct.pack('<B',len(n))+n+b''.join(struct.pack('<BBhh',r['im'].shape[1],r['im'].shape[0],r['ox'],r['oy']) if r else bytes(6) for r in F)+struct.pack('<II',len(raw),len(z))+z
    return bytes(out)
def parts(b):
    """Deler gear.bin i delene den er satt sammen av."""
    o=[];p=0
    while p<len(b):
        a=p;n,f=struct.unpack_from('<HH',b,p+4);p+=8
        for _ in range(n):p+=1+b[p]+6*f;p+=8+struct.unpack_from('<I',b,p+4)[0]
        o.append(b[a:p])
    return o
if __name__=='__main__':
    path=os.path.join(export.OUT,'..','unreal','Content','Tower','gear.bin');t=time.time();names=list(HEROES)+['portrett'];pick=[n for n in names if n in sys.argv] or names
    out=dict.fromkeys(names,b'')
    if len(pick)<len(names):q=parts(open(path,'rb').read());n=len(HEROES);out.update(zip(HEROES,q));out['portrett']=b''.join(q[n:])
    with Pool() as p:
        for n in sorted(pick,key=lambda n:n!='portrett'): # det raske først, så en feil synes med en gang
            if n=='portrett':N=[(s+h,h,k) for s,k in(('portrait_',1.),('large_',1.5)) for h in HEROES];R=p.map(job_big,[(h,i,k) for _,h,k in N for i in range(6)],chunksize=1);out[n]=b''.join(pack(m,R[j*6:j*6+6]) for j,(m,_,_) in enumerate(N))
            else:out[n]=pack(n,p.map(job,[(n,an,d,i) for an,(c,k) in ANIM[n].items() for d in range(k) for i in range(c)],chunksize=4))
            print(n,len(out[n])//1024,'kB',round(time.time()-t),'s',flush=True)
    b=b''.join(out[n] for n in names);open(path,'wb').write(b);print('gear.bin',len(b)//1024,'kB')
