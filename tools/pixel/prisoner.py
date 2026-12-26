"""Figurene til The Endless Cells (sak 73). Eies av design.
prisoner: fangen, med sverd eller bue. false: fangen som later som. jailer: vakten med nøkkelen (Key Warden i fangevokterklær)."""
from cast import *
def filler(p,n):return .15*np.sin(p[:,0]*31+3*np.sin(p[:,1]*13))+np.where(np.sin(p[:,1]*47+p[:,0]*29)*np.sin(p[:,2]*37+p[:,1]*11)>.80,-.28,0)
LIN='ivory'
def lin(p,n):
    d=.12*np.sin(p[:,0]*31+3*np.sin(p[:,1]*13))+.12-.35*np.clip(.75-p[:,1],0,.4);return d+np.where(np.sin(p[:,1]*52+1.2*np.sin(p[:,0]*9))>.45,-.24,0)
def lenke(a,n,g,sving=0.,dr=(0,-1.,0)):
    """n ledd som henger fra a. Annethvert ledd er vridd en kvart gang."""
    P=[];d=np.array(dr,float);d/=np.linalg.norm(d);e0=np.cross(d,(0,0,1) if abs(d[2])<.7 else (1,0,0));e0/=np.linalg.norm(e0);e1=np.cross(d,e0)
    for i in range(n):
        c=np.array(a,float)+d*(.045+i*.062)+np.array([.03*np.sin(sving+i*.6)*i*.5,0,.03*np.cos(sving+i*.5)*i*.4]);v=e0 if i%2 else e1
        P.append((lambda p,c=c,v=np.array(v,float):np.hypot(np.hypot((p-c)@v,np.maximum(abs((p-c)@d)-.018,0))-.024,(p-c)@np.cross(v,d))-.0125,'steel',dict(g=g+i%2,sp=.6,tex=lambda p,n:.10+0*p[:,0])))
    return P
def hode(P,hc,HM,ond=0.,ned=0.):
    """Fillete hette. ond 0-1: huden blir til bein og øynene tar fyr. ned 0-1: hetta sklir av."""
    q=lambda p:(p-hc)@HM
    if ned<1:
        o=np.array([0,-.10*ned,-.13*ned]);hs=1-.25*ned
        P.append((lambda p:np.maximum(np.minimum(ell((0,.02,-.025),(.160*hs,.176*hs,.170))(q(p)-o),cap((0,.10,-.11),(.02,.03,-.24),.075,.02)(q(p)-o)),-ell((0,-.02,.13),(.106+.02*ned,.128,.135))(q(p)-o)),'fur',dict(g=40,tex=lambda p,n:(filler(p,n)+np.where(q(p)[:,2]>.075,.16,0),(abs(q(p)[:,0]-.09)<.045)&(abs(q(p)[:,1]-.10)<.04),'moss'))))
    P.append((cone(hc[1]-.23,hc[1]-.10,.195,.115,c=(hc[0]*1.,hc[2]-.045),sq=.9,fold=.03,n=7),'fur',dict(g=39,tex=lambda p,n:filler(p,n)-.05)))
    if ond<.5:
        P.append((lambda p:ell((0,0,0),(.102,.125,.112))(q(p)),'skin',dict(g=41,tex=lambda p,n:(-.16-np.where(q(p)[:,1]>.05,.2,0)-np.where(np.hypot(abs(q(p)[:,0])-.04,q(p)[:,1]-.012)<.030,.22,0),(q(p)[:,1]<-.050)&(q(p)[:,2]>-.02),'hair'))))
        P.append((ell(hc+HM@np.array([0,-.018,.112]),(.018,.028,.022)),'skin',dict(g=43)))
        for x in(-.04,.04):P.append((ell(hc+HM@np.array([x,.014,.100]),(.019,.013,.016)),'ghost' if ond<.25 else 'eye',dict(em=.6,g=42,tex=lambda p,n:.55+0*p[:,0])))
    else:
        P+=[(f,('bone' if m=='bone' else m),dict(o,tex=(lambda T:lambda p,n:(lambda r:(r[0]+.16,r[1],r[2]) if isinstance(r,tuple) else r+.16)(T(p,n)))(o['tex'])) if 'tex' in o else o) for f,m,o in skullat(hc+[0,.01,.02],HM,1.14)]
        P.append((ell(hc+HM@np.array([0,-.095,.10]),(.058,.040+.06*(ond-.5),.035)),'red',dict(g=47)))   # åpen kjeve
        for x in(-.046,.046):P.append((ell(hc+HM@np.array([x*1.1,.008,.135]),(.030,.022,.024)),'fire',dict(em=.75,g=48)))
def prisoner(t=0,walk=0,at=None,vap='sword',ond=0.,crouch=0.,ned=0.,look=0.,klo=0.):
    """vap: sword, bow eller '' (ingen). ond 0-1 går fra menneske til det som gjemte seg. klo er slaget til den falske."""
    s,c=np.sin(t),np.cos(t);P=[];a=0 if at is None else at;lean=.12+.30*crouch;dy=-.30*crouch
    up=lambda x,y,z:np.array([x,y+dy*np.clip(y/.8,0,1),z+lean*(y-.6)]);H='skin' if ond<.5 else 'bone';tn=1-.30*ond
    for sd,ph in((-1,1),(1,-1)):
        ly,fz=gait(t,walk,ph,.30,.18);f=np.array([sd*.115,.05+ly,fz+.07*sd*(1-min(walk,1))]);h=up(sd*.085,.82,0);kn,an=two(h,f+[0,.05,0],.395,.395,(sd*(.15+.5*crouch),0,1))
        P+=[(cap(h,kn,.080*tn,.062*tn),'fur',dict(g=1+sd,tex=lambda p,n:filler(p,n)-.18)),(cap(kn,an,.048*tn,.034*tn),H,dict(g=4+sd,tex=lambda p,n:-.10+0*p[:,0])),(cone(an[1]+.10,an[1]+.22,.066,.060,c=(an[0]*.6+kn[0]*.4,an[2]*.7+kn[2]*.3)),'hair',dict(g=7+sd,tex=lambda p,n:np.where((p[:,1]*30)%1<.35,-.3,-.12))),(ell(f+[0,-.01,.05],(.048,.036,.11)),H,dict(g=10+sd,tex=lambda p,n:-.12+0*p[:,0]))]
        if sd>0:P+=[(tor(an+[0,.03,0],.052,.019),'iron',dict(g=13,sp=.6,tex=lambda p,n:.15+0*p[:,0]))]+lenke(an+[.05,.02,-.02],3,14,t,(.6,-.35,-.6))
    # fillete kjortel, holdt sammen av tau
    P+=[(ell(up(0,1.13,0),(.175*tn+.02,.215,.130)),LIN,dict(g=20,tex=lin)),(inter(cone(.50+dy*.7,.98+dy,.250,.165,c=(0,lean*.10),sq=.85,fold=.03,n=7,ph=s*walk*.7),lambda p:(.60+dy*.75+.085*np.sin(p[:,0]*27+1)+.05*np.sin(p[:,2]*39)-p[:,1])),LIN,dict(g=21,tex=lambda p,n:(lin(p,n)-.04,(abs(p[:,0]-.09)<.05)&(abs(p[:,1]-.76-dy)<.05),'moss'))),(tor(up(0,.94,0),.165,.024,(1,1,.85)),'hair',dict(g=22,tex=lambda p,n:np.where((np.arctan2(p[:,0],p[:,2])*6)%1<.4,-.35,-.1))),(cap(up(.06,.93,.14),up(.09,.74,.17),.016),'hair',dict(g=23,tex=lambda p,n:-.15+0*p[:,0])),
        (ell(up(-.02,1.24,.085),(.062,.10,.05)),H,dict(g=24,tex=lambda p,n:-.12+(0 if ond<.5 else np.where((p[:,1]*24)%1<.45,-.4,.1))))]
    hc=up(0,1.51,.045);HM=ry(look)@rx(-.18-.25*crouch);hode(P,hc,HM,ond,ned)
    shR=up(-.205,1.28,0);shL=up(.205,1.28,0);bow_=vap=='bow';ex=[]
    if klo or(ond>=.5 and not vap):   # klørne: begge armene løftes og rives ned
        k=klo;hR=up(-.34+.22*max(-k,0),1.02+.62*max(k,0)-.15*max(-k,0),.30+.38*max(-k,0)-.05*s*walk);hL=up(.34-.18*max(-k,0),1.0+.55*max(k,0)-.2*max(-k,0),.28+.42*max(-k,0)+.05*s*walk)
    elif vap=='sword':hR=shR+np.array([-.12,-.30+.42*a,.24-.05*a+.05*s*walk]);hL=shL+np.array([.10,-.44,.14-.14*s*walk])
    elif bow_:
        pa=min(1,a*2) if a<=.6 else max(0,1-(a-.6)*2.2);pull=min(1,a/.55) if a<=.6 else 0;hL=up(.32,.98,.18+.06*s*walk)*(1-pa)+up(.09,1.36,.54)*pa;el,h2=two(shL,hL,.28,.28,(.8,-.4,-.4));BP,m=bow(h2,np.array([.95,-.1,.45])*(1-pa)+np.array([0,0,1.])*pa,pull,mat='wood',roll=.35*pa);P+=[p for p in BP];hR=up(-.26,.92,.08-.12*s*walk)*(1-pa)+(m if pull>.05 else up(-.2,1.36,.05))*pa
    else:hR=up(-.13,.98+.02*s,.26);hL=up(.13,.96+.02*s,.26)
    for sd,sh,h in((-1,shR,hR),(1,shL,hL)):
        al=.28+.09*max(ond-.4,0);el,ha=two(sh,h+(h-sh)*(.30*max(ond-.4,0)),al,al,(sd*.8,-.5,-.5));P+=[(cap(sh,(sh+el)/2+(el-sh)*.12,.066,.070),LIN,dict(g=60+sd,tex=lin)),(cap(sh,el,.046*tn,.040*tn),H,dict(g=63+sd)),(cap(el,ha,.042*tn,.032*tn),H,dict(g=66+sd)),(ell(ha,(.045,)*3),H,dict(g=69+sd))]
        w=el+(ha-el)*.80;d=(ha-el)/np.linalg.norm(ha-el);P.append((lambda p,w=w,d=d:np.maximum(ln((p-w)-((p-w)@d)[:,None]*d)-.060,abs((p-w)@d)-.034),'iron',dict(g=72+sd,sp=.9,tex=lambda p,n,w=w,d=d:.12+np.where(abs((p-w)@d)>.022,.25,0))));P+=lenke(w-[0,.045,0],4 if sd<0 else 3,76+2*sd,t*1.+sd+at*0 if at else t+sd)
        if ond>.3:
            for j in(-1,0,1):
                v=d*.55+np.array([j*.32,-.25,.45]);v/=np.linalg.norm(v);P.append((cap(ha+v*.02+np.array([j*.022,0,0]),ha+v*(.07+.20*ond),.021,.004),'bone',dict(g=82+j,tex=lambda p,n:.25+0*p[:,0])))
        if sd<0:hR=ha
    if vap=='sword':
        bl=blade(hR,(-.12,.75+.4*a,.65-.9*a),(1,0,.2),L=.78,w=.05);bl[0]=(bl[0][0],'steel',dict(tex=lambda p,n:np.where(np.sin(p[:,1]*83+p[:,2]*61)>.6,-.2,.02),sp=.6,g=50));P+=[(f,('iron' if m=='gold' else m),o) for f,m,o in bl]
    if ond>=.5:P=[(f,'blood',dict(o,tex=(lambda T:lambda p,n:(lambda r:r[0]+.20 if isinstance(r,tuple) else r+.20)(T(p,n)))(o['tex']))) if m==LIN else (f,m,o) for f,m,o in P]   # tøyet blir mørkt og rødt, som på de andre fiendene
    return P
def sitter(i):
    """Sitter på gulvet med armene rundt knærne. Løfter hodet på bilde 2 og 3."""
    b=[0,.01,.012,.004][i];look=[0,0,.35,.2][i];P=[];lf=[.55,.5,.12,.3][i]
    for sd in(-1,1):
        h=np.array([sd*.10,.15,-.08]);kn=np.array([sd*.10,.50,.17]);f=np.array([sd*.10,.05,.34]);P+=[(cap(h,kn,.085,.065),'fur',dict(g=1+sd,tex=lambda p,n:filler(p,n)-.15)),(cap(kn,f+[0,.06,-.03],.048,.036),'skin',dict(g=4+sd,tex=lambda p,n:-.1+0*p[:,0])),(ell(f+[0,-.01,.06],(.048,.036,.11)),'skin',dict(g=10+sd,tex=lambda p,n:-.12+0*p[:,0]))]
    P+=[(tor(np.array([.10,.10,.32]),.052,.019),'iron',dict(g=13,sp=.6,tex=lambda p,n:.15+0*p[:,0]))]+lenke(np.array([.15,.06,.30]),6,14,.4,(.8,-.03,-.2))
    P+=[(cone(.02,.42,.27,.17,c=(0,-.12),sq=.95,fold=.03,n=7),LIN,dict(g=21,tex=lambda p,n:(lin(p,n)+.05,(abs(p[:,0]-.12)<.05)&(abs(p[:,1]-.2)<.05),'moss'))),(cap((0,.34,-.13),(0,.66+b,-.04),.16,.15),LIN,dict(g=20,tex=lin))]
    hode(P,np.array([0,.96+b,.05]),ry(look)@rx(-lf))
    for sd in(-1,1):
        sh=np.array([sd*.19,.73+b,-.02]);ha=np.array([-sd*.05,.36,.33+.03*sd]);el,ha=two(sh,ha,.27,.29,(sd,-.2,.2));P+=[(cap(sh,(sh+el)/2,.066,.070),LIN,dict(g=60+sd,tex=lin)),(cap(sh,el,.046,.040),'skin',dict(g=63+sd)),(cap(el,ha,.042,.032),'skin',dict(g=66+sd)),(ell(ha,(.045,)*3),'skin',dict(g=69+sd))]
        w=el+(ha-el)*.72;d=(ha-el)/np.linalg.norm(ha-el);P.append((lambda p,w=w,d=d:np.maximum(ln((p-w)-((p-w)@d)[:,None]*d)-.060,abs((p-w)@d)-.034),'iron',dict(g=72+sd,sp=.9,tex=lambda p,n:.18+0*p[:,0])))
    return P+lenke(np.array([0,.33,.42]),3,76,.2)
def jailer(t=0,walk=0,at=0.):
    """Som warden i mål og bilder. Lærhette med jernmaske, lærforkle, nøkkelknippe i beltet og klubbe med pigger."""
    P=[p for p in drop(skeleton(t,walk,at)) if p[2]['g']!=30];s=np.sin(t);lean=.14+.1*at;up=lambda x,y,z:np.array([x,y,z+lean*(y-.8)]);hc=up(0,1.53,.05);HM=rx(-.36);q=lambda p:(p-hc)@HM
    slit=lambda p,n:.1*np.sin(p[:,0]*41+p[:,1]*23)+np.where(np.sin(p[:,0]*61+p[:,1]*41)*np.sin(p[:,1]*63)>.8,-.2,0)
    P+=[(lambda p:np.maximum(np.minimum(ell((0,.03,-.02),(.160,.172,.172))(q(p)),cap((0,.10,-.06),(0,.20,-.07),.10,.03)(q(p))),-ell((0,-.05,.15),(.115,.085,.10))(q(p))),'leather',dict(g=45,tex=lambda p,n:slit(p,n)+.05+np.where(abs(q(p)[:,0])<.010,-.35,0))),
        (lambda p:np.maximum(ell((0,-.045,.03),(.115,.10,.115))(q(p)),q(p)[:,1]+.025),'iron',dict(g=46,sp=.9,tex=lambda p,n:.18+np.where((abs(abs(q(p)[:,0])-.03)<.009)&(q(p)[:,1]<-.05),-.6,0))),
        (cone(1.16,1.40,.27,.12,sq=.85,fold=.02,n=6,c=(0,.07)),'leather',dict(g=44,tex=lambda p,n:(slit(p,n),p[:,1]<1.19,'iron')))]
    P+=[(ell(up(0,1.06,.02),(.165,.17,.135)),'rust',dict(g=31,tex=slit)),(cone(.36,.90,.25,.175,sq=.82,fold=.022,n=6,ph=s*walk,wall=.014),'rust',dict(g=30,tex=lambda p,n:(slit(p,n)-.12+.10*np.sin(np.arctan2(p[:,0],p[:,2])*7),p[:,1]<.40,'iron'))),
        (lambda p:np.maximum(cone(.30,1.20,.275,.17,sq=.86,fold=.012,n=5,ph=s*walk)(p),np.maximum(abs(p[:,0])-.135,.05-p[:,2])),'leather',dict(g=32,tex=lambda p,n:slit(p,n)-.05+np.where(abs(abs(p[:,0])-.118)<.010,.3,0))),(tor(up(0,.94,0),.178,.036,(1,1,.85)),'dark',dict(g=33,sp=.5,tex=lambda p,n:.35+0*p[:,0])),(box(up(0,.94,.165),(.045,.045,.02),.01),'iron',dict(g=34,sp=1,tex=lambda p,n:.25+0*p[:,0]))]
    for sd in(-1,1):P+=[(ell(up(sd*.24,1.36,0),(.130,.085,.135)),'iron',dict(sp=.8,g=72+sd,tex=lambda p,n:.12+slit(p,n)+np.where(p[:,1]<1.33,.25,0)))]+[(cap(up(sd*(.24+.05*j),1.42-.01*j,.0),up(sd*(.26+.09*j),1.53-.03*j,.0),.022,.004),'steel',dict(g=75+j,sp=1)) for j in(0,1)]
    # nøkkelknippet på hofta: ring og tre nøkler, som lyser svakt så det synes hvem som har dem
    k=up(.20,.82,.13)+np.array([.015*s*walk,0,.03*s*walk]);P.append((lambda p:np.hypot(np.hypot((p-k)[:,0]*.75+(p-k)[:,2]*.2,(p-k)[:,1])-.085,(p-k)[:,2]*.8-(p-k)[:,0]*.3)-.017,'fire',dict(em=.62,g=80)))
    for j,(x,L) in enumerate(((-.07,.17),(.05,.21))):
        o=k+[x,-.075,.03];e=o+[x*1.1,-L,.015];P+=[(cap(o,e,.015),'fire',dict(em=.58,g=81+j)),(box(e+[.028,.012,0],(.028,.012,.013)),'fire',dict(em=.58,g=81+j)),(box(e+[.024,.052,0],(.022,.011,.013)),'fire',dict(em=.58,g=81+j))]
    sh=up(-.2,1.32,0);h=sh+np.array([-.12,-.30+.42*at,.22-.05*at+.05*s*walk]);dr=np.array([-.12,.75+.4*at,.65-.9*at]);dr/=np.linalg.norm(dr);c=h+dr*.70
    P+=[(cap(h-dr*.30,h+dr*.60,.026,.030),'wood',dict(g=50,tex=lambda p,n:.12*np.sin(((p-h)@dr)*60))),(cap(h+dr*.50,h+dr*.86,.070,.095),'iron',dict(g=51,sp=.9,tex=lambda p,n:.10+np.where(abs(((p-c)@dr)%.12-.06)<.012,.3,0)))]
    u=np.cross(dr,[1.,0,0]);u/=np.linalg.norm(u);v=np.cross(dr,u)
    for r in range(3):
        for j in range(6):an=j*np.pi/3+r*.5;d=u*np.cos(an)+v*np.sin(an);b=h+dr*(.56+.12*r);P.append((cap(b+d*(.06+.01*r),b+d*(.135+.012*r),.018,.003),'steel',dict(g=52+(j+r)%3,sp=1)))
    return P
def frame(n,a,i):
    if n=='prisonerfri':t=2*np.pi*i/8;return body(prisoner(t,.9,None,'',crouch=.12),.06,.03*abs(np.cos(t)),.10*np.sin(t)) if a=='walk' else prisoner(i*np.pi/2,0,None,'')
    if n=='jailer':return crumble(jailer(),(i+1)/6) if a=='die' else en(jailer,True)(a,i)
    v=dict(prisoner='sword',prisonerbow='bow',false='')[n]
    if n=='false':
        if a=='rest':return sitter(i)
        if a=='show':   # forvandlingen: krøker seg, huden slipper, hetta faller, brøler
            return body(prisoner(.0,0,None,'',ond=[.0,.2,.45,.7,.9,1][i],crouch=[.3,.75,.95,.75,.35,.2][i],ned=[0,.1,.35,.7,1,1][i],look=[0,.2,-.25,.2,0,0][i],klo=[0,.01,.01,.35,.9,.8][i]),[.05,.15,.2,.1,-.16,-.10][i],0,[0,.1,-.12,.1,0,0][i])
        f=lambda **k:prisoner(vap='',ond=1.,ned=1.,**k)
        if a=='walk':t=2*np.pi*i/8;return body(f(t=t,walk=1.25,crouch=.42,klo=.18+.12*np.sin(t)),.10,.05*abs(np.cos(t)),.16*np.sin(t))
        if a=='atk':return body(f(crouch=[.4,.5,.45,.3,.35,.45,.45,.4][i],klo=[.3,.6,.95,1,-.9,-1,-.6,-.1][i]),FOE['lean'][i]*1.1,0,0,FOE['squash'][i])
        if a=='idle':return f(t=i*np.pi/2,crouch=.38+.03*np.sin(i*np.pi/2),klo=.12,look=[-.2,0,.2,0][i])
        return crumble(f(),(i+1)/6)
    if a=='rest':return sitter(i)
    if a=='walk':t=2*np.pi*i/8;return body(prisoner(t,1.15,0,v),.07,.04*abs(np.cos(t)),.13*np.sin(t))
    if a=='atk':return body(prisoner(0,0,([.15,.45,.8,1,-.9,-1.25,-.8,-.25] if v=='sword' else [.1,.25,.4,.55,.66,.78,.88,.96])[i],v),FOE['lean'][i]*(1 if v=='sword' else .3),0,0,FOE['squash'][i])
    if a=='idle':return prisoner(i*np.pi/2,0,0,v,look=[0,.12,0,-.12][i])
    return crumble(prisoner(0,0,0,v),(i+1)/6)
from export import en,FOE
B=dict(idle=(4,8),walk=(8,8),atk=(8,8),die=(6,4))
ARK=dict(prisonerfri=(dict(idle=(4,8),walk=(8,8)),1.),prisoner=(dict(rest=(4,8),**B),1.),prisonerbow=(B,1.),false=(dict(rest=(4,8),show=(6,8),**B),1.02),jailer=(B,1.4))
