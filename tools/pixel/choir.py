"""The Choirmaster og sangerne, sjef i The Unlit Chapel (sak 119). Eies av design.
Dirigenten har orgelpiper på ryggen med lys i toppen, og en taktstokk av bein i hver hånd. Hver sanger er én stemme og har én farge."""
from cast import *
N=lambda v:np.array(v,float)/np.linalg.norm(v)
ang=lambda p:np.arctan2(p[:,0],p[:,2])
def master(t=0,walk=0,hR=None,hL=None,dR=None,dL=None,lean=.10,mouth=0.,glow=.5,nod=.12,look=0.,puls=0.):
    """hR og hL er hendene, dR og dL retningen på taktstokkene. mouth 0-1 åpner kjeven. glow er lyset i pipene."""
    s=np.sin(t);P=[];by=.015*s*(1-walk);bend=lambda y:lean*(y-.8)*(y>.8);up=lambda x,y,z:np.array([x,y+by,z+bend(y)])
    # lang, smal kappe i svart med gullkant, åpen foran over en hvit messeskjorte
    def robe(p):
        y=p[:,1];q=np.clip(y/1.30,0,1);a=ang(p);r=np.hypot(p[:,0]-.03*s*walk*(1-q),(p[:,2]-bend(1.2)*q+.10*walk*(1-q))/(1+.35*(1-q)**2*(p[:,2]<0)));return np.maximum(np.maximum(r-(.135+.20*(1-q)**1.4+(.022*np.sin(a*8+s)+.012*np.sin(a*3-t*.5))*(1-q)),y-1.32),.012+.02*np.sin(a*8+1)-y)*.6
    P.append((robe,'ink',dict(g=20,tex=lambda p,n:(-.10+.20*np.sin(ang(p)*8+s)*np.clip(1.2-p[:,1],0,1),(p[:,1]>.06)&(p[:,1]<.115),'gold'))))
    P.append((inter(cone(.05,1.30,.352,.142,wall=.012),box((0,.68,.4),(.075,.62,.4))),'ink',dict(g=21,tex=lambda p,n:(-.22+0*p[:,0],np.hypot(p[:,0],((p[:,1]*9)%1-.5)*.11)<.020,'gold'))))
    # stola med noter
    for sd in(-1,1):P.append((lambda p,sd=sd:np.maximum(np.maximum(abs(p[:,0]-sd*(.095+.05*np.clip(1.2-p[:,1],0,1)))-.036,abs(np.hypot(p[:,0],p[:,2]-bend(1.2)*np.clip(p[:,1]/1.3,0,1))-(.155+.20*(1-np.clip(p[:,1]/1.3,0,1))**1.4))-.016),np.maximum(p[:,1]-1.38,.40-p[:,1]))*.7+(p[:,2]<0)*.5,'crim',dict(g=22,tex=lambda p,n:(.04+0*p[:,0],((p[:,1]*11)%1<.16)|(p[:,1]<.45),'gold'))))
    P+=[(ell(up(0,1.26,0),(.185,.145,.125)),'ink',dict(g=30,tex=lambda p,n:.12+0*p[:,0])),(cap(up(0,1.32,0),up(0,1.56,.05),.040),'bone',dict(g=31,tex=lambda p,n:.2*np.sin(p[:,1]*90)))]
    # høy, stiv krage
    P.append((lambda p:np.maximum(np.maximum(abs(np.hypot(p[:,0],p[:,2]-bend(1.4))-(.115+.34*np.clip(p[:,1]-1.33,0,1)))-.012,abs(p[:,1]-1.44)-.13),p[:,2]-bend(1.4)-.035)*.7,'crim',dict(g=32,tex=lambda p,n:(.05+0*p[:,0],p[:,1]>1.545,'gold'))))
    # orgelpiper på ryggen, som en vifte. Leppen og toppen lyser i takt.
    for i in range(9):
        k=i-4;h=(1.18,1.02,.88,.70,.54)[abs(k)];a=k*.155;b=up(k*.062,1.00-.02*abs(k),-.20);d=N([np.sin(a),np.cos(a),-.10]);e=b+d*h;r=.040-.002*abs(k);P+=[(cap(b,e,r*.55,r),'bronze' if k%2 else 'gold',dict(g=70+i,sp=.9,tex=lambda p,n,b=b,d=d:np.where(abs((p-b)@d-.33)<.02,-.45,.04))),(ell(e+d*.012,(r*.72,r*.72,r*.72)),'fire',dict(em=min(1,.30+.65*glow),g=80+i%2)),(tor(tuple(e-d*.02),r*1.02,.011),'gold',dict(g=70+i,sp=1))]
    P+=[(cap(up(-.27,1.06,-.215),up(.27,1.06,-.215),.030),'wood',dict(g=84)),(cap(up(-.23,1.36,-.235),up(.23,1.36,-.235),.022),'wood',dict(g=84))]
    # hodeskalle med lue, kjeven henger når han synger
    hc=up(0,1.66,.08);HM=ry(look)@rx(-nod);v=lambda p:(p-hc)@HM;SK=skullat(hc,HM,1.06)
    for f,m,o in SK:
        if o['g']==41 and mouth>0:J_=HM@np.array([0,-.125*mouth,.015*mouth]);P.append(((lambda p,f=f,J_=J_:f(p-J_)),m,dict(o,**({'tex':(lambda T,J_=J_:lambda p,n:T(p-J_,n))(o['tex'])} if 'tex' in o else {}))))
        else:P.append((f,m,o))
    if mouth>.2:P.append((ell(hc+HM@np.array([0,-.115-.03*mouth,.075]),(.055,.040+.050*mouth,.06)),'fire',dict(em=.35+.5*mouth,g=49)))
    for x in(-.042,.042):P.append((ell(hc+HM@np.array([x,.008,.105]),(.022,.018,.018)),'fire',dict(em=.85,g=48)))
    P+=[(lambda p:cone(.075,.30,.128,.085,sq=.95)(v(p)),'ink',dict(g=45,tex=lambda p,n:(.14+0*p[:,0],(v(p)[:,1]<.115)|(abs(v(p)[:,0])<.012),'gold'))),(ell(hc+HM@np.array([0,.31,0]),(.026,)*3),'gold',dict(g=46,sp=1))]
    hR=up(-.40,1.20,.34) if hR is None else np.array(hR,float);hL=up(.40,1.20,.34) if hL is None else np.array(hL,float)
    for sd,h,d in((-1,hR,dR),(1,hL,dL)):
        sh=up(sd*.185,1.32,0);el,ha=two(sh,h,.36,.36,(sd*1.,-.35,-.35));w=N(ha-el);d=N((sd*-.15,.55,.75) if d is None else d)
        P+=[(cap(sh,el,.070,.062),'ink',dict(g=60+sd,tex=lambda p,n:-.04+.10*np.sin(p[:,1]*40))),(cap(el,ha-w*.09,.058,.092),'ink',dict(g=62+sd,tex=lambda p,n,ha=ha,w=w:(-.04+.14*np.sin(p[:,0]*45+p[:,1]*30),((p-ha)@w)>.025,'gold'))),(ell(ha,(.052,)*3),'bone',dict(g=64+sd)),
            (cap(ha-d*.07,ha+d*.46,.016,.006),'hair',dict(g=50+sd,tex=lambda p,n:.25+0*p[:,0])),(ell(ha-d*.08,(.026,)*3),'gold',dict(g=52+sd,sp=1)),(ell(ha+d*.47,(.018+.012*puls,)*3),'fire',dict(em=.6+.4*puls,g=54+sd))]+[(cap(ha+[.022*k,0,0],ha+d*.07+[.030*k,.02,.03],.014,.007),'bone',dict(g=66+sd)) for k in(-1,1)]
    return P
def singer(t=0,m='gold',lys='fire',mouth=0.,sway=0.,bow_=0.):
    """Gjenferd i korkappe med notebok. Munnen, lyset og kragen har stemmens farge."""
    s=np.sin(t);P=[];y0=.07+.03*s;up=lambda x,y,z:np.array([x+sway*(y-.2)*.22,y+y0,z+(.05+.25*bow_)*(y-.7)])
    def robe(p):
        y=p[:,1]-y0;q=np.clip(y/1.15,0,1);x=p[:,0]-sway*(y-.2)*.22;z=p[:,2]-(.05+.25*bow_)*(y-.7);a=np.arctan2(x,z);r=np.hypot(x,z);return np.maximum(np.maximum(abs(r-(.27-.14*q+.024*(1-q)*np.sin(a*7+t)))-.016,y-1.17),.10+.10*np.sin(a*3+1)+.06*np.sin(a*8+t)-y)*.6
    P+=[(robe,'ghost',dict(g=20,tex=lambda p,n:.02+.20*np.sin(ang(p)*7+t)-.6*np.clip(.5-p[:,1],0,1))),(cone(.35,1.1,.05,.12),'dark',dict(g=21)),(lambda p:cone(.86,1.22,.255,.10,sq=.85,fold=.02,n=7,c=(sway*.18,.02+.25*bow_*.4))(p-[0,y0,0]),m,dict(g=22,tex=lambda p,n:(-.05+.18*np.sin(ang(p)*7),p[:,1]-y0<.935,'ivory'))),(tor(up(0,1.20,0),.088,.030),m,dict(g=23,sp=.4,tex=lambda p,n:.1+.2*np.sin(ang(p)*12)))]
    hc=up(0,1.39,.03);HM=ry(.35*sway)@rx(-.05+.20*mouth-.35*bow_)@rz(-.10*sway);v=lambda p:(p-hc)@HM/1.22
    P+=[(lambda p:np.maximum(np.maximum(ell((0,.0,0),(.108,.135,.115))(v(p)),-ell((0,-.070,.115),(.034+.020*mouth,.012+.058*mouth,.06))(v(p))),-9),'ghost',dict(g=40,tex=lambda p,n:.30-.55*(np.hypot(abs(v(p)[:,0])-.042,(v(p)[:,1]-.030)*(1+1.2*mouth))<.030))),(ell(hc+HM@np.array([0,-.088,.085]),(.046,.018+.062*mouth,.05)),lys if mouth>.3 else 'dark',dict(em=.45+.5*mouth,g=41))]
    P.append((lambda p:np.maximum(np.minimum(ell((0,.035,-.025),(.140,.150,.145))(v(p)),cap((0,-.02,-.05),(0,-.16,-.07),.115,.10)(v(p))),-ell((0,-.02,.13),(.098,.140,.13))(v(p))),'ghost',dict(g=44,tex=lambda p,n:(-.16+.12*np.sin(v(p)[:,1]*30),abs(v(p)[:,2]-.052)<.024,m))))
    # åpen notebok i hendene
    b=up(0,.84-.02*mouth,.33);BM=rx(-.75)
    for sd in(-1,1):
        q=lambda p,sd=sd:((p-b)@BM)@rz(sd*.22);P+=[(lambda p,q=q,sd=sd:np.maximum(np.maximum(abs(q(p)[:,0]-sd*.085)-.085,abs(q(p)[:,1])-.012),abs(q(p)[:,2])-.105),'ivory',dict(g=50+sd,tex=lambda p,n,q=q:.18-np.where((q(p)[:,2]*32)%1<.28,.45,0))),(lambda p,q=q,sd=sd:np.maximum(np.maximum(abs(q(p)[:,0]-sd*.090)-.095,abs(q(p)[:,1]+.022)-.010),abs(q(p)[:,2])-.115),m,dict(g=52+sd))]
        sh=up(sd*.14,1.10,0);h=b+[sd*.15,-.02,-.02];el,ha=two(sh,h,.23,.24,(sd*.8,-.6,-.4));P+=[(cap(sh,el,.055,.060),'ghost',dict(g=60+sd,tex=lambda p,n:-.05+0*p[:,0])),(cap(el,el+(ha-el)*.8,.055,.080),'ghost',dict(g=62+sd,tex=lambda p,n:.12*np.sin(p[:,1]*40))),(ell(ha,(.032,)*3),'bone',dict(g=64+sd))]
    return P
STEMME=dict(singergold=('gold','fire'),singerred=('rose','fr'),singergreen=('green','soul'))
def frame(n,a,i):
    if n in STEMME:
        m,l=STEMME[n]
        if a=='idle':return singer(i*np.pi/2,m,l,0,[-.2,0,.2,0][i])
        if a=='sing':return singer(i*np.pi/4,m,l,[.35,.8,1.,1.,.9,1.,.7,.4][i],np.sin(i*np.pi/4)*.8)
        return crumble(singer(0,m,l,1.,0,.2),(i+1)/6)
    t=2*np.pi*i/8;u=i*np.pi/2
    if a=='idle':return master(u,hR=(-.36,1.06,.30),hL=(.36,1.06,.30),glow=.4+.15*np.sin(u))
    if a=='walk':return master(t,1.,hR=(-.36,1.02,.26+.07*np.sin(t)),hL=(.36,1.02,.26-.07*np.sin(t)),lean=.18,glow=.4)
    if a=='conduct':   # firetakt: ned, inn, ut, opp. To bilder per slag.
        X=[.26,.24,.14,.12,.56,.60,.38,.34][i];Y=[1.02,1.00,1.18,1.20,1.24,1.26,1.72,1.80][i];Z=[.46,.48,.48,.46,.34,.32,.30,.28][i];d=(-.1,[-.25,-.15,.25,.35,.3,.4,1.6,1.9][i],1.);o=[1,.4,.9,.35,.9,.35,.9,.35][i];return master(t,0,(-X,Y,Z),(X,Y,Z),(-d[0]*(3 if i in(4,5) else 1)*-1 if 0 else (-.6 if i in(4,5) else .15),d[1],1.),((.6 if i in(4,5) else -.15),d[1],1.),lean=[.16,.15,.12,.11,.08,.07,.02,.0][i],glow=o,puls=o,nod=[.28,.24,.16,.14,.10,.08,-.05,-.08][i])
    if a=='atk':   # løfter begge stokkene høyt og kutter ned: musikken stopper med et smell
        Y=[1.45,1.75,1.98,2.02,.98,.92,.96,1.08][i];X=[.36,.30,.22,.20,.34,.40,.40,.36][i];Z=[.26,.12,.0,-.04,.62,.60,.52,.36][i];dy=[.9,1.6,2,2,-.45,-.6,-.4,.2][i];dz=[.8,.2,-.6,-.9,1,1,1,1][i];o=[.5,.7,.9,1,1,.7,.4,.3][i];return master(0,0,(-X,Y,Z),(X,Y,Z),(0,dy,dz),(0,dy,dz),lean=[.05,-.05,-.12,-.14,.46,.52,.42,.20][i],glow=o,puls=o,nod=[.05,-.1,-.2,-.25,.3,.35,.3,.18][i])
    if a=='wail':   # alene: synger selv, med armene ut og kjeven åpen
        w=np.sin(i*2.6);return master(t,0,(-.62,1.36+.07*w,.10),(.62,1.36-.07*w,.10),(-.9,.8,.3),(.9,.8,.3),lean=[.05,-.02,-.08,-.10,-.10,-.10,-.06,.0][i],mouth=[.3,.7,1,1,1,1,.8,.4][i],glow=[.6,.8,1,.7,1,.7,1,.7][i],puls=1,nod=[-.05,-.2,-.35,-.4,-.4,-.4,-.3,-.1][i],look=.12*w)
    return crumble(master(mouth=.6),(i+1)/6)
S8=dict(idle=(4,8),sing=(8,8),die=(6,4))
ARK=dict(choirmaster=(dict(idle=(4,8),walk=(8,8),conduct=(8,8),atk=(8,8),wail=(8,8),die=(6,4)),1.55),**{n:(S8,1.05) for n in STEMME})
