"""The Drowned Queen, sjef i The Drowned Hall (sak 118). Eies av design.
Korallkrone, hår av tang, druknet kjole og et skipsanker i lenke. Hun synker og stiger ved at spillet flytter figuren ned under vannet."""
from cast import *
N=lambda v:np.array(v,float)/np.linalg.norm(v)
ang=lambda p:np.arctan2(p[:,0],p[:,2])
flekk=lambda p,n:np.where((np.sin(p[:,0]*39+3)*np.sin(p[:,1]*43)*np.sin(p[:,2]*37))>.35,-.20,.02)
def anker(P,h,d,side,g=80,k=1.):
    """Anker: h er hånden, d peker mot krokene, side ligger i ankerets plan."""
    h=np.array(h,float);d=N(d);side=np.array(side,float);side-=d*(side@d);side=N(side);nr=np.cross(d,side);b=h+d*.78*k;rust=lambda p,n:(np.where((np.sin(p[:,0]*41)*np.sin(p[:,1]*37+1)*np.sin(p[:,2]*43))>.25,-.18,.10),(np.sin(p[:,0]*19+2)*np.sin(p[:,1]*23)*np.sin(p[:,2]*21+1))>.45,'rust')
    P+=[(cap(h-d*.42*k,b,.036,.048),'steel',dict(g=g,tex=rust)),(cap(h-d*.30*k-nr*.20,h-d*.30*k+nr*.20,.030),'wood',dict(g=g+1)),(lambda p,e=h-d*.50*k:np.hypot(np.hypot((p-e)@d,(p-e)@side)-.065,(p-e)@nr)-.020,'gold',dict(g=g+2,sp=.8))]
    for s in(-1,1):
        L=[b+d*.02]+[b+side*s*.36*k*np.sin(u)-d*.36*k*(1-np.cos(u))+d*.02 for u in np.linspace(.35,1.35,5)];P+=curve(L,lambda u:.056-.012*u,'steel',g+3,tex=rust)
        e=L[-1];v=N(L[-1]-L[-2]);w=N(np.cross(v,nr));P.append((lambda p,e=e,v=v,w=w:np.maximum(np.maximum(abs((p-e)@nr)-.026,abs((p-e)@w)-.11*np.clip(1-((p-e)@v+.03)/.24,0,1)),np.maximum(-((p-e)@v)-.05,(p-e)@v-.21))*.7,'bright',dict(g=g+4+s,sp=1)))
    return h-d*.55*k
def queen(t=0,walk=0,w=0.,h=0.,cast=0.,dive=0.,spin=0.):
    """w: ankeret løftes. h: det treffer. cast: begge armer opp, vannet stiger. dive: hun trekker seg sammen før hun synker."""
    s=np.sin(t);P=[];lean=.05+.05*walk-.18*w+.50*h-.08*cast;by=.025*s*(1-walk);bend=lambda y:lean*(y-.8)*(y>.8);up=lambda x,y,z:np.array([x,y+by,z+bend(y)])
    def gown(p):
        y=p[:,1];q=np.clip(y/1.06,0,1);tr=.22*(1-q)**2*(p[:,2]<0);a=ang(p);r=np.hypot(p[:,0]-.03*s*(1-q),(p[:,2]-bend(1.0)*q)/(1+tr*2));R=.118+.36*(1-q)**1.5+(.034*np.sin(a*9+s*1.2)+.016*np.sin(a*4-t*.5))*(1-q)
        return np.maximum(np.maximum(r-R,y-1.08),.01+.05*abs(np.sin(a*5.5+1))-y)*.55
    fold=lambda p:.26*np.sin(ang(p)*9+s*1.2)*np.clip(1.1-p[:,1],0,1)
    P.append((gown,'petrol',dict(g=20,tex=lambda p,n:(fold(p)+.06-np.where(p[:,1]<.30,.12,0),(p[:,1]>.13+.03*np.sin(ang(p)*5.5))&(p[:,1]<.20+.03*np.sin(ang(p)*5.5)),'gold'))))
    # blekt forstykke med gullkant, og et overskjørt som skum
    P.append((inter(cone(.10,1.04,.485,.135,wall=.012),box((0,.5,.4),(.095,.5,.4))),'drown',dict(g=21,tex=lambda p,n:(-.05+.22*np.sin(p[:,0]*62+p[:,1]*3)-.25*np.clip(.4-p[:,1],0,1),abs(abs(p[:,0])-.080)<.013,'gold'))))
    def over(p):
        y=p[:,1];a=ang(p);q=np.clip((y-.52)/.52,0,1);r=np.hypot(p[:,0],p[:,2]-bend(1.0)*q);return np.maximum(np.maximum(abs(r-(.140+.24*(1-q)**1.2+.02*np.sin(a*8+t)*(1-q)))-.014,y-1.05),.56+.12*np.sin(a*3+1)+.05*np.sin(a*8+t)-y)*.6
    P.append((over,'teal',dict(g=22,tex=lambda p,n:.10+.20*np.sin(ang(p)*8+t))))
    for i in range(9):  # tang som henger fra midjen
        a=i*2*np.pi/9+.3;L=.30+.22*abs(np.sin(i*2.3));pt=[np.array([np.sin(a)*(.15+.16*u*L*3),1.02-L*u*1.5,np.cos(a)*(.15+.16*u*L*3)+bend(1.)*(1-u)])+[.025*np.sin(t+i+u*4),by,0] for u in(0,.35,.7,1)];P+=curve(pt,lambda u:.026-.012*u,'moss',23,tex=lambda p,n:.10+.18*np.sin(p[:,1]*55))
    P+=[(cap(up(0,1.02,0),up(0,1.28,0),.115,.150),'petrol',dict(g=30,tex=lambda p,n:(.02+np.where(abs(p[:,0])<.012,.35,0),((p[:,1]*13)%1<.20)&(abs(p[:,0])<.075),'gold'))),(tor(up(0,1.03,0),.125,.028),'gold',dict(g=31,sp=.9)),(ell(up(0,1.24,.135),(.052,.045,.03)),'ivory',dict(g=32,sp=.8,tex=lambda p,n:.15*np.sin(np.arctan2(p[:,0],p[:,1]-1.18)*14))),(cap(up(0,1.30,0),up(0,1.52,.02),.052),'drown',dict(g=33)),(tor(up(0,1.38,.01),.066,.022),'ivory',dict(g=34,sp=1,tex=lambda p,n:.2*np.sin(ang(p)*10)))]
    KH=1.20;hc=up(0,1.60,.06);HM=ry(.10*s*(1-walk)+spin)@rx(-.12-.25*h+.22*cast+.10*w);v=lambda p:(p-hc)@HM/KH;T=lambda q:hc+HM@np.array(q,float)*KH
    # ansikt: blekt og innsunket, med lysende øyne og mørk munn
    P+=[(lambda p:np.minimum(ell((0,.01,0),(.098,.125,.108))(v(p)),ell((0,-.075,.035),(.056,.062,.062))(v(p))),'drown',dict(g=40,tex=lambda p,n:.34-.75*(np.hypot(abs(v(p)[:,0])-.042,v(p)[:,1]-.008)<.034)-.55*((abs(v(p)[:,1]+.082)<.010+.022*cast)&(abs(v(p)[:,0])<.028))))]
    for x in(-.042,.042):P.append((ell(T([x,.006,.102]),(.020,.015,.018)),'arc',dict(em=.85,g=41)))
    # hår: lange lokker av tang. De flyter opp når hun kaller på vannet.
    fl=max(cast*.8,dive);P.append((lambda p:np.maximum(ell((0,.035,-.03),(.128,.135,.130))(v(p)),(v(p)[:,2]-.045)-np.where(v(p)[:,1]>.085,.05,0)),'moss',dict(g=42,tex=lambda p,n:-.12+.20*np.sin(v(p)[:,0]*70))))
    for i,a in enumerate(np.linspace(1.25,2*np.pi-1.25,9)):
        dx,dz=np.sin(a),np.cos(a);wv=lambda u:.035*np.sin(t+i*1.7+u*4)
        pt=[T([dx*.105,.07,dz*.10-.03])]+[T([dx*(.125+.13*u+.22*fl*u)+wv(u),.03-.92*u*(1-1.35*fl)+.12*fl*np.sin(u*3),dz*(.12+.10*u+.20*fl*u)-.03-.05*u-.18*walk*u*u]) for u in(.18,.42,.70,1)];P+=curve(pt,lambda u:.040-.028*u,'moss',43,tex=lambda p,n,i=i:-.16+.12*(i%3==1)+.20*np.sin(p[:,1]*48+p[:,0]*30))
    # krone: gullring med koraller som grener seg
    P.append((lambda p:np.maximum(abs(np.hypot(v(p)[:,0],v(p)[:,2]+.015)-.122)-.016,abs(v(p)[:,1]-.105)-.030),'gold',dict(g=46,sp=1,tex=lambda p,n:np.where((ang(v(p))*2.6)%1<.3,.3,.05))))
    for i in range(7):
        a=i*2*np.pi/7;L=(.30 if i in(0,) else .20 if i in(1,6) else .15 if i in(2,5) else .12);b=np.array([np.sin(a)*.122,.12,np.cos(a)*.122-.015]);o=np.array([np.sin(a),0,np.cos(a)]);m=b+[0,L*.55,0]+o*.02;e=b+[0,L,0]+o*.055
        P+=curve([T(b),T(m),T(e)],lambda u:.026-.012*u,'gold' if i==0 else 'rose',47,sp=.5);sd=np.array([o[2],0,-o[0]])
        for q in(-1,1):P.append((cap(T(m),T(m+sd*q*.055+[0,L*.28,0]+o*.02),.017,.010),'gold' if i==0 else 'rose',dict(g=48,sp=.4)))
    P.append((ell(T([0,.115,.112]),(.030,.034,.018)),'arc',dict(em=.75,g=49)))
    # armer: løfter ankeret med høyre, kaller med venstre
    mix=lambda *L:sum(np.array(a,float)*b for a,b in L);o_=max(0,1-w-h-cast)
    hR=mix((up(-.40,1.02,.16-.05*s*walk),o_),(up(-.26,1.74,-.14),w),(np.array([-.05,.72,.78]),h),(up(-.44,1.66,.10),cast))
    hL=mix((up(.36,.98,.20+.04*s*(1-walk)),o_),(up(.40,1.30,.26),w),(up(.36,1.0,.10),h),(up(.46,1.80+.03*s,.10),cast))
    if dive:hR=hR*(1-dive)+up(-.16,1.95,.05)*dive;hL=hL*(1-dive)+up(.16,1.98,.05)*dive
    H=[]
    for sd,hh in((-1,hR),(1,hL)):
        sh=up(sd*.185,1.30,0);el,ha=two(sh,hh,.33,.33,(sd*.9,-.5,-.4));vv=N(ha-el);H.append(ha)
        P+=[(ell(sh+[sd*.02,.02,0],(.085,.070,.085)),'ivory',dict(g=60+sd,sp=.5,tex=lambda p,n:.20*np.sin(p[:,0]*60+p[:,1]*20)-.05)),(cap(sh,el,.058,.050),'petrol',dict(g=62+sd)),(cap(el,ha,.044,.034),'drown',dict(g=64+sd,tex=flekk)),(ell(ha,(.050,)*3),'drown',dict(g=66+sd,tex=lambda p,n:.1+0*p[:,0]))]
        # erme som henger som rennende vann
        dn=np.array([0,-1.,0]);LS=.42
        def erm(p,el=el,ha=ha,vv=vv):
            q=p-el;u=np.clip(q@vv/.33,0,1);ax=el+u[:,None]*vv*.33;k=p-ax;dy=-k[:,1];lat=np.hypot(k[:,0],k[:,2]);return np.maximum(np.maximum(lat-.020-.035*np.clip(dy/LS,0,1)*(1+.5*np.sin(u*9+t)),dy-LS*(1-.75*abs(u-.25))+.05*np.sin(u*14+t)),-dy-.052)*.6
        P.append((erm,'teal',dict(g=68+sd,tex=lambda p,n:(.10+.22*np.sin(p[:,0]*36+p[:,2]*36+t),p[:,1]<-9,'gold'))))
        P+=[(cap(ha+vv*.02+np.cross(vv,[0,0,1.])*.028*k,ha+vv*.13+np.cross(vv,[0,0,1.])*.045*k,.015,.006),'bone',dict(g=70+sd)) for k in(-1,0,1) if sd>0 or not 1]
    dr=mix((np.array([-.10,-.95,.30]),o_),((-.12,.55,-.85),w),((.05,-.35,1.),h),((-.10,-1,.10),cast));dr=dr*(1-dive)+np.array([.1,-1,.1])*dive
    e=anker(P,H[0],dr,(1,.05,.15+.4*o_));  # lenken fra ringen til beltet
    if dive<.5:b=up(-.13,1.02,.02);m=(e+b)/2-[.10,.16,0];Q=[(1-u)**2*e+2*u*(1-u)*m+u*u*b for u in np.linspace(0,1,9)];P+=[(cap(a,c,.022 if i%2 else .030),'iron',dict(g=90+i%2,sp=.8)) for i,(a,c) in enumerate(zip(Q[:-1],Q[1:]))]
    return P
def frame(a,i):
    t=2*np.pi*i/8
    if a=='idle':return queen(i*np.pi/2)
    if a=='walk':return queen(t,1.)
    if a=='atk':
        w,h,dz=[(.30,0,0),(.65,0,-.03),(.92,0,-.07),(1.,0,-.09),(0,.75,.12),(0,1.,.18),(0,.85,.15),(.0,.35,.05)][i];return body(queen(.4,0,w,h),0,0,dz)
    if a=='cast':c=[.25,.60,.90,1.,1.,1.,.75,.30][i];return queen(i*1.1,0,cast=c)
    if a=='dive':d=[.25,.55,.8,1.,1.,1.][i];return queen(i*1.0,0,dive=d,spin=0)
    return crumble(queen(),(i+1)/6)
ARK=dict(queen=(dict(idle=(4,8),walk=(8,8),atk=(8,8),cast=(8,8),dive=(6,8),die=(6,4)),1.55))
