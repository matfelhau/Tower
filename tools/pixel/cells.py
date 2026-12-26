"""Rekvisitter til The Endless Cells. Én del = én rute (1 x 1), så celler settes sammen i alle størrelser. Z-deler går langs x-aksen og ser mot +z, X-deler er vridd en kvart gang."""
from export import *
from env import cr,fl,skull_,bones
ru=lambda p,n:np.where((np.sin(p[:,0]*53+p[:,1]*31)*np.sin(p[:,1]*67+p[:,2]*41))>.62,-.22,.05)
def rustet(p,n):return ru(p,n),(np.sin(p[:,1]*9+p[:,0]*23)*np.sin(p[:,1]*17+2))>.66,'rust'
def stenger(x0,x1,y0,y1,z=0,n=4,g=10,r=.024,mat='iron'):
    d=(x1-x0)/n;return [(cap((x0+d*(i+.5),y0,z),(x0+d*(i+.5),y1,z),r),mat,dict(g=g+i%2,sp=.9,tex=lambda p,n:(.22+rustet(p,n)[0],)+rustet(p,n)[1:])) for i in range(n)]
def tverr(x0,x1,ys,z=0,g=14,h=.030,d=.030):return [(box(((x0+x1)/2,y,z),((x1-x0)/2,h,d),.006),'iron',dict(g=g,sp=.7,tex=lambda p,n:(.12+rustet(p,n)[0],)+rustet(p,n)[1:])) for y in ys]
def ledd(a,b,n,mat='iron',g=30,r=.045):
    """Lenke av ringer som står vekselvis på tvers"""
    a,b=np.array(a,float),np.array(b,float);d=(b-a)/np.linalg.norm(b-a);s=np.cross(d,[0,0,1.]);s=s/np.linalg.norm(s) if np.linalg.norm(s)>1e-6 else np.array([1.,0,0]);w=np.cross(d,s);P=[]
    for i in range(n):
        c=a+(b-a)*(i+.5)/n;u=s if i%2 else w;v=np.cross(d,u);L=np.linalg.norm(b-a)/n*.62
        P.append((lambda p,c=c,u=u,v=v,L=L:np.hypot(np.hypot((p-c)@u,np.maximum(abs((p-c)@d)-L*.5,0))-r*.62,(p-c)@v)-.013,mat,dict(g=g+i%2,sp=.9,tex=lambda p,n:.15+0*p[:,0])))
    return P
H=1.86
plank=lambda p,n:np.where((p[:,0]*7)%1<.10,-.32,.02)+.06*np.sin(p[:,1]*40+p[:,2]*31)
def laas(x,y,z,g=20):return [(box((x,y,z),(.085,.105,.045),.012),'iron',dict(g=g,sp=.7,tex=lambda p,n:.10+ru(p,n))),(box((x,y-.01,z+.045),(.014,.034,.01)),'dark',dict(g=g+1)),(tor((x,y+.055,z+.045),.022,.012),'gold',dict(g=g+2,sp=.9))]
def deler():
    J={}
    def zx(n,P,F=[]):J[n+'Z']=(P,F,0.);J[n+'X']=(P,F,np.pi/2)
    # gitter
    zx('gitter',stenger(-.5,.5,.04,H+.10,n=4)+tverr(-.5,.5,(.05,.98,H)))
    # celledør, lukket og åpen (svinger innover rundt venstre kant)
    karm=[(box((s*.47,.98,0),(.045,.98,.055),.01),'iron',dict(g=1+(s>0),sp=.6,tex=lambda p,n:.02+ru(p,n))) for s in(-1,1)]+[(box((0,H+.06,0),(.50,.055,.055),.01),'iron',dict(g=3,sp=.6,tex=lambda p,n:.10+ru(p,n)))]
    doer=stenger(-.41,.41,.10,H-.06,n=4,g=10)+tverr(-.42,.42,(.11,.80,1.14,H-.08))+[(box((.0,.97,0),(.42,.15,.018),.004),'iron',dict(g=16,sp=.5,tex=lambda p,n:ru(p,n)-.05))]+laas(.30,.97,.035)
    zx('celledor',karm+doer)
    o=np.array([-.42,0,0])
    def sving(P,v=1.25):
        out=[];R=ry(v)
        for f,m,d in P:
            d=dict(d);T=d.get('tex')
            if T:d['tex']=lambda p,n,T=T,R=R:T((p-o)@R+o,n)
            out.append((lambda p,f=f,R=R:f((p-o)@R+o),m,d))
        return out
    zx('celleaapen',karm+sving(doer))
    for i,v in enumerate((.18,.55,.98),1):zx(f'celledor{i}',karm+sving(doer,v))   # på vei opp: langsom start, rask midt
    # skillevegg av grov stein, lavere enn gitteret
    zx('skille',[(box((0,.86,0),(.50,.86,.10),.02),'stone',dict(g=0,tex=lambda p,n:cr(p,n)-np.where((p[:,1]*3.2)%1<.08,.42,0)-np.where((p[:,0]*1.7+np.floor(p[:,1]*3.2)*.5)%1<.05,.42,0))),(box((0,1.76,0),(.52,.055,.135),.015),'stone',dict(g=1,tex=lambda p,n:.12+cr(p,n)))])
    # port: tre deler, midten er bred. Heises opp i en stolpe på hver side.
    st=lambda s:[(box((s,1.12,0),(.17,1.12,.20),.02),'stone',dict(g=40,tex=lambda p,n:cr(p,n)-np.where((p[:,1]*3.2)%1<.08,.42,0))),(box((s,2.28,0),(.21,.07,.24),.015),'stone',dict(g=41,tex=lambda p,n:.12+cr(p,n))),(box((s,.07,0),(.21,.07,.24),.015),'stone',dict(g=42,tex=cr))]
    def rist(y):return [(cap((x,.02+y,0),(x,2.0,0),.033),'iron',dict(g=10+i%2,sp=.9,tex=lambda p,n:(.18+rustet(p,n)[0],)+rustet(p,n)[1:])) for i,x in enumerate(np.linspace(-1.12,1.12,9))]+[(cap((x,.10+y,0),(x,.0+y,0),.040,.004),'steel',dict(g=12)) for x in np.linspace(-1.12,1.12,9)]+[(box((0,yy,0),(1.2,.034,.042),.006),'iron',dict(g=14,sp=.6,tex=lambda p,n:.10+ru(p,n))) for yy in(.42+y,1.02+y,1.62+y) if yy<2.02]
    top=[(box((0,2.12,0),(1.22,.12,.14),.015),'stone',dict(g=43,tex=lambda p,n:cr(p,n)-np.where((p[:,0]*1.6)%1<.05,.4,0)))]+skull_(0,2.36,.02,0,1.1,50)
    zx('port3',st(-1.35)+st(1.35)+top+rist(0)+laas(0,1.02,.05,24));zx('port3aapen',st(-1.35)+st(1.35)+top+rist(1.52))
    for i,y in enumerate((.12,.55,1.10),1):zx(f'port3_{i}',st(-1.35)+st(1.35)+top+rist(y)+(laas(0,1.02+y,.05,24) if i<2 else []))
    # spak på stolpe: nede (av) og oppe (på). Skålen lyser når den er på.
    def spak(on):
        a=(on-.5)*1.5;d=np.array([0,np.cos(a),np.sin(a)]);b=np.array([0,.82,.0]);t=b+d*.48
        return [(box((0,.07,0),(.24,.07,.24),.02),'stone',dict(g=0,tex=cr)),(box((0,.42,0),(.15,.34,.15),.015),'stone',dict(g=1,tex=lambda p,n:cr(p,n)-np.where((p[:,1]*4.2)%1<.10,.35,0))),(box((0,.80,0),(.18,.055,.21),.012),'iron',dict(g=2,sp=.6,tex=lambda p,n:.15+ru(p,n))),(cap(b,t,.030,.026),'steel',dict(g=3,sp=1)),(ell(t,(.062,)*3),'red' if on<.6 else 'gold',dict(g=4,sp=1)),(ell((0,.60,.155),(.052,.052,.02)),'fire' if on>.6 else 'dark',dict(g=5,em=.75 if on>.6 else 0)),(tor((0,.60,.150),.062,.016),'bronze',dict(g=6,sp=.8))]
    J['spak']=(spak(0),[],0.);J['spakpaa']=(spak(1),[],0.);J['spak1']=(spak(.32),[],0.);J['spak2']=(spak(.72),[],0.)
    # hengebur over grop
    ring=lambda y,r,g,w=.035:(lambda p:np.hypot(np.hypot(p[:,0],p[:,2])-r,p[:,1]-y)-w,'rust',dict(g=g,sp=.7,tex=lambda p,n:.10+ru(p,n)))
    bur=[(lambda p:np.maximum(np.hypot(p[:,0],p[:,2])-.50,abs(p[:,1]-.62)-.035),'wood',dict(g=0,tex=plank)),ring(.62,.51,1,.045),ring(1.28,.51,2),ring(1.80,.46,3)]+[(cap((np.cos(a)*.51,.62,np.sin(a)*.51),(np.cos(a)*.47,1.80,np.sin(a)*.47),.022),'iron',dict(g=10+i%2,sp=.9,tex=lambda p,n:.22+ru(p,n))) for i,a in enumerate(np.arange(12)/12*2*np.pi) if i not in(2,3)]+[(cap((np.cos(a)*.46,1.80,np.sin(a)*.46),(0,2.16,0),.024),'iron',dict(g=12+i%2,sp=.9,tex=lambda p,n:.18+ru(p,n))) for i,a in enumerate(np.arange(6)/6*2*np.pi)]+[(tor((0,2.24,0),.075,.024),'iron',dict(g=14,sp=.8))]+ledd((0,2.30,0),(0,3.35,0),8,g=30,r=.062)
    J['bur']=(bur,[],0.)
    J['grop']=([(lambda p:np.maximum(np.maximum(np.hypot(p[:,0],p[:,2])-1.12,.92-np.hypot(p[:,0],p[:,2])),abs(p[:,1]-.05)-.05),'stone',dict(g=0,tex=lambda p,n:.06+cr(p,n)-np.where(((np.arctan2(p[:,2],p[:,0])/np.pi*9)%1)<.08,.4,0))),(lambda p:np.maximum(np.hypot(p[:,0],p[:,2])-.93,abs(p[:,1]-.004)-.004),'dark',dict(g=1,tex=lambda p,n:-.95+0*p[:,0]))],[],0.)
    # cellens innbo
    straa=lambda p,n:.10+.28*np.sin(p[:,0]*61+p[:,2]*37)*np.sin(p[:,2]*53-p[:,0]*21)
    zx('brisk',[(box((0,.30,0),(.46,.035,.24),.01),'wood',dict(g=0,tex=plank))]+[(box((x,.14,z),(.03,.14,.03)),'wood',dict(g=1)) for x in(-.42,.42) for z in(-.20,.20)]+[(lambda p:np.maximum(ell((0,.35,0),(.45,.075,.23))(p),.30-p[:,1]),'leather',dict(g=2,tex=lambda p,n:.02+.14*np.sin(p[:,0]*22+np.sin(p[:,2]*16)))),(ell((-.33,.42,0),(.10,.055,.17)),'bone',dict(g=3,tex=lambda p,n:-.18+.1*np.sin(p[:,2]*40)))])
    J['halm']=([(lambda p:np.maximum(ell((0,-.02,0),(.46,.13,.40))(p)+.022*np.sin(p[:,0]*29+p[:,2]*17)*np.sin(p[:,2]*31),-p[:,1])*.7,'gold',dict(g=0,tex=lambda p,n:-.24+straa(p,n)))]+[(cap((np.cos(a)*.34,.03,np.sin(a)*.30),(np.cos(a)*.52,.05+.03*(i%3),np.sin(a+.3)*.46),.012),'gold',dict(g=1+i%2,tex=lambda p,n:-.05+0*p[:,0])) for i,a in enumerate(np.arange(9)*.72)],[],0.)
    J['botte']=([(lambda p:np.maximum(np.hypot(p[:,0],p[:,2])-.13-.10*p[:,1],np.maximum(abs(p[:,1]-.15)-.15,-(np.hypot(p[:,0],p[:,2])-.10-.10*p[:,1])*(p[:,1]>.05))),'wood',dict(g=0,tex=lambda p,n:np.where(((np.arctan2(p[:,2],p[:,0])/np.pi*6)%1)<.12,-.3,.05))),(tor((0,.09,0),.142,.014),'iron',dict(g=1)),(tor((0,.23,0),.156,.014),'iron',dict(g=2))],[],0.)
    zx('lenker',[(box((s*.26,1.62,.03),(.05,.05,.03),.01),'iron',dict(g=1,sp=.6)) for s in(-1,1)]+ledd((-.26,1.58,.07),(-.20,1.02,.10),6,g=30)+ledd((.26,1.58,.07),(.31,.86,.10),8,g=32)+[(tor((-.20,.96,.10),.065,.022,(1,1,.8)),'iron',dict(g=34,sp=.9)),(tor((.31,.80,.10),.065,.022,(1,1,.8)),'iron',dict(g=35,sp=.9))])
    # vaktrom
    J['vaktbord']=([(box((0,.52,0),(.70,.045,.40),.012),'wood',dict(g=0,tex=lambda p,n:np.where((p[:,2]*6)%1<.10,-.32,.04)+.06*np.sin(p[:,0]*37)))]+[(box((x,.24,z),(.05,.24,.05),.01),'wood',dict(g=1,tex=lambda p,n:-.05+0*p[:,0])) for x in(-.60,.60) for z in(-.31,.31)]+[(box((.0,.572,.10),(.20,.006,.14)),'bone',dict(g=2,tex=lambda p,n:np.where((p[:,2]*22)%1<.25,-.35,.05))),(cone(.565,.70,.055,.065),'bronze',dict(g=3,sp=.8)),(box((.42,.60,-.10),(.075,.03,.075),.01),'iron',dict(g=4)),(box((.42,.72,-.10),(.052,.085,.052),.01),'fire',dict(g=5,em=.8)),(box((.42,.82,-.10),(.075,.025,.075),.01),'iron',dict(g=6)),(tor((.42,.88,-.10),.045,.013),'iron',dict(g=7))]+[(cap((-.42+.05*i,.575,.16),(-.36+.05*i,.575,.27),.012),'gold',dict(g=8,sp=1)) for i in(0,1,2)]+[(tor((-.40,.578,.13),.055,.012,(1,.3,1)),'iron',dict(g=9,sp=1))],[[.42,.75,-.1,.7]],0.)
    J['krakk']=([(lambda p:np.maximum(np.hypot(p[:,0],p[:,2])-.19,abs(p[:,1]-.34)-.03),'wood',dict(g=0,tex=plank))]+[(cap((np.cos(a)*.09,.33,np.sin(a)*.09),(np.cos(a)*.17,.01,np.sin(a)*.17),.025),'wood',dict(g=1,tex=lambda p,n:-.06+0*p[:,0])) for a in(.4,2.5,4.6)],[],0.)
    zx('nokler',[(box((0,1.45,.03),(.40,.13,.025),.01),'wood',dict(g=0,tex=lambda p,n:np.where((p[:,1]*9)%1<.12,-.25,.04)))]+[q for i,x in enumerate((-.27,-.09,.09,.27)) if i!=2 for q in((tor((x,1.42,.08),.042,.012,(1,1,.6)),'gold' if i==0 else 'iron',dict(g=2+i,sp=1)),(cap((x,1.38,.08),(x,1.20,.08),.013),'gold' if i==0 else 'iron',dict(g=2+i,sp=1)),(box((x+.03,1.22,.08),(.03,.012,.01)),'gold' if i==0 else 'iron',dict(g=2+i,sp=1)))]+[(cap((.09,1.45,.04),(.09,1.43,.10),.012),'iron',dict(g=8))])
    # forhør
    J['benk_strekk']=([(box((0,.52,0),(.36,.05,.86),.012),'wood',dict(g=0,tex=lambda p,n:np.where((p[:,0]*8)%1<.10,-.34,-.02)-np.where((np.sin(p[:,0]*17)*np.sin(p[:,2]*9+1))>.55,.12,0)))]+[(box((x,.25,z),(.045,.25,.045)),'wood',dict(g=1,tex=lambda p,n:-.08+0*p[:,0])) for x in(-.31,.31) for z in(-.76,.76)]+[(cap((-.46,.66,z),(.46,.66,z),.065),'wood',dict(g=2+i,tex=lambda p,n:np.where(((np.arctan2(p[:,1]-.66,p[:,2]-np.sign(p[:,2])*.86)/np.pi*3)%1)<.2,-.25,.06))) for i,z in enumerate((-.86,.86))]+[(cap((.46,.66,.86+.19*np.sin(a)),(.46,.66+.19*np.cos(a),.86),.014),'iron',dict(g=5)) for a in(0,)]+[(cap((.46,.66-.18*np.cos(a),.86-.18*np.sin(a)),(.46,.66+.18*np.cos(a),.86+.18*np.sin(a)),.018),'iron',dict(g=5,sp=.8)) for a in(.3,1.35,2.4)]+[q for s in(-1,1) for q in ledd((s*.15,.70,.80),(s*.15,.60,.42),4,g=30+s)+[(tor((s*.15,.60,.36),.055,.018,(1,.6,1)),'iron',dict(g=34+s,sp=.9))]],[],0.)
    J['glodepanne']=([(cap((np.cos(a)*.12,.42,np.sin(a)*.12),(np.cos(a)*.25,.0,np.sin(a)*.25),.022),'iron',dict(g=1,sp=.7)) for a in(.5,2.6,4.7)]+[(cone(.40,.60,.15,.30),'iron',dict(g=2,sp=.7,tex=lambda p,n:.08+ru(p,n))),(lambda p:np.maximum(ell((0,.58,0),(.26,.09,.26))(p)+.02*np.sin(p[:,0]*41)*np.sin(p[:,2]*37),.56-p[:,1]),'fire',dict(g=3,em=.62)),(cap((.05,.62,.02),(.42,.98,.16),.015),'iron',dict(g=4,sp=1)),(cap((-.04,.62,.05),(-.12,1.04,.36),.015),'iron',dict(g=5,sp=1)),(cap((.32,.885,.12),(.46,1.02,.175),.026),'leather',dict(g=6)),(cap((-.10,.94,.28),(-.13,1.09,.39),.026),'leather',dict(g=6))],[[0,.75,0,.9]],0.)
    # beslaglagt gods: bur med skatter
    zx('godsbur',[(box((0,.05,-.10),(.48,.05,.34),.01),'wood',dict(g=0,tex=plank)),(box((0,.62,-.10),(.46,.02,.31)),'wood',dict(g=1,tex=plank))]+stenger(-.47,.47,.08,1.22,.24,5,g=10,r=.020)+tverr(-.48,.48,(.10,.66,1.23),.24)+[(box((0,1.25,-.10),(.49,.03,.36),.01),'iron',dict(g=16,tex=lambda p,n:.10+ru(p,n)))]+[(box((s*.47,.65,-.42),(.03,.62,.03)),'iron',dict(g=17)) for s in(-1,1)]+[(ell((-.24,.14,-.05),(.16,.10,.14)),'gold',dict(g=20,sp=1,tex=lambda p,n:.15*np.sin(p[:,0]*70)*np.sin(p[:,2]*63))),(box((.20,.22,-.10),(.17,.13,.13),.02),'leather',dict(g=21,tex=lambda p,n:np.where(abs(p[:,0]-.20)<.02,.35,0))),(ell((-.22,.74,-.10),(.10,.12,.10)),'steel',dict(g=22,sp=1)),(cap((.05,.66,-.20),(.30,1.14,-.20),.022),'steel',dict(g=23,sp=1)),(ell((.28,.71,-.02),(.07,.07,.07)),'red',dict(g=24,sp=1,em=.0))]+laas(.0,.66,.27))
    # isolat: jerndør med luke som gløder
    jernkarm=[(box((s*.56,1.0,0),(.12,1.0,.17),.02),'stone',dict(g=1+(s>0),tex=lambda p,n:cr(p,n)-np.where((p[:,1]*3.2)%1<.08,.4,0))) for s in(-1,1)]+[(box((0,2.08,0),(.70,.12,.19),.02),'stone',dict(g=3,tex=cr))]
    jern=[(box((0,.98,0),(.44,.96,.06),.01),'iron',dict(g=4,sp=.6,tex=lambda p,n:(ru(p,n)+np.where((p[:,1]*2.2)%1<.05,-.35,0),(np.hypot(((p[:,0]*5+.5)%1-.5),((p[:,1]*2.2)%1-.14)*2.3)<.16),'steel'))),(box((0,1.50,.065),(.20,.075,.02),.008),'iron',dict(g=5,sp=.8,tex=lambda p,n:.2+0*p[:,0])),(box((0,1.50,.085),(.15,.038,.01)),'eye',dict(g=6,em=.55))]+[(cap((x,1.45,.10),(x,1.55,.10),.011),'iron',dict(g=7)) for x in(-.08,0,.08)]+[(cap((-.46,.92,.10),(.46,.92,.10),.035),'iron',dict(g=8,sp=.8,tex=lambda p,n:.12+ru(p,n)))]+laas(.30,1.10,.075)
    zx('isolat',jernkarm+jern,[[0,1.5,.25,.35]]);zx('isolataapen',jernkarm+sving(jern))
    for i,v in enumerate((.18,.55,.98),1):zx(f'isolat{i}',jernkarm+sving(jern,v))
    return J
_J=None
def prj(n):
    """Som prj() i env.py, men med plass til de brede og høye delene"""
    global _J
    if _J is None:_J=deler()
    P,F,yaw=_J[n];r=raw(P,yaw,1.,190,220,95,170,rad=2.3,hgt=3.5,depth=True);R_=ry(yaw);r['fl']=[[*np.round(R_@np.array(f[:3]),3).tolist(),f[3]] for f in F];return r
