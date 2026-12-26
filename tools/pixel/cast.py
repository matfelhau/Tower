"""Resten av rollelisten."""
from chars import *
import chars
def legs(P,t,walk,hipy,mat,boot,sp=.3,wide=.11,stance=.12,boot2=None):
    s=np.sin(t)
    for sd,ph in((-1,1),(1,-1)):
        ly,fz=gait(t,walk,ph);f=np.array([sd*(wide+.03),.06+ly,fz+(stance*sd)*(1-walk)]);h=np.array([sd*wide,hipy,0]);kn,an=two(h,f+[0,.06,0],.40,.40,(sd*.12,0,1))
        P+=[(cap(h,kn,.095,.072),mat,dict(sp=sp,g=1+sd)),(cap(kn,an,.072,.062),boot,dict(g=4+sd,tex=lambda p,n:np.where(abs(p[:,1]-.32)<.022,.28,0)-np.where((p[:,1]*16)%1<.18,.18,0))),(ell(f+[0,-.005,.06],(.068,.062,.145)),boot,dict(g=7+sd))]
def capeP(P,mat,top,wide,length,t,walk,g=30,tone=0,fl=.24,back=-.15):
    def cape(p):
        y=np.clip((top-p[:,1])/length,0,1);x=p[:,0];z=back-.16*y-walk*.24*y*y-.045*np.sin(x*21+t+y*3)*y+.35*x*x;tear=.985-.12*abs(np.sin(x*15+1))-.06*np.sin(x*43);return np.maximum(np.maximum(abs(p[:,2]-z)*.55-.009,abs(x)-wide*(1+y)),np.maximum(p[:,1]-top,((top-p[:,1])/length-tear)*.6))
    P.append((cape,mat,dict(g=g,tex=lambda p,n:tone+fl*np.sin(p[:,0]*21+t+np.clip(top-p[:,1],0,1)*3+1.2))))
def curve(pts,r,mat,g,**k):return [(cap(a,b,r(i/len(pts)) if callable(r) else r),mat,dict(g=g,**k)) for i,(a,b) in enumerate(zip(pts[:-1],pts[1:]))]
def bow(h,aim,pull,g=50,mat='wood',big=1.,roll=0.):
    """Bue med tykke, buede lemmer og synlig streng. roll legger buen på skrå, så formen synes også forfra."""
    aim=np.array(aim,float);aim/=np.linalg.norm(aim);u=np.array([0,1.,0]);u-=aim*(aim@u);u/=np.linalg.norm(u);u=u*np.cos(roll)+np.cross(aim,u)*np.sin(roll);P=[];pts=[]
    for a in np.linspace(-1,1,15):pts.append(h+big*(u*(a*(.58-.08*pull))+aim*(.03-(.27+.20*pull)*a*a+.42*max(0,abs(a)-.72))))
    P+=curve(pts,lambda k:.040*big*(1-.55*abs(2*k-1)),mat,g,sp=.3,tex=lambda p,n:.16+.10*np.sin(p[:,1]*34));P.append((cap(h-u*.11,h+u*.11,.047*big),'leather',dict(g=g+1,tex=lambda p,n:np.where((p[:,1]*28)%1<.3,-.25,.1))))
    for q,e in((3,1),(11,-1)):P.append((cap(pts[q],pts[q+e],.040*big),'gold',dict(g=g+4,sp=.7)))
    m=h-aim*(.21+pull*.40);e0,e1=pts[1],pts[-2];P+=[(cap(e0,m,.011),'hair',dict(g=g+2,tex=lambda p,n:.3+0*p[:,0])),(cap(m,e1,.011),'hair',dict(g=g+2,tex=lambda p,n:.3+0*p[:,0]))]
    if pull>.05:P+=[(cap(m,h+aim*.30,.015),'hair',dict(g=g+3)),(cap(h+aim*.30,h+aim*.40,.036,.004),'steel',dict(g=g+3,sp=1))]
    return P,m
def wizard(t=0,walk=0,at=None,breath=0):
    s=np.sin(t);b=breath*.012;a=0 if at is None else np.interp(at,[0,.25,.45,.7,1],[0,.75,1,.8,0]);P=[];up=lambda x,y,z:np.array([x,y+b,z+.05*(y-.8)])
    for sd,ph in((-1,1),(1,-1)):ly,fz=gait(t,walk,ph,.27,.12);f=np.array([sd*.11,.05+ly,.06+fz]);P.append((ell(f,(.07,.055,.13)),'leather',dict(g=1+sd)))
    hem=lambda p,n:np.where(p[:,1]<.13,.18,0)+.17*np.sin(np.arctan2(p[:,0],p[:,2])*9+s*walk)*np.clip(1.1-p[:,1],0,1)-np.where((np.sin(p[:,0]*57)*np.sin(p[:,1]*49))>.85,.15,0)
    rune=lambda p:(p[:,1]>.055)&(p[:,1]<.125)
    P+=[(cone(.05,1.02,.34,.165,sq=.9,fold=.03,n=9,ph=s*walk*1.3),'blue',dict(g=20,tex=lambda p,n:(hem(p,n),rune(p),'gold'))),
        (inter(cone(.09,1.0,.352,.18,sq=.92,fold=.03,n=9,ph=s*walk*1.3,wall=.014),box((0,.5,.3),(.075,.6,.35))),'purple',dict(g=21,tex=lambda p,n:(np.where(abs(abs(p[:,0])-.062)<.011,.3,.05),(abs(p[:,0])<.028)&((p[:,1]*8.5)%1<.42),'gold'))),
        (ell(up(0,1.16,0),(.215,.21,.16)),'blue',dict(g=22,tex=hem)),(tor(up(0,.93,0),.19,.032,(1,1,.85)),'leather',dict(g=23)),(ell(up(-.17,.86,.1),(.06,.085,.055)),'leather',dict(g=24)),(cap(up(.15,.78,.13),up(.16,.90,.12),.03),'arc',dict(em=.45,g=25)),
        (cone(1.13+b,1.40+b,.275,.10,sq=.85,fold=.02,n=7),'blue',dict(g=26,tex=lambda p,n:(-.08+.15*np.sin(np.arctan2(p[:,0],p[:,2])*7),p[:,1]<1.17+b,'gold'))),(ell(up(0,1.27,.15),(.04,.04,.03)),'arc',dict(em=.7,g=27))]
    hc=up(0,1.50,.03);HM=rx(-.28);q=lambda p:(p-hc)@HM
    P+=[(lambda p:ell((0,0,0),(.108,.13,.118))(q(p)),'skin',dict(g=40,tex=lambda p,n:-.22+np.where(abs(q(p)[:,1]-.045)<.014,.0,0))),(lambda p:ell((0,-.01,.125),(.022,.035,.028))(q(p)),'skin',dict(g=41))]
    for x in(-.044,.044):P.append((ell(hc+HM@np.array([x,.022,.108]),(.019,.014,.018)),'arc',dict(em=.8,g=42)))
    def beard(p):
        k=q(p);y=k[:,1];h=np.clip((-.02-y)/.42,0,1);w=.105*(1-h)**.7+.012;return np.maximum(np.maximum(np.hypot(k[:,0],(k[:,2]-.075-.03*h)*1.2)-w,y+.035),-.45-y)*.7
    P+=[(beard,'hair',dict(g=43,tex=lambda p,n:.2*np.sin(q(p)[:,0]*85+np.sin(q(p)[:,1]*30)))),(lambda p:np.minimum(ell((-.045,-.045,.115),(.055,.02,.03))(q(p)),ell((.045,-.045,.115),(.055,.02,.03))(q(p))),'hair',dict(g=44,tex=lambda p,n:.15+0*p[:,0]))]
    ho=hc+HM@np.array([0,.075,-.01]);HT=rx(-.40);k=lambda p:(p-ho)@HT
    def brim(p):v=k(p);r=np.hypot(v[:,0],v[:,2]);return np.maximum(abs(v[:,1]+.10*r*r*2-.02*np.sin(np.arctan2(v[:,0],v[:,2])*3))-.013,r-.265)*.8
    pts=[ho+HT@np.array(v) for v in((0,0,0),(0,.10,-.005),(0,.19,-.02),(.01,.27,-.05),(.02,.33,-.10),(.03,.36,-.17),(.035,.35,-.23))];rr=[.135,.115,.092,.07,.05,.033,.018]
    P.append((brim,'blue',dict(g=45,tex=lambda p,n:(np.where(np.hypot(k(p)[:,0],k(p)[:,2])>.245,.15,-.03),np.hypot(k(p)[:,0],k(p)[:,2])>.250,'gold'))))
    for i in range(6):P.append((cap(pts[i],pts[i+1],rr[i],rr[i+1]),'blue',dict(g=46,tex=lambda p,n:(.13*np.sin(p[:,1]*50),(k(p)[:,1]<.052)&(k(p)[:,1]>.0),'gold'))))
    hR=up(-.31,1.0+.02*s*walk,.17)*(1-a)+up(-.10,1.30,.44)*a;hL=up(.27,.93,.13+s*.06*walk)*(1-a)+up(.30,1.38,.30)*a
    for sd,h in((-1,hR),(1,hL)):
        sh=up(sd*.21,1.26,0);el,ha=two(sh,h,.27,.27,(sd*.8,-.6,-.4));v=ha-el;v/=np.linalg.norm(v)
        P+=[(cap(sh,el,.075,.08),'blue',dict(g=60+sd,tex=lambda p,n:.1*np.sin(p[:,1]*45))),(cap(el,ha-v*.05,.07,.105),'blue',dict(g=60+sd,tex=lambda p,n,hh=ha,vv=v:(.1*np.sin(p[:,0]*50),((p-hh)@vv)>-.03,'gold'))),(ell(ha+v*.03,(.048,)*3),'skin',dict(g=63+sd))]
        if sd<0:hR=ha+v*.03
        else:hL=ha+v*.03
    dr=np.array([-.04,1,.05])*(1-a)+np.array([.02,.42,.95])*a;dr/=np.linalg.norm(dr);sd=np.cross(dr,[0,0,1.]);sd/=np.linalg.norm(sd)+1e-9;top=hR+dr*.62
    st=[hR-dr*(.92-.45*a)+0*sd,hR-dr*.45*(1-.4*a)+sd*.015,hR,hR+dr*.35-sd*.015,top];P+=curve(st,.022,'wood',50,tex=lambda p,n:.18*np.sin(p[:,1]*60+p[:,2]*30))
    for q_ in(-1,1):P+=curve([top,top+sd*q_*.085+dr*.05,top+sd*q_*.105+dr*.14,top+sd*q_*.05+dr*.225],lambda u:.022-.008*u,'wood',51)
    c=top+dr*.135;P.append((lambda p:(abs((p-c)@sd)/.8+abs((p-c)@dr)/1.35+abs((p-c)@np.cross(sd,dr))/.8-.068*(1+.18*a))*.55,'arc',dict(em=.62+.3*a,g=53)));return P
def hunter(t=0,walk=0,at=None,breath=0):
    s=np.sin(t);b=breath*.012;f=lambda x,y:0. if at is None else np.interp(at,x,y);a=f([0,.16,.80,1],[.35,1,1,.1]);pull=f([0,.30,.32,.56,.615,.625,1],[0,0,.08,1,1,0,0]);quiv=f([0,.06,.16,.30],[.3,.8,1,0]);loose=f([0,.615,.63,.75,1],[0,0,1,.8,0]);P=[];up=lambda x,y,z:np.array([x,y+b,z+.09*(y-.8)])
    legs(P,t,walk,.83,'leather','rust',wide=.095)
    P+=[(ell(up(0,1.15,0),(.195,.21,.145)),'leather',dict(g=20,tex=lambda p,n:np.where((abs(p[:,0])<.012),-.35,0)+np.where((abs(abs(p[:,0])-.03)<.012)&((p[:,1]*22)%1<.35),.3,0)+np.where(p[:,1]%.09<.012,-.2,0))),(cone(.62,.98,.245,.165,sq=.85,fold=.02,n=7,ph=1+s*walk*.6),'green',dict(g=21,tex=lambda p,n:(.14*np.sin(np.arctan2(p[:,0],p[:,2])*8),p[:,1]<.65,'leather'))),(tor(up(0,.93,0),.17,.03,(1,1,.85)),'rust',dict(g=22,sp=.3)),(box(up(0,.93,.15),(.036,.032,.02),.01),'gold',dict(g=23,sp=.8)),(ell(up(.16,.87,.08),(.05,.07,.05)),'rust',dict(g=24)),(ell(up(-.15,.87,.1),(.045,.06,.045)),'rust',dict(g=24)),(cap(up(-.17,1.33,.07),up(.16,1.0,.12),.021),'rust',dict(g=25))]
    capeP(P,'green',1.36+b,.17,.80,t,walk)
    qa,qb=up(-.10,.98,-.20),up(.15,1.40,-.21);dq=(qb-qa)/np.linalg.norm(qb-qa);P.append((cap(qa,qb,.062,.07),'rust',dict(g=31,tex=lambda p,n:np.where(((p-qa)@dq*13)%1<.25,.25,0))))
    for i,(x,z) in enumerate(((-.03,0),(.03,.02),(0,-.035),(.02,-.02))):o=np.array([x,0,z]);P+=[(cap(qb+o,qb+o+dq*.13,.007),'wood',dict(g=32)),(ell(qb+o+dq*.15,(.017,.04,.017)),'red' if i%2 else 'hair',dict(g=33+i))]
    P.append((cone(1.18+b,1.42+b,.245,.11,sq=.85,fold=.02,n=6),'green',dict(g=39,tex=lambda p,n:(-.05+.14*np.sin(np.arctan2(p[:,0],p[:,2])*6),p[:,1]<1.205+b,'gold'))))
    hc=up(0,1.52,.03);HM=rx(-.25);q=lambda p:(p-hc)@HM
    def hood(p):
        v=q(p);o=ell((0,.02,-.025),(.158,.172,.168))(v);o=np.minimum(o,cap((0,.12,-.10),(0,.10,-.22),.07,.02)(v));return np.maximum(o,-ell((0,-.015,.12),(.102,.125,.13))(v))
    P+=[(hood,'green',dict(g=40,tex=lambda p,n:.13*np.sin(q(p)[:,1]*32+q(p)[:,2]*24)+np.where(q(p)[:,2]>.075,.2,0))),(lambda p:ell((0,0,.0),(.10,.125,.112))(q(p)),'skin',dict(g=41,tex=lambda p,n:(-.12-np.where(q(p)[:,1]>.055,.25,0),q(p)[:,1]<-.022,'red')))]
    for x in(-.04,.04):P.append((ell(hc+HM@np.array([x,.018,.102]),(.019,.013,.016)),'slime',dict(em=.75,g=42)))
    tw=a*.5;aim=np.array([.0,0,1.]);hL=up(.43,1.0,.16+s*.10*walk)*(1-a)+up(.08,1.38,.50+.06*loose)*a
    shR=up(-.215,1.27,0);shL=up(.215,1.27,0);el,hL=two(shL,hL,.28,.28,(.8,-.5,-.4));P+=[(cap(shL,el,.062,.052),'leather',dict(g=61)),(cap(el,hL,.055,.045),'rust',dict(g=62,tex=lambda p,n:np.where((p[:,1]*22+p[:,2]*22)%1<.25,.25,0))),(ell(hL,(.05,)*3),'leather',dict(g=63))]
    bd=np.array([.95,-.10,.45])*(1-a)+np.array([-.02,.0,1])*a;BP,m=bow(hL,bd,pull,big=1.16,roll=.42*a+.12);P+=BP
    hR=up(-.27,.92,.10-s*.2*walk)*(1-a)+m*a;hR=hR*(1-quiv)+up(-.12,1.60,-.14)*quiv;hR=hR*(1-loose)+up(-.34,1.42,-.20)*loose;el,hR=two(shR,hR,.28,.28,(-.9,.1,-.7));P+=[(cap(shR,el,.062,.052),'leather',dict(g=64)),(cap(el,hR,.055,.045),'rust',dict(g=65)),(ell(hR,(.05,)*3),'leather',dict(g=66)),(ell(shL+[.02,.03,0],(.10,.07,.10)),'rust',dict(g=67,sp=.3,tex=lambda p,n:np.where(p[:,1]%.05<.012,.2,0)))];return P
def drop(P,sw_g=(50,51,52,53)):return [p for p in P if p[2].get('g',0) not in sw_g]
def archer(t=0,walk=0,at=0.):
    P=drop([p for p in skeleton(t,walk,0) if not(59<=p[2]['g']<=70)]);s=np.sin(t);lean=.14;up=lambda x,y,z:np.array([x,y,z+lean*(y-.8)]);a=min(1,at*2) if at<=.6 else max(0,1-(at-.6)*2.2);pull=min(1,at/.55) if at<=.6 else 0
    hc=up(0,1.53,.05);HM=rx(-.36);q=lambda p:(p-hc)@HM
    P+=[(lambda p:np.maximum(ell((0,.03,-.03),(.152,.165,.168))(q(p)),-ell((0,-.02,.12),(.108,.125,.13))(q(p))),'crim',dict(g=43,tex=lambda p,n:.1+.15*np.sin(q(p)[:,1]*35))),(cone(1.2,1.42,.23,.12,sq=.85,fold=.025,n=6,c=(0,.06)),'crim',dict(g=44,tex=lambda p,n:.1+.15*np.sin(np.arctan2(p[:,0],p[:,2])*6)))]
    capeP(P,'crim',1.33,.15,.55,t,walk,tone=.1,back=-.06)
    shL,shR=up(.2,1.32,0),up(-.2,1.32,0);hL=up(.26,.98,.2)*(1-a)+up(.08,1.36,.55)*a;el,hL=two(shL,hL,.28,.28,(.8,-.4,-.4));B='bone';P+=[(cap(shL,el,.03,.024),B,dict(g=60)),(cap(el,hL,.024,.02),B,dict(g=61)),(ell(hL,(.043,)*3),B,dict(g=62))]
    BP,m=bow(hL,np.array([.95,-.1,.45])*(1-a)+np.array([0,0,1.])*a,pull,mat='rust',roll=.35*a);P+=BP;hR=up(-.26,.92,.08)*(1-a)+(m if pull>.05 else up(-.2,1.36,.05))*a;el,hR=two(shR,hR,.28,.28,(-.9,.1,-.6));P+=[(cap(shR,el,.03,.024),B,dict(g=63)),(cap(el,hR,.024,.02),B,dict(g=64)),(ell(hR,(.043,)*3),B,dict(g=65))];return P
def minne(cls):
    def f(t=0,walk=0,at=0.):
        if cls=='hunter':P=archer(t,walk,at);return [(a,'green' if m=='crim' else 'wood' if m=='rust' else m,o) for a,m,o in P]
        P=skeleton(t,walk,at);H=chars.warrior(t,walk) if cls=='warrior' else wizard(t,walk)
        P=[p for p in P if p[2]['g'] not in((30,) if cls=='warrior' else(30,50,51,52,53))]
        if cls=='warrior':
            P=[(a,'gold' if m=='leather' else m,o) for a,m,o in P];P+=[p for p in H if p[2]['g'] in(30,31,43)]
            up=lambda x,y,z:np.array([x,y,z+.14*(y-.8)]);hc=up(0,1.53,.05);HM=rx(-.36);P.append((lambda p:np.maximum(ell((0,.03,-.01),(.135,.15,.15))((p-hc)@HM),.055-((p-hc)@HM)[:,1]),'steel',dict(sp=1,g=45,tex=lambda p,n:(0*p[:,0],((p-hc)@HM)[:,1]<.085,'gold'))));P.append((ell(up(.22,1.33,0),(.12,.075,.13)),'steel',dict(sp=.8,g=72)))
        else:
            P+=[p for p in H if p[2]['g'] in(45,46)];s=np.sin(t);a=min(1,at*2) if at<=.6 else max(0,1-(at-.6)*2.2);P+=[(inter(cone(.25,.92,.27,.16,sq=.85,fold=.03,n=6,ph=s*walk),lambda p:.3+.12*np.sin(p[:,0]*27)-p[:,1]),'blue',dict(g=30,tex=lambda p,n:.15*np.sin(np.arctan2(p[:,0],p[:,2])*7)))]
            ha=[p for p in P if p[2]['g']==68];h=np.array([-.32,1.02+.42*at,.27]);dr=np.array([-.05,1,.1+.5*a]);dr/=np.linalg.norm(dr);P.append((cap(h-dr*(.95-.3*a),h+dr*.6,.022),'wood',dict(g=50)));P.append((ell(h+dr*.7,(.06,.09,.06)),'arc',dict(em=.6+.3*a,g=51)))
        return P
    return f
def drowned(t=0,walk=0,at=0.):
    s=np.sin(t);P=[];sw=.04*s*walk;a=np.interp(at,[0,.5,.62,.8,1],[0,1,1,-.45,0]);up=lambda x,y,z:np.array([x+sw*(y),y,z+.28*max(y-.7,0)+(-.05*a if a>0 else -.25*a)*max(y-.5,0)]);D_='drown';sp_=lambda p,n:np.where((np.sin(p[:,0]*39+3)*np.sin(p[:,1]*43)*np.sin(p[:,2]*37))>.35,-.22,0)+np.where((np.sin(p[:,0]*61)*np.sin(p[:,1]*57+1))>.8,.18,0)
    for sd,ph in((-1,1),(1,-1)):
        f=np.array([sd*.2,.06+max(0,walk*ph*np.cos(t))*.08,ph*s*.18*walk]);P+=[(cap((sd*.15,.55,0),f+[0,.05,0],.135,.10),'rust',dict(g=1+sd,tex=lambda p,n:np.where(p[:,1]<.2,-.3,0)+.12*np.sin(p[:,0]*50))),(ell(f+[0,0,.05],(.09,.06,.15)),D_,dict(g=4+sd))]
    P+=[(ell(up(0,.86,.05),(.33,.37,.29)),D_,dict(g=20,tex=sp_,sp=.5)),(ell(up(0,1.16,.0),(.30,.19,.21)),D_,dict(g=20,tex=sp_,sp=.4))]
    for j,y in enumerate((.70,.92)):
        c=up(0,y,.05);P.append((lambda p,c=c,j=j:np.hypot(np.hypot((p-c)[:,0],(p-c)[:,2]*1.12)-.325,(p-c)[:,1]-.10*(p-c)[:,0]*(1-2*j))-.026,'wood',dict(g=22+j,tex=lambda p,n:np.where((np.arctan2(p[:,0],p[:,2])*11)%1<.35,-.3,.15))))
    for i in range(7):
        x=-.24+.08*i;l=.28+.17*abs(np.sin(i*2.3));P.append((cap(up(x,1.24,.16-abs(x)*.5),up(x+.03*np.sin(t+i),1.24-l,.31-abs(x)*.6),.028,.012),'moss',dict(g=25+i,tex=lambda p,n:.1+.15*np.sin(p[:,1]*50))))
    hc=up(0,1.37,.12);HM=rx(-.25);q=lambda p:(p-hc)@HM
    P+=[(lambda p:np.maximum(ell((0,0,0),(.145,.155,.145))(q(p)),-ell((0,-.075,.135),(.075,.045,.07))(q(p))),D_,dict(g=40,sp=.5,tex=sp_)),(ell(hc+HM@np.array([0,-.065,.05]),(.07,.05,.06)),'dark',dict(g=41))]
    for x,r in((-.058,.034),(.06,.026)):P.append((ell(hc+HM@np.array([x,.03,.125]),(r,r,.025)),'slime',dict(em=.7,g=42)))
    for i,x in enumerate((-.12,-.05,.03,.11)):P.append((cap(hc+[x,.12,0],hc+[x*1.5+.02*np.sin(t+i),-.14,.02-.03*i],.034,.012),'moss',dict(g=43+i)))
    for sd in(-1,1):
        sh=up(sd*.28,1.18,0);h=sh+np.array([sd*.12,-.58+(.95*a if a>0 else -.05*a),.22+.12*a*(a>0)-.55*min(a,0)-sd*s*.12*walk]);el,ha=two(sh,h,.36,.34,(sd*.8,-.3,-.5));P+=[(cap(sh,el,.115,.085),D_,dict(g=60+sd,tex=sp_)),(cap(el,ha,.08,.10),D_,dict(g=60+sd,tex=sp_)),(ell(ha,(.10,.105,.10)),D_,dict(g=63+sd,tex=sp_))]+[(cap(ha+[.05*k,-.05,.03],ha+[.07*k,-.16,.08],.026,.012),'bone',dict(g=66+sd)) for k in(-1,0,1)]
    P+=[(ell(up(.2,1.32,-.02),(.07,.06,.07)),'bone',dict(g=70,tex=lambda p,n:.25*np.sin(p[:,1]*90))),(ell(up(.27,1.25,.04),(.045,)*3),'bone',dict(g=71))];return P
def ghost(t=0,walk=0,at=0.):
    s=np.sin(t);P=[];a=np.interp(at,[0,.55,.65,.85,1],[0,1,1,.6,0]);ln_=.12+.25*walk*.5+.3*(at>.6)*(at<.9);y0=.10+.03*s;up=lambda x,y,z:np.array([x,y+y0,z+ln_*(y-.8)]);G_='ghost'
    def shroud(p):
        y=p[:,1]-y0;h=np.clip((y-.02)/1.2,0,1);z=p[:,2]-ln_*(y-.8);an=np.arctan2(p[:,0],z);r=np.hypot(p[:,0],z*1.15);R1=.30-.12*h+.035*(1-h)*np.sin(an*7+t)+.02*np.sin(an*13-t*2)*(1-h);hem=.18+.16*np.sin(an*3+1)+.09*np.sin(an*8+t);return np.maximum(np.maximum(abs(r-R1)-.016,y-1.28),hem-y)*.6
    P+=[(shroud,G_,dict(g=20,tex=lambda p,n:-.05+.22*np.sin(np.arctan2(p[:,0],p[:,2])*7+t)-.55*np.clip(.55-p[:,1],0,1))),(ell(up(0,1.18,0),(.21,.17,.15)),G_,dict(g=20)),(cone(.5+y0,1.2+y0,.05,.14),'dark',dict(g=21))]
    hc=up(0,1.42,.05);HM=rx(-.3);q=lambda p:(p-hc)@HM
    P+=[(lambda p:np.maximum(np.minimum(ell((0,.02,-.02),(.165,.19,.175))(q(p)),cap((0,.13,-.1),(0,.10,-.27),.075,.012)(q(p))),-ell((0,-.02,.12),(.112,.135,.14))(q(p))),G_,dict(g=40,tex=lambda p,n:.15*np.sin(q(p)[:,1]*30+q(p)[:,2]*20)+.05)),(lambda p:ell((0,0,0),(.105,.125,.10))(q(p)),'dark',dict(g=41)),(lambda p:ell((0,-.01,.03),(.082,.105,.075))(q(p)),'bone',dict(g=42,tex=lambda p,n:(-.35-.3*((q(p)[:,1]<-.06)&((q(p)[:,0]*38+.5)%1<.35)),(np.hypot(abs(q(p)[:,0])-.036,q(p)[:,1]-.012)<.03),'dark')))]
    for x in(-.036,.036):P.append((ell(hc+HM@np.array([x,.01,.095]),(.017,.017,.016)),'arc',dict(em=.8,g=43)))
    for sd in(-1,1):
        sh=up(sd*.19,1.24,0);h=up(sd*(.24+.05*a),.98+.42*a-(.25 if .6<at<.9 else 0),.30+.12*a+(.22 if .6<at<.9 else 0));el,ha=two(sh,h,.28,.30,(sd*.8,-.4,-.4));P+=[(cap(sh,el,.075,.085),G_,dict(g=60+sd,tex=lambda p,n:.12*np.sin(p[:,1]*45))),(cap(el,el+(ha-el)*.75,.075,.10),G_,dict(g=60+sd,tex=lambda p,n:.12*np.sin(p[:,1]*45))),(ell(ha,(.035,)*3),'bone',dict(g=63+sd))]+[(cap(ha,ha+np.array([.035*k,-.02,.12]),.014,.007),'bone',dict(g=66+sd)) for k in(-1,0,1)]
    return P
def warden(t=0,walk=0,at=0.):
    P=drop(skeleton(t,walk,at));s=np.sin(t);lean=.14+.1*at;up=lambda x,y,z:np.array([x,y,z+lean*(y-.8)]);hc=up(0,1.53,.05);HM=rx(-.36);q=lambda p:(p-hc)@HM
    ax=lambda p,n:np.where((np.sin(p[:,0]*61+p[:,1]*41)*np.sin(p[:,1]*63))>.75,-.2,0)
    P=[p for p in P if p[2]['g']!=30]
    P+=[(lambda p:np.maximum(ell((0,.035,-.01),(.14,.155,.155))(q(p)),.045-q(p)[:,1]),'bronze',dict(sp=.8,g=45,tex=lambda p,n:np.where(abs(q(p)[:,1]-.065)<.015,.3,0)+np.where(abs(q(p)[:,0])<.015,.25,0)))]
    for sd in(-1,1):P+=curve([hc+HM@np.array(v) for v in((sd*.12,.07,0),(sd*.22,.10,.0),(sd*.27,.20,.02),(sd*.24,.31,.05))],lambda u:.042*(1-u)+.008,'bone',46+sd);P+=[(ell(up(sd*.24,1.36,0),(.135,.085,.14)),'bronze',dict(sp=.7,g=72+sd,tex=lambda p,n:ax(p,n)+np.where(p[:,1]<1.33,.25,0)))]
    P+=[(ell(up(0,1.0,.02),(.15,.10,.13)),'bronze',dict(g=31,sp=.5,tex=ax)),(cone(.38,.88,.25,.17,sq=.82,fold=.03,n=6,ph=s*walk,wall=.014),'purple',dict(g=30,tex=lambda p,n:(.15*np.sin(np.arctan2(p[:,0],p[:,2])*7),p[:,1]<.42,'gold')))]
    capeP(P,'purple',1.36,.18,.85,t,walk,g=32,back=-.10)
    k=up(0,1.10,.19);P+=[(lambda p:np.hypot(np.hypot((p-k)[:,0],(p-k)[:,1])-.05,(p-k)[:,2])-.018,'fire',dict(em=.72,g=74)),(cap(k-[0,.05,0],k-[0,.2,0],.017),'fire',dict(em=.72,g=74)),(box(k+[.03,-.185,0],(.035,.014,.014)),'fire',dict(em=.72,g=74)),(box(k+[.025,-.145,0],(.028,.013,.014)),'fire',dict(em=.72,g=74))]
    sh=up(-.2,1.32,0);h=sh+np.array([-.12,-.30+.42*at,.22-.05*at+.05*s*walk]);dr=np.array([-.12,.75+.4*at,.65-.9*at]);dr/=np.linalg.norm(dr);sd=np.cross(dr,[1.,0,0]);sd/=np.linalg.norm(sd);c=h+dr*.62
    P.append((cap(h-dr*.45,h+dr*.75,.024),'wood',dict(g=50)))
    P.append((lambda p:np.maximum(np.maximum(abs((p-c)@np.cross(dr,sd))-.02,np.hypot((p-c)@sd-0,(p-c)@dr)-.24),.10*0+.13-np.hypot(abs((p-c)@dr)-.24,((p-c)@sd)*.8))*.8,'steel',dict(sp=.8,g=51,tex=lambda p,n:np.where(np.hypot((p-c)@sd,(p-c)@dr)>.205,.3,0)+ax(p,n))));return P
def boss(t=0,walk=0,at=0.,kind=0):
    s=np.sin(t);a=np.interp(at,[0,.55,.62,.75,.85,1],[0,1,1,-.3,-.2,0]);P=[];up=lambda x,y,z:np.array([x,y,z+(.16-.12*max(a,0)+.25*max(-a,0))*(y-.7)])
    legsm=[];tat=lambda p,n:.2*np.sin(np.arctan2(p[:,0],p[:,2])*11+s*walk)-np.where((np.sin(p[:,0]*37)*np.sin(p[:,1]*41))>.8,.18,0)
    def robe(p):
        y=p[:,1];h=np.clip(y/1.15,0,1);an=np.arctan2(p[:,0],p[:,2]-.02);z=p[:,2]-.1*(y-.7)*(y>.7);r=np.hypot(p[:,0],z*1.1);R1=.40-.20*h+.035*(1-h)*np.sin(an*9+s*walk);return np.maximum(np.maximum(abs(r-R1)-.016,y-1.15),.03+.05*np.sin(an*13)+.03*np.sin(an*5)-y)*.62
    P+=[(robe,'crim',dict(g=20,tex=lambda p,n:(tat(p,n)+.08,(p[:,1]<.17)&(p[:,1]>.12),'bronze'))),(cone(0.02,1.1,.10,.12),'dark',dict(g=21)),(inter(cone(.10,1.05,.40,.215,sq=.95,wall=.02),box((0,.6,.4),(.085,.62,.4))),'red',dict(g=22,tex=lambda p,n:(np.where(abs(abs(p[:,0])-.07)<.013,.35,-.02),(np.hypot(p[:,0],((p[:,1]*4)%1-.5)*.25)<.035),'gold')))]
    for j,(y,r) in enumerate(((1.36,.15),(1.285,.175),(1.21,.18),(1.135,.165))):
        c=up(0,y,0);P.append((lambda p,c=c,r=r:np.hypot(np.hypot((p-c)[:,0],(p-c)[:,2]*1.25)-r,(p-c)[:,1]+(p-c)[:,2]*.35)-.020,'bone',dict(g=24+j)))
    P+=[(cap(up(0,1.0,-.02),up(0,1.45,-.02),.036),'bone',dict(g=28)),(ell(up(0,1.24,0),(.12,.15,.09)),'dark',dict(g=29)),(ell(up(0,1.24,.06),(.05,.06,.04)),'fire',dict(em=.6+.1*np.sin(t*2),g=23))]
    P.append((cone(1.36,1.52,.27,.13,sq=.8,fold=.025,n=7,c=(0,.10)),'crim',dict(g=31,tex=lambda p,n:(tat(p,n)+.1,p[:,1]<1.385,'bronze'))));capeP(P,'crim',1.46,.22,1.30,t,walk*.6,tone=.08,back=-.08)
    hc=up(0,1.62,.06);HM=rx(-.34);q=lambda p:(p-hc)@HM
    for f,m,o in skeleton():
        if o['g'] in(40,41,42):P.append((lambda p,f=f:f(p-hc+[0,1.53,.1522]),m,dict(o,**({'tex':(lambda T:lambda p,n:T(p-hc+[0,1.53,.1522],n))(o['tex'])} if 'tex' in o else {}))))
    BT=HM@rx(-.12)@rz(.13+.05*s*walk);bc=hc+HM@np.array([0,.055,-.02]);v=lambda p:(p-bc)@BT
    def bell(p):k=v(p);y=k[:,1];r=np.hypot(k[:,0],k[:,2]);h=np.clip(y/.30,0,1);R1=.225-.085*h**.55-.03*h**6*3;crackd=np.maximum(abs(k[:,0]-.06-.03*np.sin(y*40))-.008,y-.17)+(k[:,2]<0)*.5;return np.maximum(np.maximum(np.maximum(r-R1,-(r-R1+.035)*(y<.24)-1*(y>=.24)),np.maximum(-y,y-.31)),-crackd)*.6
    P+=[(bell,'bronze',dict(sp=1,g=45,tex=lambda p,n:np.where(v(p)[:,1]<.035,.25,0)+np.where(abs(v(p)[:,1]-.07)<.008,-.35,0)+np.where(abs(v(p)[:,1]-.20)<.012,.25,0)-np.where((np.sin(v(p)[:,0]*51)*np.sin(v(p)[:,1]*47+1))>.8,.2,0))),(lambda p:np.hypot(np.hypot(v(p)[:,0],v(p)[:,1]-.34)-.04,v(p)[:,2])-.014,'bronze',dict(g=46))]
    hR=up(-.36,1.10,.24)*(1-abs(a))+(up(-.22,1.86,-.02)*a if a>0 else up(-.10,.80,.60)*-a);hL=up(.36,1.02,.22)*(1-abs(a))+(up(.05,1.72,.05)*a if a>0 else up(.10,.88,.42)*-a)
    for sd,h in((-1,hR),(1,hL)):
        sh=up(sd*.25,1.42,0);el,ha=two(sh,h,.36,.36,(sd*.9,-.4,-.4));w_=ha-el;w_/=np.linalg.norm(w_);P+=[(cap(sh,el,.10,.09),'crim',dict(g=60+sd,tex=lambda p,n:.18*np.sin(p[:,1]*40)+.08)),(cap(el,el+(ha-el)*.7,.085,.125),'crim',dict(g=60+sd,tex=lambda p,n,e=el,l=np.linalg.norm(ha-el)*.7,w_=w_:(.18*np.sin(p[:,1]*40)+.08,((p-e)@w_)>l+.03,'bronze'))),(ell(ha,(.055,)*3),'bone',dict(g=63+sd)),(ell(sh+[sd*.02,.05,0],(.14,.08,.14)),'bronze',dict(g=66+sd,sp=.7,tex=lambda p,n:np.where((p[:,0]*17)%1<.25,-.3,0)))]
        if sd<0:hR=ha
    dr=(np.array([-.1,.95,.3])*(1-abs(a))+(np.array([.2,.75,-.75])*a if a>0 else np.array([.15,-.30,1.])*-a));dr/=np.linalg.norm(dr);top=hR+dr*.72;P+=[(cap(hR-dr*.55,top,.028),'wood',dict(g=50,tex=lambda p,n:.2*np.sin(p[:,1]*50)))]
    sd_=np.cross(dr,[1.,0,0]);sd_/=np.linalg.norm(sd_)+1e-9;hx=np.cross(dr,sd_)
    def hammer(p):k=p-top;y=k@sd_;r=np.hypot(k@dr,k@hx);return np.maximum(r-(.12+.055*abs(y/.2)**2.5),abs(y)-.21)*.75
    P.append((hammer,'bronze',dict(g=51,sp=.9,tex=lambda p,n:np.where(abs(abs((p-top)@sd_)-.17)<.014,-.35,0)+np.where(abs((p-top)@sd_)<.03,.25,0))))
    for i in range(6):P.append((lambda p,c=up(-.20+.08*i,1.36-.05*i-.03*np.sin(i*.6),.22+.015*(3-abs(i-2.5))):np.hypot(np.hypot((p-c)[:,0]*.8,(p-c)[:,1])-.028,(p-c)[:,2])-.013,'steel',dict(g=80+i)))
    return P
HEAD=[(f,m,o) for f,m,o in skeleton() if o['g'] in(40,41,42)]
def skullat(c,HM=None,k=1.,g=40):
    """Hodeskallen fra skjelettet, flyttet til c, vridd med HM og ganget med k."""
    c=np.array(c,float);HM=np.eye(3) if HM is None else HM;b=np.array([0,1.53,.1522]);w=lambda p:((p-c)@HM)/k@rx(-.36).T+b
    return [(lambda p,f=f:f(w(p))*k,m,dict(o,g=o['g']-40+g,**({'tex':(lambda T:lambda p,n:T(w(p),n))(o['tex'])} if 'tex' in o else {}))) for f,m,o in HEAD]
def ghoul(t=0,walk=0,at=0.):
    """Gravgast: tynn, krumbøyd og rask, med lange armer som griper."""
    s=np.sin(t);P=[];a=np.interp(at,[0,.5,.62,.8,1],[0,1,1,-1,0]);lean=.62-.25*max(a,0);up=lambda x,y,z:np.array([x,y-.06,z+lean*(y-.8)]);D_='drown'
    sp_=lambda p,n:np.where((np.sin(p[:,0]*43+3)*np.sin(p[:,1]*39)*np.sin(p[:,2]*41))>.3,-.25,.02);wound=lambda p,n:(sp_(p,n),(np.sin(p[:,0]*17+1)*np.sin(p[:,1]*19+2)*np.sin(p[:,2]*15+1))>.45,'blood')
    for sd,ph in((-1,1),(1,-1)):
        ly,fz=gait(t,walk,ph,.33,.2);f=np.array([sd*.15,.05+ly,fz+.10*sd*(1-walk)]);h=np.array([sd*.10,.74,-.02]);kn,an=two(h,f+[0,.05,0],.38,.38,(sd*.3,0,1))
        P+=[(cap(h,kn,.082,.06),'leather',dict(g=1+sd,tex=lambda p,n:.12*np.sin(p[:,1]*50))),(cap(kn,an,.048,.036),D_,dict(g=4+sd,tex=wound)),(ell(f+[0,-.01,.05],(.05,.04,.13)),D_,dict(g=7+sd,tex=sp_))]
    P+=[(cone(.50,.80,.17,.13,sq=.85,fold=.03,n=6,ph=s),'leather',dict(g=20,tex=lambda p,n:.15*np.sin(np.arctan2(p[:,0],p[:,2])*7))),(cap(up(0,.84,0),up(0,1.04,.0),.105,.13),D_,dict(g=21,tex=wound)),(ell(up(0,1.16,.0),(.20,.17,.14)),D_,dict(g=21,tex=lambda p,n:(sp_(p,n)[0] if 0 else sp_(p,n)-np.where((p[:,1]*17)%1<.3,.22,0))))]
    for i in range(5):P.append((ell(up(0,.92+.085*i,-.135+.01*i),(.028,.032,.03)),'bone',dict(g=24+i)))
    hc=up(0,1.42,.10);HM=rx(-.15+.35*max(a,0));q=lambda p:(p-hc)@HM
    P+=[(cap(up(0,1.26,.02),hc,.055),D_,dict(g=30)),(lambda p:np.maximum(np.minimum(ell((0,.02,0),(.112,.125,.13))(q(p)),box((0,-.09,.05),(.055,.05,.05),.03)(q(p))),-ell((0,-.085,.12),(.045,.04+.02*abs(a),.05))(q(p))),D_,dict(g=40,tex=lambda p,n:(sp_(p,n)+.08-np.where(np.hypot(abs(q(p)[:,0])-.045,q(p)[:,1]-.01)<.035,.35,0),(q(p)[:,1]<-.05)&(q(p)[:,2]>.05),'blood'))),(ell(hc+HM@np.array([0,-.085,.06]),(.05,.045,.045)),'dark',dict(g=41))]
    for x in(-.045,.045):P.append((ell(hc+HM@np.array([x,.01,.112]),(.02,.017,.02)),'slime',dict(em=.6,g=42)))
    for sd in(-1,1):
        sh=up(sd*.20,1.24,0);h=np.array([sd*(.20-.10*max(-a,0)),.62+.62*max(a,0)+.25*max(-a,0),.42+.02*a+.50*max(-a,0)-sd*s*.22*walk]);el,ha=two(sh,h,.36,.36,(sd*.9,.1,-.7))
        P+=[(ell(sh,(.07,.065,.07)),D_,dict(g=60+sd,tex=wound)),(cap(sh,el,.052,.04),D_,dict(g=60+sd,tex=sp_)),(cap(el,ha,.042,.036),D_,dict(g=63+sd,tex=wound)),(ell(ha,(.05,.05,.05)),D_,dict(g=66+sd))]+[(cap(ha+[.035*k,-.01,.02],ha+[.05*k,-.05,.13],.017,.006),'bone',dict(g=69+sd)) for k in(-1,0,1)]
    return P
def cultist(t=0,walk=0,at=0.):
    """Gravkaller: kappe, hette, hodeskalle og stav med ild."""
    b=np.interp(at,[0,.5,.62,.8,1],[0,.45,.5,.7,1]);sw={'blue':'crim','purple':'dark','gold':'bronze','arc':'fire','skin':'bone','leather':'rust'}
    P=[(f,sw.get(m,m),dict(o,**({'tex':(lambda T:lambda p,n:(lambda r:(r[0],r[1],sw.get(r[2],r[2])) if isinstance(r,tuple) else r)(T(p,n)))(o['tex'])} if 'tex' in o else {}))) for f,m,o in wizard(t,walk,b) if o['g'] not in(40,41,42,43,44,45,46)]
    hc=np.array([0,1.50,.065]);HM=rx(-.25);q=lambda p:(p-hc)@HM
    P+=[(lambda p:np.maximum(np.minimum(ell((0,.03,-.02),(.165,.185,.18))(q(p)),cap((0,.14,-.10),(0,.13,-.27),.08,.014)(q(p))),-ell((0,-.02,.13),(.115,.145,.14))(q(p))),'crim',dict(g=45,tex=lambda p,n:(.08+.14*np.sin(q(p)[:,1]*30+q(p)[:,2]*22),abs(q(p)[:,2]-.075)<.016,'bronze')))]+skullat(hc+[0,-.01,.0],HM,.93)
    return P
def guard(t=0,walk=0,at=0.):
    """Gravvakt: skjelett med hjelm og stort tårnskjold."""
    P=[p for p in skeleton(t,walk,at) if p[2]['g'] not in(61,64,67,70)];s=np.sin(t);up=lambda x,y,z:np.array([x,y,z+.14*(y-.8)]);hc=up(0,1.53,.05);HM=rx(-.36);q=lambda p:(p-hc)@HM
    P+=[(lambda p:np.maximum(np.maximum(ell((0,.03,-.01),(.145,.16,.16))(q(p)),.03-q(p)[:,1]),-box((0,.03,.15),(.09,.02,.08))(q(p))),'iron',dict(sp=.8,g=45,tex=lambda p,n:np.where(abs(q(p)[:,0])<.018,.35,.08))),(box(hc+HM@np.array([0,-.01,.145]),(.016,.07,.014)),'iron',dict(sp=.6,g=46))]
    for sd in(-1,1):P.append((ell(up(sd*.22,1.35,0),(.115,.07,.12)),'iron',dict(sp=.7,g=72+sd,tex=lambda p,n:np.where(p[:,1]<1.335,.2,0))))
    a=np.interp(at,[0,.4,.6,.85,1],[0,.3,1,.7,0]);sc=np.array([.10+.24*a,.80+.03*s*walk,.40-.16*a]);M=ry(.12+.75*a)
    def sh(p):k=(p-sc)@M;x=abs(k[:,0]);return np.maximum(np.maximum(x-.27,abs(k[:,2]+1.3*x*x)-.028),np.maximum(k[:,1]-.50-.10*np.cos(x*5.8),-k[:,1]-.46+x*.18))*.65
    def st(p,n):
        k=(p-sc)@M;x=abs(k[:,0]);y=k[:,1];rim=(x>.235)|(y>.47)|(y<-.40);cr=((x<.035)&(y>-.30)&(y<.38))|((abs(y-.14)<.035)&(x<.17));return np.where(rim,.15,0)+np.where(cr,.2,0)-np.where((np.sin(k[:,0]*51)*np.sin(y*37+1))>.8,.25,0),rim|cr,'bronze'
    P.append((sh,'iron',dict(sp=.5,g=90,tex=st)));el,ha=two(up(.2,1.32,0),sc+M@np.array([.02,.1,-.07]),.29,.29,(.8,-.3,-.6));P+=[(cap(up(.2,1.32,0),el,.03,.024),'bone',dict(g=61)),(cap(el,ha,.024,.02),'bone',dict(g=64))];return P
def skull(t=0,walk=0,at=0.):
    """Brennende hodeskalle som svever og kaster seg fram."""
    s=np.sin(t);a=np.interp(at,[0,.55,.65,.9,1],[0,1,1,.5,0]);c=np.array([0,1.05+.04*s,.0-.12*a*(at<.6)]);HM=rx(-.1+.35*a*(at<.6));P=skullat(c,HM,1.75);jaw=.10*a+.02
    P=[(((lambda p,f=f:f(p+[0,jaw,0])),m,dict(o,tex=(lambda T:lambda p,n:T(p+[0,jaw,0],n))(o['tex']))) if o['g']==41 else (f,m,o)) for f,m,o in P]
    for i in range(7):
        w=i*.9+t;h=.10+.09*((i*37%10)/10)+.05*np.sin(w);x=.17*np.sin(i*2.1);z=-.10-.12*((i*53%10)/10);P.append((cap(c+[x,.08+.03*(i%3),z],c+[x*1.2+.03*np.sin(w),.20+h,z-.16-.2*h],.085-.006*i,.012),'fire',dict(em=(.42,.62,.80,.95)[i%4],g=80+i)))
    return P
def dummy(t=0,walk=0,at=0.):
    """Øvingsdukke av halm på en stolpe."""
    st=lambda p,n:.10*np.sin(p[:,1]*70)+.12*np.sin(np.arctan2(p[:,0],p[:,2])*14+p[:,1]*20);rope=lambda y,r,g:(tor((0,y,0),r,.022,(1,1,.85)),'leather',dict(g=g))
    return [(box((0,.05,0),(.30,.05,.08),.01),'wood',dict(g=0)),(box((0,.05,0),(.08,.05,.30),.01),'wood',dict(g=0)),(cap((0,.05,0),(0,1.3,0),.05),'wood',dict(g=1,tex=lambda p,n:.15*np.sin(p[:,1]*30))),(ell((0,.98,0),(.21,.30,.17)),'gold',dict(g=2,tex=lambda p,n:st(p,n)-.12)),rope(.86,.20,3),rope(1.12,.185,4),
        (cap((-.46,1.18,0),(.46,1.18,0),.04),'wood',dict(g=5)),(cap((-.42,1.18,0),(-.16,1.18,0),.085,.10),'gold',dict(g=6,tex=lambda p,n:.15*np.sin(p[:,0]*70)-.12)),(cap((.16,1.18,0),(.42,1.18,0),.10,.085),'gold',dict(g=7,tex=lambda p,n:.15*np.sin(p[:,0]*70)-.12)),
        (ell((0,1.48,0),(.135,.155,.13)),'bone',dict(g=8,tex=lambda p,n:(-.18+.08*np.sin(p[:,1]*60+p[:,0]*20),((abs(abs(p[:,0])-.05)+abs(p[:,1]-1.51)<.022)|((abs(p[:,1]-1.43)<.009)&(abs(p[:,0])<.06)))&(p[:,2]>0),'dark'))),rope(1.345,.085,9),(lambda p:np.maximum(np.hypot(p[:,0],p[:,1]-.99)-.10,abs(p[:,2]-.165)-.02),'red',dict(g=10,tex=lambda p,n:np.where(np.hypot(p[:,0],p[:,1]-.99)<.045,.4,0)))]
def hold(P):return P
def crumble(P,k,seed=5):
    r=np.random.default_rng(seed);Q=[];grp={}
    for f,m,o in P:
        g=o['g']
        if g not in grp:grp[g]=(r.normal(0,1,3),r.uniform(.6,1.2),r.random())
        v,sp,h=grp[g];e=np.clip(k*1.35-h*.25,0,1)**1.4;y0=1.53 if g>=40 and g<50 else 1.15 if 20<=g<40 or g>=59 else .45;R_=rx(v[0]*1.3*e)@rz(v[1]*1.4*e);c=np.array([0,y0,.05]);t_=c+np.array([v[0]*.17*e,-(y0-.09-.06*h)*e,v[2]*.17*e])
        Q.append((lambda p,f=f,R_=R_,c=c,t_=t_:f((p-t_)@R_+c),m,dict(o,**({'tex':(lambda T,R_=R_,c=c,t_=t_:lambda p,n:T((p-t_)@R_+c,n))(o['tex'])} if 'tex' in o else {}))))
    return Q
def body(P,lean=0.,bob=0.,twist=0.,squash=1.):
    """Bøyer hele figuren uten å flytte føttene: lent framover, løftet i hofta, vridd oppover og presset sammen."""
    def q(p):
        y=p[:,1]/squash;y=y-bob*np.clip(y/.8,0,1);h=np.clip(y,0,1.7);z=p[:,2]-lean*h*(.35+.4*h);a=twist*np.clip((h-.3)/1.1,0,1);c,s=np.cos(a),np.sin(a);return np.stack([p[:,0]*c-z*s,y,p[:,0]*s+z*c],1)
    k=min(1,squash)/(1+abs(lean)*.75);return [(lambda p,f=f:f(q(p))*k,m,dict(o,**({'tex':(lambda T:lambda p,n:T(q(p),n))(o['tex'])} if 'tex' in o else {}))) for f,m,o in P]
