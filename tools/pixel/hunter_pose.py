"""Hunters bevegelser uten klær. pose(anim, i) gir alle leddpunkter for ett bilde.

anim: idle (6 bilder), walk (12), atk (12, pilen slippes på bilde 7), roll (8, dash).
I The Hearth, med buen på ryggen: rest (6), stroll (12), draw (6, trekker buen. Baklengs når den settes bort), drawgo (6, det samme mens han går).
Akser: x = Hunters venstre, y = opp, z = framover/siktet. Høyde ca. 1,8. Alt er i figurens rom, så vis med raw() uten body().

Nøkler (punkter er np.array(3), index R = høyre, L = venstre):
  pelvis, chest, neck        bekken, midt mellom skuldrene, halsens feste
  T, H, hipT                 3x3: overkropp, hode, bekken (lokal vektor -> verden: chest + T @ v)
  head                       hodets sentrum
  shR elR haR / shL elL haL  skulder, albue, hånd
  hiR knR anR / hiL knL anL  hofte, kne, ankel
  ftR ftL, toeR toeL         fotens midte og retningen tåen peker
  grip, aim, up              buens midte, retningen pilen peker, buens lengderetning
  limb                       punktene langs buen (nedre spiss til øvre spiss)
  tipA, tipB, string         nedre og øvre buespiss, strengens midtpunkt
  pull                       0 løs streng, 1 fullt spent
  arrow                      None eller (nokk, spiss). onstring = pilen ligger på strengen
  quivA, quivB               koggerets bunn og munning på ryggen (hånden henter pilen ved quivB)
  t, speed                   gangens fase (0..2pi) og farten (0 stille, 1 løp, 2 dash) til kappe, hette og hår
"""
import numpy as np
A=lambda *v:np.array(v,float)
def rx(a):c,s=np.cos(a),np.sin(a);return np.array([[1,0,0],[0,c,-s],[0,s,c]])
def ry(a):c,s=np.cos(a),np.sin(a);return np.array([[c,0,s],[0,1,0],[-s,0,c]])
def rz(a):c,s=np.cos(a),np.sin(a);return np.array([[c,-s,0],[s,c,0],[0,0,1]])
unit=lambda v:np.asarray(v,float)/(np.linalg.norm(v)+1e-9)
LEG,ARM=.40,.285
FRAMES=dict(idle=6,walk=12,atk=12,roll=8,rest=6,stroll=12,draw=6,drawgo=6)

def two(a,b,l,bend):
    """Ledd mellom a og b med to like lange deler. Gir (albue/kne, der hånden/foten faktisk når)."""
    v=b-a;L=min(np.linalg.norm(v),2*l-.004);u=unit(v);h=np.sqrt(max(l*l-L*L/4,0));d=A(*bend);d=unit(d-u*(d@u));return a+u*L/2+d*h,a+u*L

def stride(t,S,H):
    """Foten gjennom ett steg: løft, framover, tåvinkel. På gulvet går den jevnt bakover, så den ikke glir."""
    u=(t%(2*np.pi))/(2*np.pi)
    if u<.52:v=u/.52;return H*np.sin(np.pi*v**.75),S*(2*v*v*(3-2*v)-1),np.interp(v,[0,.35,.8,1],[-.75,-.85,.1,.25])
    v=(u-.52)/.48;return 0.,S*(1-2*v),np.interp(v,[0,.15,.7,1],[.2,0,0,-.45])

def build(pelvis,yaw,pitch,roll,hipyaw,head,feet,haL,haR,elL=(.7,-.5,-.6),elR=(-.8,-.3,-.7),aim=(0,0,1),up=(0,1,0),pull=0.,draw=False,arrow=None,snap=0.,t=0.,speed=0.,knee=((-.25,0,1),(.25,0,1)),back=0.):
    """back: 1 når buen henger på ryggen, 0 når den er i hånden. feet: ((x, y, z, tåvinkel, tåsving) for høyre, venstre). haL/haR i verden. head: (sving, nikk, helning)."""
    q={};T=ry(yaw)@rx(pitch)@rz(roll);HT=ry(hipyaw);P=A(*pelvis);q.update(pelvis=P,T=T,hipT=HT,t=t,speed=speed,pull=pull)
    chest=P+T@A(0,.47,0);q['chest']=chest;q['neck']=chest+T@A(0,.07,.0);q['H']=ry(head[0])@rx(head[1])@rz(head[2]);q['head']=q['neck']+T@A(0,.085,.02)+q['H']@A(0,.09,.03)
    for s,n,f,k in((-1,'R',feet[0],knee[0]),(1,'L',feet[1],knee[1])):
        hip=P+HT@A(s*.095,0,0);foot=A(*f[:3]);toe=ry(f[4])@rx(-f[3])@A(0,0,1);an=foot+A(0,.075,0)-toe*.05;kn,an2=two(hip,an,LEG,k);foot=foot+an2-an
        q.update({'hi'+n:hip,'kn'+n:kn,'an'+n:an2,'ft'+n:foot,'toe'+n:toe})
        sh=chest+T@A(s*.205,0,0);q['sh'+n]=sh
    q['elL'],q['haL']=two(q['shL'],A(*haL),ARM,elL)
    q['elR'],q['haR']=two(q['shR'],A(*haR),ARM,elR)
    # buen: lange, slanke lemmer som bøyes mer når strengen trekkes
    aim=unit(aim);u=A(*up);g=q['haL']+aim*.02
    if back>0:aim=unit(aim*(1-back)+T@A(-.83,.55,-.05)*back);u=unit(u)*(1-back)+T@A(.55,.83,.10)*back;g=g*(1-back)+(chest+T@A(.02,-.12,-.25))*back
    u=unit(u-aim*(aim@u))
    half=.68-.10*pull;bend=.17+.20*pull-.05*snap;q['limb']=[g+u*(a*half)+aim*(-bend*abs(a)**1.7+.10*max(0,abs(a)-.78)/.22) for a in np.linspace(-1,1,15)]
    q.update(grip=g,aim=aim,up=u,tipA=q['limb'][0],tipB=q['limb'][-1]);rest=(q['limb'][1]+q['limb'][-2])/2
    q['string']=q['haR']+aim*.03 if draw else rest+aim*(.06*snap)
    q['onstring']=arrow=='string'
    if arrow=='string':n=q['string'];d=unit(g+A(0,.03,0)-n);q['arrow']=(n,n+d*.92)
    elif arrow is not None:d=unit(arrow);q['arrow']=(q['haR']-d*.12,q['haR']+d*.72)
    else:q['arrow']=None
    q['quivA']=chest+T@A(.07,-.28,-.17);q['quivB']=chest+T@A(-.15,.13,-.20);return q

def idle(i):
    t=2*np.pi*i/6;b=.011*np.sin(t);c=.011*np.sin(t-.9)
    # vekten på bakre bein, buen hviler lavt langs siden
    return build((-.03,.895+b*.5,.01),-.38,.03,.03,-.45,(-.05,-.06-.4*b,0),((-.16,.05,-.05,0,-.45),(.11,.05,.09,0,.05)),(.33,.85+c,.20),(-.27,.80+c,.05),elL=(.3,-.2,-1),elR=(-.35,-.1,-1),aim=(.55,-.35,.74),up=(-.12,.88,.50),t=t,knee=((-.2,0,1),(.05,0,1)))

def walk(i):
    t=2*np.pi*i/12;s=np.sin(t+.2);fR,fL=stride(t+np.pi*1.5,.40,.25),stride(t+np.pi*.5,.40,.25);bob=.030*np.cos(2*t+.35)
    # lett løp: kroppen fram, skuldrene mot hoftene, buen lavt ved siden
    P=(.012*np.cos(t),.855+bob,.02);yaw=-.12+.26*s
    return build(P,yaw,.24,.03*np.cos(t),-.16*s,(-.10*s,-.02,0),((-.075,.05+fR[0],fR[1],fR[2],-.08),(.075,.05+fL[0],fL[1],fL[2],.08)),
        (.32,.90+bob,.10+.12*s),(-.24,1.00+bob-.08*s,.20-.30*s),elL=(.25,0,-1),elR=(-.2,-.1,-1),aim=(.40,-.80,-.45),up=(.12,.42,-.90),t=t,speed=1.)

def atk(i):
    k=lambda *v:float(v[i])
    #            løft  hent  over  nokk  halvt fullt hold | slipp etter ned   ned   hvile
    yaw  =k(-.75,-.98,-1.12,-1.20,-1.28,-1.36,-1.38,-1.42,-1.36,-1.18,-.90,-.62);pitch=k(.05,.02,.0,.0,-.02,-.04,-.05,.03,.02,.02,.03,.03);sway=k(-.03,-.04,-.03,-.01,-.02,-.04,-.05,.03,.02,.01,0,-.01)
    drop=k(.0,-.01,-.02,-.03,-.04,-.05,-.055,-.03,-.03,-.02,-.01,0)
    L=[(.30,1.13,.44),(.16,1.30,.62),(.05,1.40,.75),(.02,1.43,.78),(.01,1.44,.78),(.0,1.44,.78),(.0,1.44,.78),(.05,1.41,.80),(.07,1.36,.78),(.13,1.24,.70),(.24,1.08,.52),(.33,.97,.34)][i]
    P=A(-.01,.88+drop*.6,sway);T=ry(yaw)@rx(pitch);quiv=P+T@A(-.17,.70,-.21)
    jaw=A(-.055,1.455+drop*.6,.05+sway)
    R=[quiv*.6+A(-.33,1.35,.05)*.4,quiv,A(-.16,1.58,.22),A(-.03,1.44,.52),A(-.045,1.45,.28),jaw,jaw+A(0,0,-.035),A(-.17,1.47,-.20),A(-.27,1.40,-.33),A(-.33,1.20,-.28),A(-.33,1.02,-.10),A(-.31,.93,.06)][i]
    pull=k(0,0,0,.06,.55,.97,1,0,0,0,0,0);cant=k(.55,.42,.32,.28,.26,.24,.24,.40,.44,.46,.50,.45);tip=k(-.35,-.15,0,0,0,0,0,-.16,-.30,-.40,-.42,-.36)
    aim=A(k(.30,.12,0,0,0,0,0,.03,.08,.18,.35,.52),tip,1);up=A(-np.sin(cant),np.cos(cant),k(.15,.05,0,0,0,0,0,.16,.24,.28,.32,.40))
    arrow=[None,(-.1,-1,.15),(.12,-.25,1),'string','string','string','string',None,None,None,None,None][i]
    el=[(-.8,.5,-.4),(-.5,.9,-.2),(-.9,.45,-.2),(-.9,.25,-.4),(-.7,.35,-.7),(-.35,.40,-1),(-.35,.42,-1),(-.3,.15,-1),(-.3,-.1,-1),(-.5,-.3,-1),(-.7,-.4,-.8),(-.8,-.3,-.7)][i]
    st=k(.7,.9,1,1,1,1,1,1,1,.95,.8,.5)
    return build(P,yaw,pitch,0,yaw*.72,(k(-.12,-.10,-.06,-.04,-.03,-.02,-.02,-.02,-.02,-.03,-.04,-.05),k(-.02,-.02,-.02,-.02,-.02,-.02,-.02,-.02,-.02,-.03,-.04,-.05),k(0,0,.03,.05,.07,.09,.09,.06,.04,.02,0,0)),
        ((-.15-.02*st,0.05,-.07-.18*st,0,-.45-.5*st),(.11,.05,.11+.16*st,0,-.2*st)),L,R,elL=(.75,-.55,.0),elR=el,aim=aim,up=up,pull=pull,draw=arrow=='string',arrow=arrow,snap=k(0,0,0,0,0,0,0,1,.3,0,0,0),knee=((-.35,0,1),(-.1,0,1)))

def roll(i):
    k=lambda *v:float(v[i])
    # dash: sats, lavt byks, glir på fremste fot, reiser seg
    P=A(0,k(.66,.62,.56,.52,.50,.50,.58,.72),k(.02,.08,.10,.10,.08,.04,.02,.0));pitch=k(.55,.85,1.0,1.05,1.0,.88,.62,.34);yaw=k(-.15,-.30,-.42,-.48,-.48,-.42,-.30,-.18)
    R=((-.10,k(.05,.10,.19,.22,.20,.12,.06,.05),k(-.36,-.55,-.66,-.68,-.66,-.60,-.42,-.24),k(-.5,-.9,-1.2,-1.25,-1.2,-1.0,-.6,-.2),-.1))
    L=((.10,k(.22,.26,.20,.12,.06,.05,.05,.05),k(.10,.34,.46,.50,.50,.44,.32,.18),k(.0,.25,.35,.30,.12,0,0,0),.05))
    C=P+ry(yaw)@rx(pitch)@A(0,.47,0)
    haL=C+A(*[(.22,-.24,.18),(.32,-.16,.04),(.40,-.05,-.16),(.42,.0,-.24),(.42,-.02,-.22),(.38,-.12,-.08),(.32,-.24,.08),(.26,-.32,.16)][i])
    haR=C+A(*[(-.24,-.26,-.18),(-.30,-.10,-.38),(-.30,.0,-.46),(-.28,-.10,-.40),(-.22,-.34,-.12),(-.18,-.46,.06),(-.22,-.42,.10),(-.25,-.36,.08)][i])
    return build(P,yaw,pitch,0,yaw*.4,(0,k(.12,.16,.18,.18,.16,.12,.06,.0),0),(R,L),haL,haR,elL=(.8,-.2,-.5),elR=(-.7,.1,-.7),aim=(.55,k(-.5,-.3,.0,.1,.0,-.2,-.4,-.5),.35),up=(-.35,k(-.2,-.05,.12,.15,.12,.05,-.1,-.25),1),t=2*np.pi*i/8,speed=2.)

# --- The Hearth: buen på ryggen ---
def rest(i):
    t=2*np.pi*i/6;b=.011*np.sin(t);c=.011*np.sin(t-.9)
    return build((-.02,.90+b*.5,.01),-.20,.02,.02,-.25,(-.05,-.05-.4*b,0),((-.13,.05,-.03,0,-.40),(.11,.05,.06,0,.10)),(.27,.80+c,.06),(-.26,.80+c,.04),elL=(.35,-.1,-1),elR=(-.35,-.1,-1),t=t,knee=((-.2,0,1),(.05,0,1)),back=1.)

def stroll(i):
    t=2*np.pi*i/12;s=np.sin(t+.2);fR,fL=stride(t+np.pi*1.5,.30,.16),stride(t+np.pi*.5,.30,.16);bob=.020*np.cos(2*t+.35)
    # rolig gange med svingende armer
    return build((.010*np.cos(t),.875+bob,.0),.16*s,.08,.02*np.cos(t),-.10*s,(-.10*s,-.02,0),((-.08,.05+fR[0],fR[1],fR[2],-.10),(.08,.05+fL[0],fL[1],fL[2],.10)),
        (.27,.83+bob+.03*abs(s),.06+.22*s),(-.27,.83+bob+.03*abs(s),.06-.22*s),elL=(.3,0,-1),elR=(-.3,0,-1),t=t,speed=.5,back=1.)

def draw(i,go=False):
    """Venstre hånd henter buen over skulderen. Baklengs når den settes bort. go: mens han går."""
    k=lambda *v:float(v[i])
    yaw=k(-.22,-.05,.02,-.25,-.42,-.40);P=A(-.02,k(.89,.875,.88,.89,.89,.895),.01);feet=((-.15,.05,-.05,0,-.45),(.11,.05,.08,0,.05))
    if go:t=2*np.pi*i/6;fR,fL=stride(t+np.pi*1.5,.34,.20),stride(t+np.pi*.5,.34,.20);P[1]=.865+.022*np.cos(2*t+.35);feet=((-.08,.05+fR[0],fR[1],fR[2],-.10),(.08,.05+fL[0],fL[1],fL[2],.10))
    T=ry(yaw);C=P+T@A(0,.47,0)
    L=[C+T@A(.34,-.12,-.02),C+T@A(.24,.20,-.14),C+T@A(.30,.32,.02),C+T@A(.34,.10,.36),C+T@A(.36,-.18,.34),A(.33,.85,.20)][i]
    b=k(1,1,.55,.08,0,0)
    return build(P,yaw,k(.04,.08,.05,0,.02,.03),0,yaw*(.2 if go else .8),(k(.10,.18,.10,0,-.04,-.05),k(0,.04,0,-.04,-.05,-.06),0),feet,L,(-.27,k(.82,.86,.90,.92,.86,.80),k(.06,.10,.14,.14,.10,.05)),
        elL=(.9,k(0,.5,.4,-.1,-.3,-.2),k(-.6,-.2,-.1,-.5,-.8,-1)),elR=(-.35,-.1,-1),aim=(.55,k(0,0,.3,.1,-.2,-.35),.74),up=(-.12,.95,k(-.3,-.3,-.1,.2,.4,.5)),knee=((-.2,0,1),(.05,0,1)),back=b)

def pose(anim,i):return dict(idle=idle,walk=walk,atk=atk,roll=roll,rest=rest,stroll=stroll,draw=draw,drawgo=lambda i:draw(i,True))[anim](i)
