"""The Grave Robber (sak 97). Eies av design. En liten tyv med en sekk som er større enn seg selv.
Den slår aldri. a: idle (ser seg om), walk (løper), atk (hopper inn i portalen), hit (sekken slår i siden), die."""
from cast import *
def robber(t=0,run=0,crouch=0.,look=0.,sway=0.,arms=None,tom=0):
    """run 0-1 løp, crouch ned på huk, look hodet til siden, sway sekken etter kroppen, tom=1 uten sekk."""
    s,c=np.sin(t),np.cos(t);P=[];lean=.30+.34*run;dy=-.16*crouch+.05*abs(c)*run
    up=lambda x,y,z:np.array([x,y+dy,z+lean*(y-.45)]);patch=lambda p,n:.16*np.sin(p[:,1]*37+p[:,0]*11)-.05
    # korte bein i tøyfiller, bare føtter av bein
    for sd,ph in((-1,1),(1,-1)):
        ly,fz=gait(t,run,ph,.46,.24);f=np.array([sd*.12,.05+ly,fz+.07*sd*(1-run)]);h=np.array([sd*.09,.50+dy,.02]);kn,an=two(h,f+[0,.05,0],.26,.26,(sd*.5,0,1))
        P+=[(cap(h,kn,.085,.07),'leather',dict(g=1+sd,tex=patch)),(cap(kn,an,.055,.036),'bone',dict(g=4+sd,tex=lambda p,n:np.where(p[:,1]>.21,.0,.1))),(ell(f+[0,-.01,.06],(.055,.04,.12)),'bone',dict(g=7+sd))]
    # kropp: kort jakke, belte med pung og nøkler
    P+=[(ell(up(0,.62,0),(.17,.17,.15)),'petrol',dict(g=20,tex=patch)),(cap(up(0,.68,0),up(0,.90,0),.15,.13),'petrol',dict(g=20,tex=patch)),(cone(.40+dy,.62+dy,.225,.16,c=(0,lean*.05),sq=.9,fold=.035,n=6,ph=s*run),'petrol',dict(g=21,tex=lambda p,n:(patch(p,n)-.08,p[:,1]<.45+dy,'bronze'))),(tor(up(0,.60,0),.165,.028),'leather',dict(g=22)),(ell(up(-.15,.52,.10),(.06,.07,.05)),'gold',dict(g=23,sp=.8,tex=lambda p,n:-.1+0*p[:,0])),(ell(up(.0,.60,.165),(.035,.035,.02)),'gold',dict(g=24,sp=1))]
    # skjerf og hette med lang tupp, bare øynene og nesen synes
    hc=up(0,1.10,.06);HM=ry(look)@rx(-.12-.30*run);v=lambda p:(p-hc)@HM
    P+=[(tor(up(0,.96,.02),.12,.05,(1,1.1,1)),'crim',dict(g=30,tex=lambda p,n:.16*np.sin(np.arctan2(p[:,0],p[:,2])*7)+.08))]
    P.append((lambda p:np.maximum(ell((0,.02,-.01),(.165,.175,.17))(v(p)),-ell((0,-.02,.17),(.115,.105,.12))(v(p))),'petrol',dict(g=40,tex=lambda p,n:.08+.12*np.sin(v(p)[:,1]*30))))
    P.append((ell(hc+HM@np.array([0,-.01,.03]),(.125,.12,.10)),'dark',dict(g=41)))
    for x in(-.055,.055):P.append((ell(hc+HM@np.array([x,.01,.125]),(.034,.037,.022)),'fire',dict(em=.72,g=42)))
    P.append((cap(hc+HM@np.array([0,-.035,.12]),hc+HM@np.array([0,-.075,.235]),.032,.014),'bone',dict(g=43)))
    tip=[hc+HM@np.array(q) for q in((0,.13,-.06),(0,.19,-.16),(.02*s,.15-.03*run*c,-.28),(.03*s,.06-.06*run*c,-.36))];P+=curve(tip,lambda k:.085*(1-k)+.02,'petrol',44,tex=lambda p,n:.05+0*p[:,0])
    # sekken: lappet, bulkete, bundet med tau, og med ting som stikker opp
    if not tom:
        sc=up(.0+.07*sway,.98,-.40)+np.array([.03*s*run,-.045*abs(s)*run,0]);SM=rz(.12*sway+.05*s*run)@rx(.18);w=lambda p:(p-sc)@SM
        def sack(p):
            q=w(p);d=ell((0,-.02,0),(.41,.43,.36))(q);d=np.minimum(d,ell((-.13,-.20,-.03),(.30,.25,.28))(q));return (d+.016*np.sin(q[:,0]*19+1)*np.sin(q[:,1]*17)+.012*np.sin(q[:,2]*23+q[:,1]*9))*.75
        def st(p,n):
            q=w(p);return (.10*np.sin(q[:,0]*26+np.sin(q[:,1]*9)*2)+.05,((abs(q[:,0]+.16)<.085)&(abs(q[:,1]+.10)<.09))|((abs(q[:,0]-.15)<.07)&(abs(q[:,1]-.10)<.075)),'crim')
        P+=[(sack,'fur',dict(g=50,tex=st)),(cone(0,.13,.10,.17,fold=.03,n=7),'fur',dict(g=51,tex=lambda p,n:.12*np.sin(np.arctan2(p[:,0],p[:,2])*7)))]
        f0=P[-1][0];mo=sc+SM@np.array([0,.39,.02]);P[-1]=(lambda p,f0=f0:f0((p-mo)@SM),'fur',P[-1][2]);P.append((lambda p:tor((0,.01,0),.115,.028)((p-mo)@SM),'gold',dict(g=52,tex=lambda p,n:np.where((np.arctan2(p[:,0]-mo[0],p[:,2]-mo[2])*5)%1<.4,-.2,.05))))
        W=lambda *q:mo+SM@np.array(q,float)
        P+=[(cap(W(-.05,.02,0),W(-.16,.36,-.04),.022),'steel',dict(g=54,sp=1)),(cap(W(-.21,.27,-.04),W(-.07,.31,-.04),.024),'gold',dict(g=55,sp=.9)),(ell(W(-.175,.41,-.04),(.036,)*3),'red',dict(g=55,sp=1)),   # sverdhjalt
            (cap(W(.05,.02,-.02),W(.09,.25,-.03),.02),'gold',dict(g=56,sp=.9)),(lambda p:np.maximum(ell((0,0,0),(.075,.075,.075))((p-W(.10,.29,-.03))@SM),((p-W(.10,.31,-.03))@SM)[:,1]),'gold',dict(g=56,sp=.9)),(cone(0,.10,.05,.02),'soul',dict(em=.55,g=57)),(ell(W(.0,.10,.10),(.075,.07,.07)),'bone',dict(g=58))]
        k0=P[-2][0];P[-2]=(lambda p,k0=k0:k0((p-W(.10,.29,-.03))@SM),'soul',dict(em=.6,g=57))
        # tau over skulderen
        P+=curve([up(.13,.90,.12),up(.17,1.0,.0),up(.12,1.10,-.15),mo-[0,.02,0]],.022,'gold',60,tex=lambda p,n:-.12+0*p[:,0])
    # armer: én holder tauet, den andre har lykten
    hR=up(.16,.86,.20) if arms is None else np.array(arms[0]);hL=up(-.30,.72+.05*s*run,.30-.12*s*run) if arms is None else np.array(arms[1])
    for sd,h in((1,hR),(-1,hL)):
        sh=up(sd*.15,.90,.02);el,ha=two(sh,h,.23,.23,(sd*.9,-.5,-.2));P+=[(cap(sh,el,.06,.05),'petrol',dict(g=70+sd,tex=patch)),(cap(el,ha,.045,.03),'bone',dict(g=73+sd)),(ell(ha,(.042,)*3),'bone',dict(g=73+sd))]
        if sd<0:
            q=ha+[0,-.17,.02];P+=[(cap(ha,q+[0,.09,0],.010),'iron',dict(g=76)),(cone(q[1]-.075,q[1]+.075,.052,.045,c=(q[0],q[2])),'fire',dict(em=.78,g=77)),(cone(q[1]+.07,q[1]+.105,.075,.03,c=(q[0],q[2])),'iron',dict(g=78)),(cone(q[1]-.10,q[1]-.07,.07,.07,c=(q[0],q[2])),'iron',dict(g=78))]
    return P
def frame(a,i):
    if a=='walk':t=2*np.pi*i/8;return body(robber(t,1.,sway=np.sin(t)),.02,.05*abs(np.cos(t)),.10*np.sin(t))
    if a=='idle':return robber(i*np.pi/2,0,[.1,.0,.15,.05][i],[-.55,0,.55,0][i],[0,.05,0,-.05][i])
    if a=='atk':   # setter seg ned, hopper og blir borte inn i portalen
        k=[.4,1,.2,0,0,.1,.1,.1][i];y=[0,-.02,.20,.42,.52,.48,.40,.32][i];sz=[1,1,1,1,.86,.62,.36,.12][i];P=robber([0,0,1.2,1.4,1.6,1.7,1.8,1.9][i],[0,.1,.9,1,1,1,1,1][i],k,0,[0,-.2,.3,.5,.4,.2,0,0][i])
        o=np.array([0,.85,0]);return [((lambda p,f=f:f((p-o-[0,y,0])/sz+o)*sz),m,dict(q,**({'tex':(lambda T:lambda p,n:T((p-o-[0,y,0])/sz+o,n))(q['tex'])} if 'tex' in q else {}))) for f,m,q in P]
    if a=='hit':return body(robber(.6,.3,.5,[.3,-.2][i],[1.4,.7][i]),[-.14,-.05][i],0,[.25,.1][i],.96)
    return crumble(robber(tom=1),(i+1)/6)
ARK=dict(robber=(dict(idle=(4,8),walk=(8,8),atk=(8,8),hit=(2,8),die=(6,4)),.95))
