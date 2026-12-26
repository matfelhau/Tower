"""The Nightwood Ranger, Hunter i spillet: mørkegrønn hette og kappe, lær og bronse. Klærne tegnes rundt leddene i hunter_pose.py.
Overkroppen lages rett opp og ned og flyttes så med kroppens vridning, så alt følger med når han bøyer, vrir og dasher."""
from cast import *
from types import SimpleNamespace as NS
import hunter_pose as hp
I3=np.eye(3)
an=lambda p,c=0:np.arctan2(p[:,0],p[:,2]-c)
wear=lambda p:np.where((np.sin(p[:,0]*61+p[:,2]*47)*np.sin(p[:,1]*71))>.86,-.2,0)
def at(f,c,M):return lambda p:f((p-c)@M)
def cape(P,J,mat,top=1.36,wide=.2,length=1.0,tone=0,back=-.15,g=30,edge=None,flare=1.,side=0.,rag=1.):
    top=top-J.crouch
    def f(p):
        y=np.clip((top-p[:,1])/length,0,1);x=p[:,0]-side*y;z=back-.17*y-J.walk*.23*y*y-.045*np.sin(x*21+J.t+y*3)*y+.35*x*x;tear=.985-rag*(.11*abs(np.sin(x*16+1))+.055*np.sin(x*42));return np.maximum(np.maximum(abs(p[:,2]-z)*.55-.009,abs(x)-wide*(1+flare*y)),np.maximum(p[:,1]-top,((top-p[:,1])/length-tear)*.6))
    def tx(p,n):
        y=np.clip((top-p[:,1])/length,0,1);r=tone+.22*np.sin(p[:,0]*21+J.t+y*3+1.2)-np.where((np.sin(p[:,0]*57)*np.sin(p[:,1]*49))>.82,.14,0)
        return (r,(abs(p[:,0]-side*y)>wide*(1+flare*y)-.028),edge) if edge else r
    P.append((f,mat,dict(g=g,tex=tx)))
def ring(P,J,y,r,w,mat,g=23,sq=.85,**k):P.append((tor(J.up(0,y,0),r,w,(1,1,sq)),mat,dict(g=g,**k)))
def pauldron(P,J,sd,mat,k=1.,n=3,trim='gold',g=72,lift=.045,out=.025):
    c=J.sh[sd>0]+J.T@np.array([sd*out,lift,0])
    for j in range(n):
        yy=-.052*j*k;rr=(.128-.010*j)*k;cc=c+J.T@np.array([sd*.022*j*k,yy,0])
        P.append((ell(cc,(rr,rr*.62,rr*1.08)),mat,dict(sp=.9,g=g+j*2+(sd>0),tex=lambda p,n,y0=cc[1],rr=rr:(np.where(p[:,1]<y0-rr*.36,.12,0)+wear(p),(p[:,1]<y0-rr*.36),trim))))
    return c
def feathers(P,J,mat,rows,g=80,tip=None,droop=.55):
    """Fjær eller blad i ringer rundt skuldrene. rows: (høyde, radius, lengde, antall)."""
    j=0
    for y,r,ln_,n in rows:
        for i in range(n):
            a=2*np.pi*(i+.5*(rows.index((y,r,ln_,n))%2))/n;d=np.array([np.sin(a)*1.15,0,np.cos(a)*.85]);o=J.up(0,y,0)+J.T@(d*r);e=o+J.T@(d*ln_*(1-droop))-np.array([0,ln_*droop*(1+.15*np.sin(i*2.7)),0]);P.append((cap(o,e,.044,.012),mat if i%3 or not tip else tip,dict(g=g+j%14,tex=lambda p,n,o=o,e=e:.2-.35*np.clip(ln(p-o)/ln_,0,1))));j+=1
def face(P,J,mat='skin',eye='arc',dark=-.15,y=.018,dx=.043,em=.8):
    P+=[(at(ell((0,0,0),(.106,.13,.117)),J.hc,J.H),mat,dict(g=40,tex=lambda p,n:dark-np.where(abs(J.q(p)[:,1]-.055)<.014,.2,0))),(at(ell((0,-.012,.122),(.021,.034,.027)),J.hc,J.H),mat,dict(g=41))]
    eyes(P,J,eye,y,dx,.106,em)
def eyes(P,J,eye,y=.018,dx=.043,z=.106,em=.8,r=(.021,.015,.018)):
    for x in(-dx,dx):P.append((ell(J.hp(x,y,z),r),eye,dict(em=em,g=42)))
lace=lambda p,n:np.where(abs(p[:,0])<.012,-.35,0)+np.where((abs(abs(p[:,0])-.03)<.012)&((p[:,1]*22)%1<.35),.3,0)+np.where(p[:,1]%.09<.012,-.2,0)
def visage(J,P,eye='arc',mat='skin',em=.55,brow=None,tone=0):
    """Ansikt med nese, kinn og øyenbryn som synes i kampstørrelse."""
    P+=[(at(ell((0,0,0),(.100,.128,.112)),J.hc,J.H),mat,dict(g=40,tex=lambda p,n:tone-np.where((abs(J.q(p)[:,1]-.028)<.018)&(abs(abs(J.q(p)[:,0])-.043)<.030),.30,0)-np.where((abs(J.q(p)[:,1]+.070)<.007)&(abs(J.q(p)[:,0])<.03),.3,0))),(at(ell((0,-.018,.112),(.018,.036,.026)),J.hc,J.H),mat,dict(g=40)),(at(ell((0,-.088,.055),(.062,.042,.055)),J.hc,J.H),mat,dict(g=40))]
    eyes(P,J,eye,.022,.042,.100,em,(.017,.011,.014))
    if brow:P+=[(cap(J.hp(x*.018,.050,.112),J.hp(x*.075,.062,.088),.013,.008),brow,dict(g=44)) for x in(-1,1)]
def scales(p,n):
    """Overlappende lærskjell."""
    v=p[:,1]*17;row=np.floor(v);f=v-row;u=(an(p)*3.6+row*.5)%1-.5;return .22*f-np.where(abs(u)>.40-.28*(1-f),.26,0)-.06
def cuir(J,P,mat='leather',trim='gold',tex=None,w=.196):
    P+=[(ell(J.up(0,1.20,0),(w,.170,.142)),mat,dict(g=20,sp=.35,tex=lambda p,n:((tex or scales)(p,n),(abs(p[:,1]-1.275+.42*abs(p[:,0]))<.013)&(p[:,2]>0),trim))),
        (ell(J.up(0,1.02,0),(.158,.140,.120)),mat,dict(g=21,sp=.2,tex=lambda p,n:lace(p,n)-.08))]
def belt(J,P,mat='rust',buckle='gold',y=.93):
    ring(P,J,y,.170,.034,mat,sp=.3);ring(P,J,y-.055,.188,.020,mat,sp=.2);P.append((box(J.up(0,y,.166),(.040,.036,.02),.01),buckle,dict(g=24,sp=.9)))
    P+=[(ell(J.up(.185,y-.085,.07),(.050,.068,.045)),mat,dict(g=24,tex=lambda p,n:np.where(p[:,1]>J.up(0,y-.07,0)[1],.2,0))),(cap(J.up(-.175,y-.03,.09),J.up(-.205,y-.25,.05),.020,.010),'steel',dict(g=24,sp=.9)),(cap(J.up(-.170,y+.055,.10),J.up(-.176,y-.02,.09),.018),'leather',dict(g=25))]
def tassets(J,P,mat='leather',trim='gold',l=.25,n=7,y=.90,w=.062):
    """Lærfliker rundt hoftene, som følger gangen."""
    for i in range(n):
        a=2*np.pi*(i+.5)/n;d=np.array([np.sin(a),0,np.cos(a)*.86]);sw=.05*J.walk*np.sin(J.t)*np.sign(d[0])*abs(d[2]);o=J.up(d[0]*.165,y,0)+[0,0,d[2]*.165];e=o+np.array([d[0]*.085,-l,d[2]*.085+sw]);yy=e[1]
        P.append((lambda p,o=o,e=e,d=d:(lambda q,h:np.maximum(abs(q@np.array([d[2],0,-d[0]])/np.hypot(d[0],d[2]))-w*(1.05-.55*np.clip((h-.72)/.28,0,1)),np.maximum(abs(q@d)-.016,np.maximum(-h,h-1)*l))*.8)(p-o-np.clip((p-o)@(e-o)/((e-o)@(e-o)),0,1)[:,None]*(e-o),(p-o)@(e-o)/((e-o)@(e-o))),mat,dict(g=26+i%2,tex=lambda p,n,yy=yy:(.03+wear(p),p[:,1]<yy+.035,trim))))
def hoodF(J,P,mat='green',trim=None,k=1.05,point=(.10,-.26),face=.02,mask=None,eye='slime',brow='rust',em=.6):
    """Hette der ansiktet synes: større åpning og lysere ansikt."""
    visage(J,P,eye,brow=brow,tone=face,em=em)
    if mask:P.append((at(ell((0,-.070,.030),(.094,.066,.096)),J.hc,J.H),mask,dict(g=43,tex=lambda p,n:.12*np.sin(p[:,1]*70+p[:,0]*12))))
    def f(p):
        v=J.q(p)/k;o=ell((0,.025,-.030),(.156,.170,.165))(v);o=np.minimum(o,cap((0,.11,-.10),(0,point[0],point[1]),.082,.016)(v));return np.maximum(o,-ell((0,-.030,.135),(.108,.140,.150))(v))*k
    P.append((f,mat,dict(g=45,tex=lambda p,n:(.02+.13*np.sin(J.q(p)[:,1]*32+J.q(p)[:,2]*24)+np.where(J.q(p)[:,2]>.055*k,.10,0),(J.q(p)[:,2]>.070*k) if trim else np.zeros(len(p),bool),trim or mat))))
def cowl(J,P,mat='green',trim='gold',lo=1.21,r=.235):P.append((cone(lo,1.42,r,.115,sq=.85,fold=.020,n=6),mat,dict(g=39,tex=lambda p,n:(-.03+.15*np.sin(an(p)*6),p[:,1]<lo+.028,trim))))
def dim(P,mats,t):
    """Mørkere tone på utvalgte stoffer, så figuren blir dempet uten nye farger."""
    out=[]
    for f,m,o in P:
        if m in mats:
            o=dict(o);T=o.get('tex')
            def tx(p,n,T=T):
                r=T(p,n) if T else 0*p[:,0]
                return (r[0]+t,)+tuple(r[1:]) if isinstance(r,tuple) else r+t
            o['tex']=tx
        out.append((f,m,o))
    return out
def leaves(J,P,mat,g=80,k=1.):feathers(P,J,mat,[(1.27,.15*k,.25,12),(1.335,.115*k,.20,11),(1.39,.07*k,.15,9)],g=g,droop=.62)
def sleek(J,P,mat='hair',l=.44,g=46):
    """Glatt, langt hår strøket bakover, så ansiktet er fritt."""
    P.append((lambda p:np.maximum(at(ell((0,.035,-.035),(.116,.128,.132)),J.hc,J.H)(p),-at(ell((0,-.075,.145),(.092,.150,.130)),J.hc,J.H)(p)),mat,dict(g=g,tex=lambda p,n:.02+.16*np.sin(J.q(p)[:,0]*70))))
    for i,x in enumerate((-.095,-.055,0,.055,.095)):
        o=J.hp(x,-.01,-.085+.02*abs(i-2));e=o+np.array([x*.7,-l*(1-.10*abs(i-2)),-.09-.13*J.walk+.02*np.sin(J.t+i)]);m=(o+e)/2+np.array([x*.3,0,-.045]);P+=[(cap(o,m,.052,.046),mat,dict(g=g+1+i%2,tex=lambda p,n:.14*np.sin(p[:,0]*75))),(cap(m,e,.046,.010),mat,dict(g=g+1+i%2,tex=lambda p,n:.14*np.sin(p[:,0]*75)))]
    for s in(-1,1):P.append((cap(J.hp(s*.098,.045,.045),J.up(s*.135,1.20,.115),.030,.010),mat,dict(g=g+3,tex=lambda p,n:.14*np.sin(p[:,0]*75))))
K=1.09
Y0=.84
def frame(q):
    """W = verden (hode, armer, bue). B = overkropp i ro, H = hofter i ro."""
    T=q['T'];W=NS(t=q['t'],s=np.sin(q['t']),walk=min(q['speed'],1.5),a=0,kind='hunter',crouch=0.,b=0,T=T,hc=q['head'],H=q['H']@rx(-.17))
    W.up=lambda x,y,z:q['pelvis']+T@np.array([x,(y-Y0)*K,z]);W.q=lambda p:(p-W.hc)@W.H;W.hp=lambda *v:W.hc+W.H@np.array(v,float);W.sh=[q['shR'],q['shL']];W.h=[q['haR'].copy(),q['haL'].copy()]
    B=NS(t=W.t,s=W.s,walk=W.walk,a=0,kind='hunter',crouch=0.,b=0,T=I3);B.up=lambda x,y,z:np.array([x,y,z],float);B.sh=[np.array([-.205,1.271,0]),np.array([.205,1.271,0])];return W,B
def place(P,q,M=None,floor=.012):
    """Flytter deler fra hvilestilling til kroppen slik den står i bildet."""
    M=q['T'] if M is None else M;o=q['pelvis'];k=np.array([1,1/K,1]);loc=lambda p:((p-o)@M)*k+[0,Y0,0];out=[]
    for f,m,d in P:
        d=dict(d)
        if 'tex' in d:d['tex']=(lambda T:lambda p,n:T(loc(p),n@M))(d['tex'])
        out.append(((lambda f:lambda p:np.maximum(f(loc(p)),(floor-p[:,1])*.7))(f),m,d))
    return out
def legsP(P,q,th,sh_,boot,cuff=None,knee=None,r=(.092,.074,.058)):
    for i,n in enumerate('RL'):
        hi,kn,an_,ft,to=(q[a+n] for a in('hi','kn','an','ft','toe'));v=an_-kn
        P+=[(cap(hi,kn,r[0],r[1]),th,dict(g=1+i,sp=.2,tex=lambda p,n:.10*np.sin(p[:,1]*42)+wear(p))),(cap(kn,an_,r[1]*.96,r[2]),sh_,dict(sp=.3,g=4+i,tex=lambda p,n,kn=kn,v=v:(lambda h:np.where((h*7)%1<.18,-.2,.02)+np.where(h<.16,.18,0))((p-kn)@v/(v@v)))),
            (cap(ft-to*.050+[0,.004,0],ft+to*.105,.060,.046),boot,dict(g=7+i,sp=.3,tex=lambda p,n:.04+0*p[:,0]))]
        if cuff:P.append((cap(kn+v*.10,kn+v*.20,r[1]*1.16),cuff,dict(g=10+i,sp=.3)))
        if knee:P.append((ell(kn+[0,0,.02],(.072,.080,.072)),knee,dict(sp=.9,g=12+i)))
def armsP(P,q,up_,fo,ha,guard=None,r=(.066,.054,.047)):
    for i,n in enumerate('RL'):
        s,e,h=q['sh'+n],q['el'+n],q['ha'+n];v=h-e;m=guard if guard and n=='L' else fo
        P+=[(cap(s,e,r[0],r[1]),up_,dict(g=60+i,sp=.2,tex=lambda p,n:.10*np.sin(p[:,1]*50+p[:,0]*30))),(cap(e,h-v*.10,r[1]*1.02,r[2]),m,dict(sp=.8 if m==guard else .35,g=63+i,tex=lambda p,n,e=e,v=v:np.where(((p-e)@v/(v@v)*6)%1<.2,-.26,.05))),(ell(h,(.049,)*3),ha,dict(g=69+i)),(cap(e+v*.02,e+v*.12,r[1]*1.18),m,dict(g=65+i,sp=.6))]
def bowP(P,q,mat='wood',trim='gold',horn='ivory',glow=None,k=1.,big=.036):
    L=q['limb'];u=q['up'];g=q['grip'];n=len(L);P+=curve(L,lambda x:big*(1-.60*abs(2*x-1)),mat,50,sp=.35,tex=lambda p,n:.0+.12*np.sin(p[:,1]*32+p[:,0]*20));P.append((cap(g-u*.10,g+u*.10,big*1.08),'leather',dict(g=51,tex=lambda p,n:np.where((((p-g)@u)*28)%1<.3,-.25,.1))))
    for s in(-1,1):
        c=n//2
        for a in(2,5):P.append((cap(L[c+s*a],L[c+s*a]+(L[c+s*(a+1)]-L[c+s*a])*.7,big*(1.10-.10*a)),trim,dict(g=54,sp=.8)))
        e=L[-1] if s>0 else L[0];e1=L[-2] if s>0 else L[1];P.append((cap(e1,e+(e-e1)*.5,.024,.010),horn,dict(g=54,sp=.6)))
    P+=[(cap(e,q['string'],.0085),glow or 'hair',dict(g=52,em=.8 if glow else .25,tex=lambda p,n:.25+0*p[:,0])) for e in(L[1],L[-2])]
    if q['arrow'] is not None:
        a,b=q['arrow'];d=(b-a)/np.linalg.norm(b-a);P+=[(cap(a,b-d*.08,.012),'wood',dict(g=53,tex=lambda p,n:.35+0*p[:,0])),(cap(b-d*.10,b,.034,.004),'steel',dict(g=53,sp=1,em=.2))]
        w=np.cross(d,u);w/=np.linalg.norm(w)+1e-9
        for e in(u,-u,w):P.append((cap(a+d*.04,a+d*.13+e*.032,.013,.006),'red',dict(g=55,tex=lambda p,n:.15+0*p[:,0])))
def quivP(P,q,mat='leather',trim='gold',fl=('red','hair'),n=6,k=1.):
    a,b=q['quivA'],q['quivB'];b=a+(b-a)*1.06;d=(b-a)/np.linalg.norm(b-a);P.append((cap(a,b,.056*k,.074*k),mat,dict(g=31,sp=.3,tex=lambda p,n:(np.where((((p-a)@d)*9)%1<.12,-.25,.02),(((p-a)@d)>np.linalg.norm(b-a)-.03)|(abs((p-a)@d-.08)<.02),trim))))
    x=np.cross(d,[0,0,1.]);x/=np.linalg.norm(x);y=np.cross(d,x)
    for i in range(n):w=2*np.pi*i/n;o=(x*np.sin(w)+y*np.cos(w))*.044;L=.11+.03*np.sin(i*2.3);P+=[(cap(b+o,b+o*1.4+d*L,.008),'wood',dict(g=32)),(cap(b+o*1.4+d*(L+.005),b+o*1.5+d*(L+.085),.023,.014),fl[i%len(fl)],dict(g=33+i%3))]
def hips(q):
    """Hoftene bøyer seg halvveis med overkroppen."""
    T=q['T'];y=T[:,1];p=np.arctan2(y@q['hipT'][:,2],y[1]);return q['hipT']@rx(p*.45)
def dress(q,o):
    W,B=frame(q);P=[];b=[];h=[]
    legsP(P,q,o['th'],o['boot'],o['boot'],o.get('cuff'),o.get('knee'));cuir(B,b,o['body'],o['trim']);tassets(B,h,o['skirt'],o['trim'],o.get('sl',.29),8);belt(B,h,'leather','gold')
    c=o['cape'];cape(b,B,c,1.38,.20,o.get('cl',.80),o.get('ct',0),rag=1.7,flare=.75);b.append((cap(B.up(-.18,1.33,.10),B.up(.15,1.0,.14),.026),o.get('strap','rust'),dict(g=25)))
    if o['neck']=='leaves':leaves(B,b,c)
    if o['neck']=='cowl':cowl(B,b,c,o['trim'],1.17,.255)
    if o['neck']=='collar':b.append((lambda p:np.maximum(cone(1.31,1.46,.165,.170,sq=.92,wall=.015)(p),np.where(p[:,2]>.02,.10-abs(p[:,0]),-.5)),c,dict(g=39,tex=lambda p,n:(.05*np.sin(an(p)*9),p[:,1]>1.435,'gold'))))
    for s,k,m,n_ in((1,)+o['paL'],(-1,)+o['paR']):
        if m:pauldron(b,B,s,m,k,n_,'gold',lift=.06,out=.045)
    P+=place(b,q)+place(h,q,hips(q));armsP(P,q,o['arm'],o['fore'],'leather',o.get('guard'));quivP(P,q,o.get('qm','leather'),'gold',o['fl']);bowP(P,q,o['bow'],'gold',glow=o.get('glow'))
    if o['head']=='hood':hoodF(W,P,c,None,1.09,(.12,-.32),face=o.get('face',.03),eye=o['eye'],brow=o.get('brow','leather'),mask='ink')
    else:visage(W,P,o['eye'],brow='steel',tone=.20);sleek(W,P,'hair',.46);P.append((at(tor((0,.075,0),.120,.010,(1,1,1.08)),W.hc,W.H),'gold',dict(sp=.9,g=52)))
    if o.get('dim'):P=dim(P,(c,),o['dim'])
    return P
LOOK=dict(name='The Nightwood Ranger',th='ink',boot='leather',body='leather',trim='bronze',skirt='green',cape='green',neck='leaves',paL=(1.02,'bronze',3),paR=(.80,'leather',2),arm='ink',fore='leather',bow='wood',fl=('hair','rust'),head='hood',eye='slime',dim=-.12)
def ranger(anim,i):return dress(hp.pose(anim,i),LOOK)
