"""The Vault og The Forge i The Hearth (sak 27). Hyllene finnes tomme (0), halvfulle (1) og fulle (2). Z-deler ser mot +z, X-deler er vridd en kvart gang."""
from export import *
from env import cr,fl,skull_
from cells import ru,ledd,laas
pl=lambda p,n:np.where((p[:,0]*5)%1<.08,-.30,.02)+.06*np.sin(p[:,0]*41+p[:,2]*31)
ved=lambda p,n:.08*np.sin(p[:,1]*43+p[:,0]*17)
def flytt(P,o,s=1.,R=None,dg=0):
    o=np.array(o,float);R=I3_ if R is None else R;Q=[]
    for f,m,d in P:
        d=dict(d);d['g']=d.get('g',0)+dg;T=d.get('tex');loc=lambda p:((p-o)@R)/s
        if T:d['tex']=lambda p,n,T=T,loc=loc:T(loc(p),n)
        Q.append((lambda p,f=f,loc=loc:f(loc(p))*s,m,d))
    return Q
I3_=np.eye(3)
# ting på hyllene, med bunnen i (0,0,0)
def hjelm(mat='steel',trim='gold',kam=None):
    P=[(lambda p:np.maximum(ell((0,.11,0),(.105,.125,.115))(p),.0-p[:,1]),mat,dict(g=0,sp=1,tex=lambda p,n:np.where(abs(p[:,0])<.012,.3,0)-np.where((abs(p[:,1]-.10)<.016)&(p[:,2]>.05),.7,0)-np.where((abs(p[:,0])<.013)&(p[:,1]<.09)&(p[:,2]>.05),.7,0)))]
    if kam:P.append((lambda p:np.maximum(abs(p[:,0])-.022,np.hypot(p[:,1]-.12,p[:,2])-.165+.0*p[:,1])*.8,kam,dict(g=1,tex=lambda p,n:.2*np.sin(np.arctan2(p[:,1]-.1,p[:,2])*22))))
    return P
def krukke(mat='red'):return [(ell((0,.075,0),(.065,.075,.065)),mat,dict(g=0,sp=1,em=0)),(cap((0,.14,0),(0,.19,0),.024),'leather',dict(g=1))]
def stovler():return [q for s in(-1,1) for q in((cap((s*.06,.05,-.02),(s*.06,.22,-.03),.043,.050),'leather',dict(g=2+s,tex=lambda p,n:np.where(p[:,1]>.20,.25,0))),(ell((s*.06,.035,.03),(.043,.038,.085)),'leather',dict(g=2+s)))]
def brett(mat='red'):return [(box((0,.045+.075*i,0),(.12,.033,.10),.02),m,dict(g=i,tex=lambda p,n:.1*np.sin(p[:,0]*60))) for i,m in enumerate((mat,'blue' if mat=='red' else 'purple'))]
def bok():return [(box((-.10+.055*i,.10+.01*(i%2),0),(.023,.10+.01*(i%2),.08),.004),m,dict(g=i,tex=lambda p,n:np.where(abs(p[:,1]-.15)<.012,.4,0))) for i,m in enumerate(('red','green','blue','purple'))]
def skrin():return [(box((0,.07,0),(.12,.07,.085),.01),'wood',dict(g=0,tex=ved)),(box((0,.155,0),(.125,.025,.09),.02),'wood',dict(g=1,tex=lambda p,n:.1+ved(p,n))),(box((0,.12,.09),(.022,.03,.01)),'gold',dict(g=2,sp=1))]
def skaal():return [(cone(.0,.09,.05,.12),'bronze',dict(g=0,sp=1)),(ell((0,.09,0),(.10,.045,.10)),'gold',dict(g=1,sp=1,tex=lambda p,n:.25*np.sin(p[:,0]*80)*np.sin(p[:,2]*77)))]
def handske():return [(cap((s*.07,.0,0),(s*.07,.13,0),.045,.035),'steel',dict(g=s+1,sp=.8,tex=lambda p,n:np.where((p[:,1]*28)%1<.2,-.25,0))) for s in(-1,1)]
def sverd(L=.80,mat='steel',grep='gold'):  # spissen ned, lent mot veggen
    return [(box((0,L*.42,0),(.036,L*.42,.010),.004),mat,dict(g=0,sp=1,tex=lambda p,n:np.where(abs(p[:,0])<.010,-.3,.15))),(cap((-.10,L*.86,0),(.10,L*.86,0),.022),grep,dict(g=1,sp=.8)),(cap((0,L*.86,0),(0,L*1.06,0),.020),'leather',dict(g=2)),(ell((0,L*1.09,0),(.032,)*3),grep,dict(g=1,sp=1))]
def skjold():return [(lambda p:np.maximum(np.hypot(p[:,0],p[:,1]-.17)-.17,abs(p[:,2])-.022),'red',dict(g=0,sp=.4,tex=lambda p,n:(0*p[:,0],(np.hypot(p[:,0],p[:,1]-.17)>.145)|(np.hypot(p[:,0],p[:,1]-.17)<.04),'gold')))]
FYLL={0:[],1:[(0,-.62,hjelm('steel',kam='red')),(0,.10,stovler()),(1,-.30,bok()),(1,.66,krukke()),(2,-.55,skrin()),(2,.35,brett('red'))],
 2:[(0,-.66,hjelm('steel',kam='red')),(0,-.32,hjelm('bronze')),(0,.02,stovler()),(0,.34,skaal()),(0,.68,hjelm('iron')),(1,-.68,krukke()),(1,-.50,krukke('blue')),(1,-.20,bok()),(1,.18,handske()),(1,.50,skjold()),(1,.76,krukke('green')),(2,-.62,skrin()),(2,-.26,brett('red')),(2,.10,skrin()),(2,.44,brett('green')),(2,.74,skaal())]}
def hylle(k):
    Y=(1.42,.80,.16);P=[(box((s*.93,.98,0),(.045,.98,.20),.01),'wood',dict(g=0+(s>0),tex=lambda p,n:ved(p,n)+.05)) for s in(-1,1)]+[(box((0,.98,-.185),(.90,.96,.015)),'wood',dict(g=2,tex=lambda p,n:-.22+pl(p,n)))]+[(box((0,y-.03,0),(.90,.028,.20),.004),'wood',dict(g=3+i,tex=lambda p,n:.10+ved(p,n))) for i,y in enumerate(Y)]+[(box((0,1.99,0),(1.0,.045,.225),.012),'wood',dict(g=7,tex=lambda p,n:.18+ved(p,n)))]+[(box((0,y-.03,.205),(.90,.012,.008)),'gold',dict(g=8,sp=.8)) for y in Y]
    for j,(r,x,T) in enumerate(FYLL[k]):P+=flytt(T,(x,Y[r],.02),1.0,dg=20+j*5)
    return P
def dukke_(full):
    P=[(box((0,.05,0),(.22,.05,.22),.02),'wood',dict(g=0,tex=ved)),(cap((0,.05,0),(0,1.05,0),.035),'wood',dict(g=1,tex=ved)),(cap((-.24,1.22,0),(.24,1.22,0),.035),'wood',dict(g=2,tex=ved)),(cap((0,1.05,0),(0,1.42,0),.035),'wood',dict(g=1,tex=ved))]
    if full:P+=[(ell((0,1.08,0),(.215,.22,.15)),'steel',dict(g=10,sp=.9,tex=lambda p,n:(np.where(abs(p[:,1]-.95)<.012,-.3,0)+np.where(abs(p[:,0])<.012,.2,0),(np.hypot(p[:,0],p[:,1]-1.10)<.045)&(p[:,2]>0),'gold'))),(cone(.70,.95,.24,.17,sq=.8),'steel',dict(g=11,tex=lambda p,n:np.where((np.floor(p[:,1]*38)+np.floor(np.arctan2(p[:,0],p[:,2])*9))%2==0,-.2,.05)))]+[(ell((s*.26,1.24,0),(.11,.085,.12)),'steel',dict(g=12+s,sp=.9,tex=lambda p,n:np.where(p[:,1]<1.20,.25,0))) for s in(-1,1)]+flytt(hjelm('steel',kam='red'),(0,1.38,0),1.05,dg=20)
    return P
def deler():
    J={}
    def zx(n,P,F=[]):J[n+'Z']=(P,F,0.);J[n+'X']=(P,F,np.pi/2)
    for k in(0,1,2):zx(f'hvelv{k}',hylle(k))
    J['rustning0']=(dukke_(0),[],.6);J['rustning1']=(dukke_(1),[],.6)
    # våpenbrett på veggen: tomme kroker eller fullt
    br=[(box((0,1.45,.02),(.80,.42,.025),.01),'wood',dict(g=0,tex=lambda p,n:-.05+pl(p,n)))]+[(box((0,y,.05),(.84,.030,.02),.006),'bronze',dict(g=1,sp=.8)) for y in(1.05,1.86)]+[(cap((x,1.72,.05),(x,1.74,.13),.016),'iron',dict(g=2)) for x in(-.55,-.18,.18,.55)]
    zx('vaapen0',br);zx('vaapen1',br+flytt(sverd(.66),(-.55,1.08,.10),dg=10)+flytt(sverd(.62,'bronze','iron'),(-.18,1.10,.10),dg=14)+flytt(skjold(),(.18,1.32,.09),1.,dg=18)+flytt([(cap((0,0,0),(0,.70,0),.018),'wood',dict(g=0)),(lambda p:np.maximum(np.maximum(np.hypot(p[:,0]+.02,p[:,1]-.56)-.17,-p[:,0]),abs(p[:,2])-.018),'steel',dict(g=1,sp=1))],(.52,1.08,.10),dg=22))
    # skattekiste: lukket, åpen med gull
    ki=[(box((0,.18,0),(.36,.18,.24),.012),'wood',dict(g=0,tex=pl))]+[(box((x,.18,0),(.035,.19,.25),.006),'iron',dict(g=1,sp=.6,tex=lambda p,n:.1+ru(p,n))) for x in(-.27,.27)]
    lk=lambda p:np.maximum(np.hypot(p[:,1]-.36,p[:,2])-.245,np.maximum(abs(p[:,0])-.36,.36-p[:,1]))
    zx('kiste0',ki+[(lk,'wood',dict(g=3,tex=lambda p,n:.06+pl(p,n)+np.where(abs(abs(p[:,0])-.27)<.035,-.25,0)))]+laas(0,.34,.25))
    A=rx(-1.35);o=np.array([0,.36,-.24]);sg=lambda p:(p-o)@A+o
    zx('kiste1',ki+[(lambda p:np.maximum(lk(sg(p)),.0-(np.hypot(sg(p)[:,1]-.36,sg(p)[:,2])-.205)),'wood',dict(g=3,tex=lambda p,n:.06+pl(sg(p),n))),(lambda p:np.maximum(ell((0,.34,0),(.33,.14,.22))(p),.30-p[:,1]),'gold',dict(g=4,sp=1,tex=lambda p,n:.06+.3*np.sin(p[:,0]*71+p[:,1]*30)*np.sin(p[:,2]*67))),(ell((.14,.46,.04),(.045,)*3),'red',dict(g=5,sp=1)),(ell((-.10,.47,.08),(.040,)*3),'arc',dict(g=6,em=.4))])
    # disk med vekt, der du åpner lageret
    zx('disk',[(box((0,.36,0),(.80,.36,.22),.012),'wood',dict(g=0,tex=lambda p,n:-.05+pl(p,n))),(box((0,.75,0),(.87,.035,.28),.012),'wood',dict(g=1,tex=lambda p,n:.15+ved(p,n)))]+[(box((x,.36,.225),(.03,.34,.012)),'bronze',dict(g=2,sp=.7)) for x in(-.70,0,.70)]+flytt([(box((0,.02,0),(.09,.02,.06),.01),'gold',dict(g=0,sp=1)),(cap((0,.03,0),(0,.36,0),.014),'gold',dict(g=1,sp=1)),(cap((-.17,.33,0),(.17,.37,0),.012),'gold',dict(g=2,sp=1))]+[q for x,y in((-.17,.33),(.17,.37)) for q in((cone(y-.21,y-.17,.05,.085),'gold',dict(g=3,sp=1)),(cap((x*.0+0,0,0),(0,.001,0),.0001),'gold',dict(g=3)))][:0]+[(lambda p,x=x,y=y:np.maximum(ell((x,y-.17,0),(.085,.045,.085))(p),p[:,1]-y+.17),'gold',dict(g=3,sp=1)) for x,y in((-.17,.33),(.17,.37))]+[(cap((x,y,0),(x+dx,y-.17,0),.006),'gold',dict(g=4)) for x,y in((-.17,.33),(.17,.37)) for dx in(-.07,.07)],(.38,.785,0),dg=30)+[(box((-.35,.80,.02),(.19,.018,.14),.005),'leather',dict(g=40)),(box((-.35,.822,.02),(.17,.010,.12)),'bone',dict(g=41,tex=lambda p,n:np.where((p[:,2]*26)%1<.25,-.35,.1)-np.where(abs(p[:,0]+.35)<.008,.5,0))),(cap((-.12,.79,.05),(-.05,.92,.0),.008,.018),'hair',dict(g=42))])
    # ------------------------------------------------ smia
    mur=lambda p,n:cr(p,n)-np.where((p[:,1]*4.2)%1<.09,.42,0)-np.where((p[:,0]*2.1+np.floor(p[:,1]*4.2)*.5)%1<.06,.42,0)
    esse=[(lambda p:np.maximum(box((0,.42,0),(.90,.42,.48),.02)(p),-box((0,.40,.42),(.42,.22,.40),.02)(p)),'stone',dict(g=0,tex=mur)),(box((0,.86,.0),(.96,.045,.53),.012),'stone',dict(g=1,tex=lambda p,n:.10+cr(p,n))),
        (lambda p:np.maximum(ell((0,.90,.05),(.52,.10,.34))(p),.88-p[:,1]),'fire',dict(g=2,em=.34)),(lambda p:np.maximum(ell((0,.22,.15),(.36,.10,.24))(p),.18-p[:,1]),'fire',dict(g=3,em=.30))]+[(ell((.40*np.cos(i*2.4)*np.sqrt(i/15),.955-.03*(i%2),.05+.25*np.sin(i*2.4)*np.sqrt(i/15)),(.075,.05,.065)),('dark','fire','fire')[i%3],dict(g=20+i,em=(0,.62,.82)[i%3])) for i in range(15)]+[(ell((-.24+.12*i,.29,.24-.05*(i%2)),(.06,.045,.05)),('fire','dark')[i%2],dict(g=40+i,em=(.6,0)[i%2])) for i in range(5)]+[
        (lambda p:np.maximum(np.maximum(abs(p[:,0])-.80+.62*np.clip(p[:,1]-1.62,0,.8),abs(p[:,2]+.12)-.40+.28*np.clip(p[:,1]-1.62,0,.8)),np.maximum(1.62-p[:,1],p[:,1]-2.42))*.8,'stone',dict(g=4,tex=mur)),(box((0,1.62,-.10),(.86,.05,.44),.012),'bronze',dict(g=5,sp=.7,tex=lambda p,n:ru(p,n)-.05)),(box((0,1.2,-.42),(.80,.42,.06),.01),'stone',dict(g=6,tex=lambda p,n:-.18+mur(p,n)))]+[(box((s*.74,1.24,.18),(.06,.36,.06),.01),'stone',dict(g=7,tex=cr)) for s in(-1,1)]+[(box((0,1.62,.35),(.10,.12,.02)),'gold',dict(g=8,sp=1))]
    zx('esse',esse,[[0,1.0,.1,1.2],[-.28,.98,.1,.8],[.28,.98,.1,.8]])
    am=[(cone(.0,.42,.28,.25,fold=.01,n=9),'wood',dict(g=0,tex=lambda p,n:np.where((np.arctan2(p[:,0],p[:,2])*4)%1<.14,-.3,.02))),(tor((0,.32,0),.262,.022),'iron',dict(g=1,sp=.7)),(box((0,.47,0),(.17,.05,.12),.015),'iron',dict(g=2,sp=.8)),(box((0,.56,0),(.09,.07,.075),.02),'iron',dict(g=3,sp=.8)),(box((-.02,.68,0),(.24,.065,.095),.012),'iron',dict(g=4,sp=1,tex=lambda p,n:.10+np.where(p[:,1]>.735,.25,0))),(cap((.20,.695,0),(.44,.72,0),.055,.008),'iron',dict(g=5,sp=1,tex=lambda p,n:.15+0*p[:,0]))]
    zx('ambolt',am+[(box((-.05,.755,0),(.20,.012,.022)),'fr',dict(g=6,em=.55)),(cap((.02,.80,.10),(-.22,.84,.16),.014),'wood',dict(g=7)),(box((.06,.80,.09),(.045,.04,.06),.008),'steel',dict(g=8,sp=1))])
    J['kar']=([(lambda p:np.maximum(np.maximum(np.hypot(p[:,0],p[:,2])-.30,abs(p[:,1]-.26)-.26),-np.maximum(np.hypot(p[:,0],p[:,2])-.25,.40-p[:,1])),'wood',dict(g=0,tex=lambda p,n:np.where((np.arctan2(p[:,2],p[:,0])/np.pi*7)%1<.10,-.32,.04))),(tor((0,.12,0),.305,.018),'iron',dict(g=1,sp=.7)),(tor((0,.42,0),.305,.018),'iron',dict(g=2,sp=.7)),(lambda p:np.maximum(np.hypot(p[:,0],p[:,2])-.255,abs(p[:,1]-.42)-.01),'petrol',dict(g=3,sp=1,tex=lambda p,n:.10+.25*np.sin(np.hypot(p[:,0]-.05,p[:,2])*60)))],[],0.)
    zx('slipestein',[(lambda p:np.maximum(np.hypot(p[:,1]-.52,p[:,0])-.33,abs(p[:,2])-.07),'stone',dict(g=0,tex=lambda p,n:.10+cr(p,n)+np.where(np.hypot(p[:,1]-.52,p[:,0])>.31,.15,0))),(cap((0,.52,-.22),(0,.52,.26),.022),'iron',dict(g=1,sp=.8)),(cap((0,.52,.26),(.13,.44,.26),.016),'iron',dict(g=2)),(cap((.13,.44,.26),(.13,.44,.36),.020),'wood',dict(g=3))]+[(cap((s*.30,.02,z),(0,.52,z),.030),'wood',dict(g=4,tex=ved)) for s in(-1,1) for z in(-.16,.16)])
    J['belg']=([(lambda p:np.maximum(abs(p[:,0])-.30*np.clip((p[:,2]+.42)/.55,.12,1),np.maximum(abs(p[:,1]-.42)-(.05+.17*np.clip((p[:,2]+.42)/.8,0,1)),abs(p[:,2])-.42))*.8,'leather',dict(g=0,tex=lambda p,n:np.where((p[:,1]*17)%1<.35,-.30,.08))),(box((0,.63,.04),(.29,.022,.38),.01),'wood',dict(g=1,tex=ved)),(cap((0,.64,.40),(0,.80,.60),.022),'wood',dict(g=2)),(cap((0,.42,-.40),(0,.46,-.66),.045,.030),'bronze',dict(g=3,sp=.8)),(box((0,.12,.05),(.22,.12,.05),.01),'wood',dict(g=4))],[],np.pi/2)
    zx('verktoy',[(box((0,1.50,.02),(.62,.035,.022),.006),'wood',dict(g=0,tex=ved))]+[q for i,x in enumerate((-.48,-.22,.05,.32,.52)) for q in([(cap((x,1.46,.06),(x,1.08,.06),.015),'wood' if i%2==0 else 'iron',dict(g=1+i)),(box((x,1.06,.06),(.075,.038,.035),.008),'steel',dict(g=6+i,sp=1))] if i%2==0 else [(cap((x-.03,1.46,.06),(x+.035,1.04,.06),.012),'iron',dict(g=1+i,sp=.8)),(cap((x+.03,1.46,.06),(x-.035,1.04,.06),.012),'iron',dict(g=6+i,sp=.8))])])
    J['barrer']=([(box((-.16+.17*i,.05,0),(.07,.045,.24),.014),'iron',dict(g=i,sp=1,tex=lambda p,n:.15+0*p[:,0])) for i in range(3)]+[(box((0,.145,-.10+.18*i),(.24,.045,.07),.014),'bronze',dict(g=4+i,sp=1)) for i in range(2)]+[(box((-.05,.235,0),(.07,.045,.22),.014),'gold',dict(g=7,sp=1))],[],.3)
    # enchanting: runestein med sjeleflamme
    J['runebord']=([(lambda p:np.maximum(np.hypot(p[:,0],p[:,2])-.46,abs(p[:,1]-.06)-.06),'stone',dict(g=0,tex=cr)),(cone(.10,.66,.20,.17,fold=.02,n=6),'stone',dict(g=1,tex=fl)),(lambda p:np.maximum(np.hypot(p[:,0],p[:,2])-.44,abs(p[:,1]-.72)-.055),'stone',dict(g=2,tex=lambda p,n:(.08+cr(p,n),((abs(np.hypot(p[:,0],p[:,2])-.36)<.018)|((np.hypot(p[:,0],p[:,2])>.20)&(np.hypot(p[:,0],p[:,2])<.32)&(((np.arctan2(p[:,2],p[:,0])/np.pi*4)%1)<.16)))&(p[:,1]>.76),'soul')))]+[(cap((np.cos(a)*.40,.76,np.sin(a)*.40),(np.cos(a)*.40,.90,np.sin(a)*.40),.026),'bone',dict(g=3)) for a in(.8,2.9,5.0)]+[(ell((np.cos(a)*.40,.95,np.sin(a)*.40),(.017,.040,.017)),'soul',dict(g=4,em=.85)) for a in(.8,2.9,5.0)]+[(lambda p:(abs(p[:,0])/.8+abs(p[:,1]-1.06)/1.6+abs(p[:,2])/.8-.095)*.55,'soul',dict(g=5,em=.72))],[],0.)
    # hederspodiet: ett sett per legendarisk gjenstand
    pod=[(box((0,.07,0),(.42,.07,.42),.015),'stone',dict(g=0,tex=cr)),(box((0,.40,0),(.30,.28,.30),.015),'stone',dict(g=1,tex=lambda p,n:.06+cr(p,n))),(box((0,.70,0),(.36,.04,.36),.012),'gold',dict(g=2,sp=.8,tex=lambda p,n:-.12+0*p[:,0])),(ell((0,.75,0),(.31,.07,.31)),'red',dict(g=3,tex=lambda p,n:np.where(abs(abs(p[:,0])-abs(p[:,2]))<.012,-.25,0)))]
    J['trofe0']=(pod,[],0.);J['trofe1']=(pod+flytt(sverd(.78,'steel','gold'),(0,.72,0),1.05,dg=10)+[(box((0,1.04,.012),(.012,.28,.006)),'fire',dict(g=30,em=.7))],[],.78)
    # tepper: dekker flekkene i gulvet
    def teppe(w,d,m):return [(box((0,.012,0),(w,.012,d)),m,dict(g=0,tex=lambda p,n:(-.42+.10*np.sin(p[:,0]*70)*np.sin(p[:,2]*70),(np.maximum(abs(p[:,0])-w,abs(p[:,2])-d)>-.13)&(np.maximum(abs(p[:,0])-w,abs(p[:,2])-d)<-.07)|((abs(p[:,0])/.55+abs(p[:,2])/.42>.92)&(abs(p[:,0])/.55+abs(p[:,2])/.42<1.05)),'gold')))]
    J['teppe']=(teppe(1.9,1.25,'red'),[],0.)
    J['jernplate']=([(box((x*1.02,.012,z*1.02),(.49,.012,.49),.0),'iron',dict(g=5+int(x*2+z*7),tex=lambda p,n,x=x,z=z:-.16+ru(p,n)+np.where(np.hypot(abs(p[:,0]-x*1.02)-.40,abs(p[:,2]-z*1.02)-.40)<.035,.45,0))) for x in(-1,0,1) for z in(-.5,.5)],[],0.)
    return J
_J=None
def prj(n):
    global _J
    if _J is None:_J=deler()
    P,F,yaw=_J[n];r=raw(P,yaw,1.,210,220,105,170,rad=2.4,hgt=2.9,depth=True);R_=ry(yaw);r['fl']=[[*np.round(R_@np.array(f[:3]),3).tolist(),f[3]] for f in F];return r
