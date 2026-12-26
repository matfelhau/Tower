"""The Named Dead (sak 96): vanlige fiender i større utgave, der hver kraft har sin egen drakt som legges utenpå. figur(grunn, krefter, t, walk, at)."""
from cast import *
V=lambda *v:np.array(v,float);nm=lambda v:np.array(v,float)/(np.linalg.norm(v)+1e-9)
# kraft: farge, første ord, andre ord, forklaring
KRAFT=dict(ild=('#ff9a3c','Burning','Flame','Leaves a burning trail'),mur=('#f8c860','Unbroken','Wall','Shares its shield'),to=('#c07cf0','Twofold','Mirror','Splits in two'),krok=('#f0604a','Hungry','Hook','Drags you in'),frost=('#7fe4f4','Frozen','Winter','Freezes the floor'),horn=('#7fe8b0','Howling','Horn','Calls for help'))
def krystall(c,d,L,r,mat='arc',g=100,em=.5):
    d=nm(d);a=nm(np.cross(d,[.3,.2,1.]));b=np.cross(d,a);c=np.array(c,float)
    def f(p):q=p-c;y=q@d;w=r*np.clip((L-y)/(L*.5),0,1);A=q@a;B=q@b;return np.maximum(np.maximum(np.maximum(abs(A),abs(A*.5+B*.866)),abs(A*.5-B*.866))-w,np.maximum(-y,y-L))*.6
    return (f,mat,dict(g=g,em=em) if em else dict(g=g,sp=1,tex=lambda p,n:.05+.22*(((p-c)@a)>0)))
def flamme(c,h,r,w=0,g=110,k=0):
    c=np.array(c,float);x=.05*np.sin(w);return [(cap(c,c+[x,h*.55,-.04],r,r*.7),'fire',dict(em=.45,g=g)),(cap(c+[x*.6,h*.2,-.02],c+[x*1.6,h,-.10],r*.72,.010),'fire',dict(em=.62,g=g+1)),(cap(c+[0,.02,.03],c+[x*.8,h*.55,0],r*.55,.012),'fire',dict(em=.90,g=g+2))]
GRUNN={'skjelett':(skeleton,.14,.05,1.53,-.36,.2,1.33),'gast':(ghoul,.62,.10,1.42,-.15,.20,1.24),'druknet':(drowned,.28,.12,1.37,-.25,.28,1.18)}
def figur(grunn,krefter,t=0,walk=0,at=0.):
    f,ln,hz,hy,ha_,sx,sy=GRUNN[grunn];s=np.sin(t);P=f(t,walk,at)
    if grunn=='gast':a=np.interp(at,[0,.5,.62,.8,1],[0,1,1,-1,0]);lean=.62-.25*max(a,0);up=lambda x,y,z:V(x,y-.06,z+lean*(y-.8));HM=rx(-.15+.35*max(a,0))
    elif grunn=='druknet':a=np.interp(at,[0,.5,.62,.8,1],[0,1,1,-.45,0]);sw=.04*s*walk;up=lambda x,y,z:V(x+sw*y,y,z+.28*max(y-.7,0)+(-.05*a if a>0 else -.25*a)*max(y-.5,0));HM=rx(-.25)
    else:up=lambda x,y,z:V(x,y,z+(.14+.1*at)*(y-.8));HM=rx(-.36)
    hc=up(0,hy,hz)+([.012*s,0,0] if grunn=='skjelett' else 0);H=lambda x,y,z:hc+HM@V(x,y,z);K=set(krefter);tykk={'skjelett':1.,'gast':1.05,'druknet':1.45}[grunn];hr={'skjelett':1.,'gast':.98,'druknet':1.15}[grunn]
    # felles for alle med navn: takket jernkrone, skulderplater og en revet kappe i den første kraftens farge
    kp={'ild':'dark','mur':'gold','to':'purple','krok':'crim','frost':'ghost','horn':'moss'}[krefter[0]];met='bronze' if 'mur' in K else 'iron'
    P.append((lambda p:(lambda q:np.maximum(abs(np.hypot(q[:,0],q[:,2]+.01)-.128*hr)-.016,abs(q[:,1]-.075*hr)-.026))((p-hc)@HM),met,dict(sp=.7,g=46,tex=lambda p,n:.1+0*p[:,0])))
    for i in range(7):a=i*2*np.pi/7;v=V(np.sin(a),0,np.cos(a));P.append((cap(H(*(v*.128*hr+[0,.09*hr,-.01])),H(*(v*.155*hr+[0,(.20+.05*(i in(0,1,6)))*hr,-.01])),.022,.005),met,dict(sp=.7,g=47)))
    for sd in(-1,1):
        P.append((ell(up(sd*(sx+.02),sy+.02,0),(.125*tykk**.5,.080,.13*tykk**.5)),met,dict(sp=.7,g=72+sd,tex=lambda p,n,y=sy:np.where(p[:,1]<y-.005,.22,0))))
        P.append((cap(up(sd*(sx+.06),sy+.06,0),up(sd*(sx+.19),sy+.19,-.02),.030,.005),'ivory',dict(g=74+sd)))
    w0=.20*tykk
    def kappe(p):
        h=np.clip((sy+.02-p[:,1])/.95,0,1);zc=up(0,sy,0)[2]*(1-h)-.10*tykk**.5-.10*h-walk*.22*h*h;x=p[:,0];b=.30+.10*np.sin(x*23+1)+.06*np.sin(x*51);return np.maximum(np.maximum(abs(p[:,2]-zc+.9*x*x-.03*np.sin(x*20+t)*h)-.016,abs(x)-w0-.09*h),np.maximum(p[:,1]-sy-.03,b-p[:,1]))*.6
    P.append((kappe,kp,dict(g=33,tex=lambda p,n:.02+.20*np.sin(p[:,0]*20+t+.8)+np.where((np.sin(p[:,0]*43)*np.sin(p[:,1]*37))>.86,-.3,0))))
    if 'ild' in K:
        P=[(f,('fire' if m=='eye' else 'f_b' if m=='bone' else m),(dict(o,em=.95) if m=='eye' else o)) for f,m,o in P]
        P+=flamme(H(0,.10,-.06),.42*hr,.085,t*2,110)+flamme(H(.06,.09,-.10),.30*hr,.065,t*2+2,113)+flamme(H(-.06,.09,-.10),.33*hr,.065,t*2+4,116)
        for sd in(-1,1):P+=flamme(up(sd*(sx+.03),sy+.07,-.04),.24+.03*np.sin(t*2+sd),.055,t*2+sd,119 if sd>0 else 122)
        for i in range(5):x=-.16+.08*i;P+=flamme(V(x*tykk,.40+.08*np.sin(i*2.4),-.20-.05*np.sin(i)-walk*.10),.17+.04*np.sin(t*2+i),.036,t*2+i,125+3*i)
        P+=[(cap(up(-.03+.05*i,.98+.09*i,.10*tykk),up(.03-.04*i,1.04+.09*i,.115*tykk),.012),'fire',dict(em=.6,g=141)) for i in range(3)]
    if 'frost' in K:
        P=[(f,('ghost' if m in('bone','drown') and o.get('g',0)<72 else m),dict(o,**({'tex':(lambda T:lambda p,n:(lambda r:(r[0],r[1],r[2] if r[2] not in('bone','drown') else 'ghost') if isinstance(r,tuple) else r)(T(p,n)))(o['tex'])} if 'tex' in o else {}))) for f,m,o in P]
        for sd in(-1,1):
            c=up(sd*(sx+.03),sy+.04,-.02);P+=[krystall(c,(sd*.6,1,-.2),.36,.062,'arc',150,.50),krystall(c+[sd*.05,0,.04],(sd*1.2,.6,.3),.25,.045,'arc',151,.72),krystall(c+[-sd*.03,0,-.05],(sd*.1,1,-.6),.28,.045,'arc',152,.40)]
            for j in range(3):q0=up(sd*(sx-.02+.06*j),sy-.06,.05);P.append((cap(q0,q0-[0,.15+.05*(j==1),0],.020,.004),'arc',dict(em=.55,g=153)))
        P+=[krystall(H(0,.10,-.06),(0,1,-.4),.26,.05,'arc',154,.6)]
        for i in range(5):a=i*1.256+.4;P.append(krystall(V(np.sin(a)*.24*tykk**.5,.0,np.cos(a)*.2),(np.sin(a)*.8,1,np.cos(a)*.8),.15+.04*(i%2),.035,'arc',155,.45+.1*(i%3)))
    if 'mur' in K:
        a=np.interp(at,[0,.4,.6,.85,1],[0,.3,1,.7,0]);sc=up(.17+.13*a,.82,.34+.12*(tykk-1)-.14*a);M=ry(.12+.75*a);k0=1.0
        def sh(p):k=(p-sc)@M/k0;x=abs(k[:,0]);return np.maximum(np.maximum(x-.27,abs(k[:,2]+1.3*x*x)-.030),np.maximum(k[:,1]-.50-.10*np.cos(x*5.8),-k[:,1]-.46+x*.18))*.65*k0
        def st(p,n):k=(p-sc)@M/k0;x=abs(k[:,0]);y=k[:,1];rim=(x>.225)|(y>.46)|(y<-.39);sol=(abs(np.hypot(x,y-.10)-.105)<.022)|((np.hypot(x,y-.10)>.125)&(np.hypot(x,y-.10)<.20)&((np.arctan2(k[:,0],y-.10)*4/np.pi+.5)%1<.38));return np.where(rim,.12,0)+np.where(sol,.25,0)-np.where((np.sin(k[:,0]*51)*np.sin(y*37+1))>.8,.25,0),rim|sol,'gold'
        P=[q for q in P if not(grunn=='skjelett' and q[2].get('g') in(61,64,67,70))]+[(sh,'iron',dict(sp=.6,g=90,tex=st)),(ell(sc+M@V(0,.115,.05),(.055,.055,.04)),'gold',dict(sp=1.,g=91))]
        if grunn=='skjelett':el,ha=two(up(.2,1.32,0),sc+M@V(.02,.1,-.07),.29,.29,(.8,-.3,-.6));P+=[(cap(up(.2,1.32,0),el,.03,.024),'bone',dict(g=61)),(cap(el,ha,.024,.02),'bone',dict(g=64))]
    if 'to' in K:
        c2=up(.21,sy+.16,.05);P+=skullat(c2,ry(.45)@rz(-.30)@rx(-.25),.92,170);P=[(f,('purple' if False else m),o) for f,m,o in P];P+=[(cap(up(.05,sy-.03,0),c2-[0,.10,0],.034),'bone',dict(g=174)),(ell(c2+ry(.45)@rz(-.30)@V(-.043,.0,.110),(.020,)*3),'purple',dict(em=.95,g=175)),(ell(c2+ry(.45)@rz(-.30)@V(.043,.0,.110),(.020,)*3),'purple',dict(em=.95,g=175))]
        for i in range(6):y=.72+.10*i;x=.03*(-1)**i;P.append((cap(up(x,y,.13*tykk+.02),up(-x,y+.10,.13*tykk+.02),.014),'purple',dict(em=.80 if i%2 else .95,g=176)))
    if 'krok' in K:
        for k,(r0,yo) in enumerate(((1,1.22),(-1,1.20))):
            for i in range(11):
                u=i/10;x=r0*(.22-.42*u)*tykk**.6;q0=up(x,yo-.40*u,(.155*np.sqrt(max(0,1-(x/(.27*tykk**.6))**2))+.02)*tykk**(3.0 if tykk>1.1 else .8));T_=ry(1.57*(i%2))@rz(.5*r0);P.append((xf(tor((0,0,0),.026,.011,(1,1,1.)),rx(1.57)@T_ if i%2 else rx(1.57),q0),'iron',dict(sp=1.,g=180+(i%2))))
        h0=up(.30*tykk**.6,.86,.24) if 'mur' not in K else up(-.34,.86,-.08);sv=.05*np.sin(t+1)
        for i in range(5):P.append((xf(tor((0,0,0),.032,.013),rx(1.57)@(ry(1.57) if i%2 else np.eye(3)),h0+[sv*i*.2,-.055*i,0]),'iron',dict(sp=1.,g=182+(i%2))))
        b=h0+[sv,-.30,0];P+=curve([b,b+[0,-.10,0],b+[.03,-.20,.0],b+[.11,-.25,0],b+[.18,-.20,0],b+[.19,-.10,0]],lambda u:.036-.018*u,'steel',185,sp=1.)+[(cap(b+[.19,-.12,0],b+[.13,-.10,0],.018,.004),'steel',dict(sp=1.,g=186)),(ell(b+[.18,-.21,.0],(.028,.035,.03)),'blood',dict(g=187))]
    if 'horn' in K:
        P+=[(cap(up(-.02,.95,-.17),up(-.02,2.12,-.20),.022),'wood',dict(g=190)),(cap(up(-.24,2.02,-.20),up(.20,2.02,-.20),.018),'wood',dict(g=190))]
        z0=up(0,2.02,-.20)
        def fane(p):q=p-z0;h=np.clip(-q[:,1]/.55,0,1);x=q[:,0]+.02;return np.maximum(np.maximum(abs(q[:,2]-.04*np.sin(h*5+t*1.0)*h-.02)-.013,abs(x)-.19),np.maximum(q[:,1],-.52-.10*np.sin(x*30)-.04*np.sin(x*67)-q[:,1]))*.65
        P.append((fane,'moss',dict(g=191,tex=lambda p,n:(lambda x,y:(.05+.1*np.sin(x*30),(np.hypot(abs(x),y+.22)<.085)&~(np.hypot(abs(x)-.032,y+.215)<.022)|((abs(x)<.045)&(abs(y+.32)<.030)&((x*50)%1<.7)),'bone'))(p[:,0]-z0[0]+.02,p[:,1]-z0[1]))))
        h0=up(-.24*tykk**.4,.93,.12) if 'krok' not in K else up(-.10,.90,.20);P+=curve([h0,h0+[-.05,-.12,.03],h0+[-.02,-.24,.10],h0+[.08,-.31,.18]],lambda u:.026+.046*u,'ivory',193,tex=lambda p,n:np.where((p[:,1]*22)%1<.3,-.25,.05))+[(ell(h0+[.10,-.325,.20],(.062,.05,.055)),'soul',dict(em=.75,g=194)),(cap(up(.18,1.30,.05),h0,.012),'leather',dict(g=195))]
    return P
def anim(grunn,krefter):
    from export import en
    return en(lambda t=0,walk=0,at=0.:figur(grunn,krefter,t,walk,at),grunn=='skjelett')
# Hvert par av krefter har sin egen figur: grunnfigur, første kraft (kappen) og andre kraft. Færre bilder enn vanlige fiender, så arkene holder seg små
PAR=dict(ildmur=('skjelett','ild','mur'),tofrost=('skjelett','to','frost'),ildkrok=('skjelett','ild','krok'),murhorn=('skjelett','mur','horn'),krokhorn=('skjelett','krok','horn'),
 frostkrok=('gast','frost','krok'),ildhorn=('gast','ild','horn'),tokrok=('gast','to','krok'),frosthorn=('gast','frost','horn'),ildto=('gast','ild','to'),
 hornto=('druknet','horn','to'),murkrok=('druknet','mur','krok'),murfrost=('druknet','mur','frost'),ildfrost=('druknet','ild','frost'),murto=('druknet','mur','to'))
SLAG=(1,3,4,5,7)
ARK={'n_'+n:(dict(idle=(2,8),walk=(8,8),atk=(len(SLAG),8),die=(6,1)),1.65) for n in PAR}
def frame(nm,a,i):
    from cast import crumble
    g,*k=PAR[nm[2:]]
    if a=='die':return crumble(figur(g,k),(i+1)/6)
    return anim(g,k)(a,SLAG[i] if a=='atk' else i*2 if a=='idle' else i)
