import px
from px import *
def two(a,b,l1,l2,bend):
    a=np.array(a,float);b=np.array(b,float);v=b-a;L=min(np.linalg.norm(v),l1+l2-.002);u=v/(np.linalg.norm(v)+1e-9);x=(l1*l1-l2*l2+L*L)/(2*L);h=max(l1*l1-x*x,0)**.5;bd=np.array(bend,float);bd-=u*(bd@u);bd/=np.linalg.norm(bd)+1e-9
    return a+u*x+bd*h,a+u*L
def gait(t,walk,ph,S=.31,H=.17):
    """Foten gjennom ett steg: (løft, framover). Halve tiden står den på gulvet og går jevnt bakover, så den ikke glir."""
    walk=min(walk,1.3);u=((t+(0 if ph>0 else np.pi)+np.pi/2)%(2*np.pi))/(2*np.pi)
    if u<.52:v=u/.52;return walk*H*np.sin(np.pi*v**.8),walk*S*(2*v*v*(3-2*v)-1)
    return 0.,walk*S*(1-2*(u-.52)/.48)
def blade(h,dr,up,L=1.05,w=.055):
    """hånd, retning, flatens normal"""
    h=np.array(h,float);dr=np.array(dr,float);dr/=np.linalg.norm(dr);up=np.array(up,float);up-=dr*(up@dr);up/=np.linalg.norm(up);sd=np.cross(dr,up);M=np.stack([sd,dr,up],1)
    def bl(p):
        q=(p-h)@M;y=q[:,1];ww=w*np.clip((L-y)/.16,0,1)*(1-.25*np.clip(y/L,0,1));return np.maximum(np.maximum(abs(q[:,0])+abs(q[:,2])*1.6-ww,.1-y),y-L)*.6
    def btex(p,n):
        q=(p-h)@M;return np.where(abs(q[:,0])<.014,-.28,np.where(q[:,0]>0,.22,.0))
    e=lambda a,b,c:h+sd*a+dr*b+up*c
    return [(bl,'steel',dict(tex=btex,sp=1.,g=50)),(cap(e(-.17,.09,0),e(.17,.09,0),.026,.026),'gold',dict(sp=.6,g=51)),(cap(e(0,-.13,0),e(0,.08,0),.024),'leather',dict(g=52,tex=lambda p,n:np.where(((p-h)@M)[:,1]%.05<.02,-.2,.1))),(ell(e(0,-.16,0),(.042,)*3),'gold',dict(sp=.8,g=53)),(ell(e(.17,.09,0),(.035,)*3),'gold',dict(g=51)),(ell(e(-.17,.09,0),(.035,)*3),'gold',dict(g=51))]
def warrior(t=0,walk=0,sw=None,breath=0,mode=0):
    """Riktige proporsjoner (ca. fem hoder), slitt plate, revet kappe. sw: hugg 0..1"""
    s=np.sin(t);b=breath*.012;P=[]
    lean=.06; hip=np.array([0,.84,0.]);tw=0.;crouch=0
    if sw is not None: tw=np.interp(sw,[0,.3,.5,1],[[0,.75,-.75,0],[0,-.75,.7,0],[0,.35,-.2,0]][mode]);crouch=np.interp(sw,[0,.3,.5,1],[[0,.03,.1,0],[0,.03,.08,0],[0,-.03,.22,0]][mode])
    hip[1]-=crouch;T=ry(tw)
    up=lambda x,y,z:(T@np.array([x,0,z]))+np.array([0,y-crouch+b,lean*(y-.8)])
    # bein
    for sd,ph in((-1,1),(1,-1)):
        ly,fz=gait(t,walk,ph);f=np.array([sd*.15,.07+ly,fz+(.13 if sd>0 else -.11)*(1-walk)+(crouch*1.8*(1 if sd>0 else -1))]);h=np.array([sd*.12,hip[1],0]);kn,an=two(h,f+[0,.06,0],.40,.40,(sd*.15,0,1))
        P+=[(cap(h,kn,.105,.08),'steel',dict(sp=.4,g=1+sd,tex=lambda p,n:np.where(p[:,1]%.11<.02,-.22,0))),(cap(kn,an,.075,.068),'steel',dict(sp=.6,g=4+sd,tex=lambda p,n:np.where(abs(p[:,1]-.17)<.012,-.25,.03))),(ell(kn+[0,.0,.035],(.075,.085,.075)),'steel',dict(sp=.9,g=7+sd)),(ell(f+[0,-.01,.07],(.075,.065,.155)),'steel',dict(sp=.5,g=10+sd,tex=lambda p,n:np.where((p[:,2]*18)%1<.25,-.2,0)))]
    # torso
    def plate(p,n):
        x=p[:,0];y=p[:,1]+crouch;r=np.where(abs(y-1.02)<.012,-.25,0)+np.where(abs(x)<.012,.18,0)+np.where((abs(y-1.09)<.02)&(abs(abs(x)-.13)<.018),.3,0);g=(np.hypot(x,(y-1.2)*1.0)<.055);r=r+np.where((np.sin(p[:,0]*70+p[:,1]*41)*np.sin(p[:,1]*63))>.86,-.18,0);return r,g&(p[:,2]>.05),'gold'
    P+=[(ell(up(0,1.17,0),(.235,.215,.175)),'steel',dict(sp=.8,g=20,tex=plate)),(ell(up(0,.97,0),(.185,.15,.14)),'steel',dict(sp=.4,g=21,tex=lambda p,n:np.where(p[:,1]%.06<.018,-.3,0))),(cone(.83-crouch,.92-crouch,.20,.185,sq=.8),'leather',dict(g=22,tex=lambda p,n:np.where(np.sin(np.arctan2(p[:,0],p[:,2])*16)>.8,.35,0))),(box(up(0,.875,.17),(.045,.04,.025),.01),'gold',dict(sp=.8,g=23))]
    # brynjeskjørt og våpenkjole
    mail=lambda p,n:np.where((np.floor(p[:,1]*38)+np.floor(np.arctan2(p[:,0],p[:,2])*9))%2==0,-.16,.08)
    P+=[(cone(.60-crouch,.86-crouch,.255,.19,sq=.82,fold=.012,n=8,ph=s*walk),'steel',dict(g=24,tex=mail)),
        (inter(cone(.46-crouch,.88-crouch,.285,.205,sq=.86,fold=.018,n=7,ph=1+s*walk*.7,wall=.012),box((0,.6,.2),(.1,.5,.2))),'red',dict(g=25,tex=lambda p,n:(np.where(abs(abs(p[:,0])-.085)<.012,.3,0)+np.where(p[:,1]<.50-crouch,-.2,0)+.12*np.sin(p[:,0]*45),(abs(p[:,0])+abs(p[:,1]-.66+crouch)*.8<.045),'gold')))]
    # kappe, revet nederst
    def cape(p):
        y=np.clip((1.36-crouch-p[:,1])/1.02,0,1);x=p[:,0];wd=.20+.20*y;z=-.15-.17*y-walk*.22*y*y-.045*np.sin(x*21+t*1.0+y*3)*y+.35*x*x;d=abs(p[:,2]-z)-.016;tear=.985-.10*abs(np.sin(x*17+1))-.05*np.sin(x*41);return np.maximum(np.maximum(d*.55,abs(x)-wd),np.maximum(p[:,1]-1.36+crouch,((1.36-crouch-p[:,1])/1.02-tear)*.6))
    P+=[(cape,'red',dict(g=30,tex=lambda p,n:-.10+.24*np.sin(p[:,0]*21+t+np.clip(1.36-p[:,1],0,1)*3+1.2)-np.where((np.sin(p[:,0]*57)*np.sin(p[:,1]*49))>.8,.15,0))),(tor(up(0,1.345,-.01),.135,.05,(1.15,1,1)),'red',dict(g=31,tex=lambda p,n:.15*np.sin(np.arctan2(p[:,0],p[:,2])*9)))]
    # hode: barbuta med spalte og glødende øyne
    hc=up(0,1.53,.015);HY=ry(tw*.35)@rx(-.30)
    def helm(p):
        q=(p-hc)@HY;sk=ell((0,0,0),(.128,.155,.145))(q);lo=cone(-.17,.0,.115,.128,sq=1.1)(q);h=np.minimum(sk,lo);slit=np.minimum(box((0,.012,.13),(.098,.030,.09))(q),box((0,-.09,.13),(.020,.10,.09))(q));return np.maximum(h,-slit)
    def htex(p,n):
        q=(p-hc)@HY;e=np.where(abs(q[:,1]-.052)<.013,.3,0)+np.where(abs(q[:,1]+.155)<.018,.22,0)+np.where((abs(q[:,0])<.014)&(q[:,1]>.04),.3,0)-np.where((np.sin(q[:,0]*61+q[:,2]*47)*np.sin(q[:,1]*71))>.88,.2,0);return e,(abs(q[:,1]-.05)<.012)|((q[:,1]>.05)&(abs(q[:,0])<.012)),'gold'
    P+=[(helm,'steel',dict(sp=1.,g=40,tex=htex)),(ell(hc,(.105,.13,.115)),'dark',dict(g=41))]
    for x in(-.048,.048):P.append((ell(hc+HY@np.array([x,.012,.112]),(.026,.020,.022)),'eye',dict(em=.75,g=42)))
    def plume(p):
        q=(p-hc)@HY;a=np.arctan2(q[:,2]+.02,q[:,1]);r=np.hypot(q[:,2]+.02,q[:,1]);R2=.205+.02*np.sin(a*13+t);return np.maximum(np.maximum(abs(q[:,0])-.028,r-R2-np.clip(-a,0,2.2)*.05),np.maximum(.13-r,np.maximum(a-.75,-a-2.3)*.2))*.7
    P.append((plume,'red',dict(g=43,tex=lambda p,n:.12+.25*np.sin(np.arctan2(((p-hc)@HY)[:,2],((p-hc)@HY)[:,1])*26))))
    # armer
    shR=up(-.265,1.27,0);shL=up(.265,1.27,0)
    if sw is None: hR=up(-.34,.93+.03*s*walk,.17-s*.17*walk);dr=np.array([-.22,.93,.22]);nr=(1,0,.4)
    else:
        a=np.interp(sw,[0,.12,.3,.42,.55,.8,1],[0,-1.2,-2.0,-.2,1.75,1.9,0]);k=np.interp(sw,[0,.2,.3,.6,.85,1],[0,1,1,1,.7,0]);y=np.interp(sw,[0,.3,.45,.6,1],[.93,1.45,1.18,.92,.93])
        if mode==1:a=-a*.95+.1
        if mode==2:a=np.interp(sw,[0,1],[-.25,.1]);y=np.interp(sw,[0,.3,.45,.6,1],[.93,1.82,1.2,.72,.93])
        v=np.array([np.sin(a)*.46,0,np.cos(a)*.46]);hR=(1-k)*up(-.34,.93,.17)+k*np.array([v[0]-.06,y,v[2]*.95+.04]);dy=np.interp(sw,[0,.3,.45,.6,1],[[.93,.75,.0,-.12,.93],[.93,.5,.0,-.1,.93],[.93,1.6,.5,-.45,.93]][mode]);dr=(1-k)*np.array([-.22,.93,.22])+k*np.array([np.sin(a),dy,np.cos(a)]);nr=(.1,1,.1) if k>.5 else(1,0,.4)
    hL=up(.31,1.0,.22+s*.13*walk)
    for sd,sh,h in((-1,shR,hR),(1,shL,hL)):
        el,ha=two(sh,h,.27,.27,(sd*.8,-.5,-.6))
        P+=[(cap(sh,el,.075,.06),'steel',dict(sp=.3,g=60+sd,tex=mail)),(cap(el,ha,.06,.062),'steel',dict(sp=.7,g=63+sd,tex=lambda p,n:np.where((p[:,1]*17)%1<.18,-.22,0))),(ell(el,(.065,)*3),'steel',dict(sp=.8,g=66+sd)),(ell(ha,(.062,)*3),'leather',dict(g=69+sd))]
        c=sh+np.array([sd*.025,.045,0])
        for j,(dyy,rr) in enumerate(((.0,.125),(-.055,.12),(-.105,.105))):P.append((ell(c+np.array([sd*.02*j,dyy,0]),(rr,rr*.62,rr*1.08)),'steel',dict(sp=.9,g=72+j*2+(sd>0),tex=lambda p,n,yy=c[1]+dyy:np.where(p[:,1]<yy-.045,.25,0) if j else np.where(abs(p[:,1]-c[1]+.045)<.014,.3,0))))
        if sd>0:hL=ha
        else:hR=ha
    P+=blade(hR,dr,nr)
    # skjold: driljeformet, malt og ripet
    sc=hL+T@np.array([.07,-.02,.06]);M=T@ry(1.0)
    def shield(p):
        q=(p-sc)@M;x=abs(q[:,0]);y=q[:,1];wd=.205*np.sqrt(np.clip(1-np.clip((-y-.02)/.34,0,1)**1.9,0,1));z=q[:,2]+1.1*x*x;return np.maximum(np.maximum(x-wd,y-.23-.03*np.cos(x*14)),np.maximum(abs(z)-.022,-y-.36))*.65
    def shtex(p,n):
        q=(p-sc)@M;x=abs(q[:,0]);y=q[:,1];wd=.205*np.sqrt(np.clip(1-np.clip((-y-.02)/.34,0,1)**1.9,0,1));rim=(x>wd-.032)|(y>.205);sk=((np.hypot(q[:,0],(y-.03)*.95)<.078)|((x<.042)&(y>-.095)&(y<0)))&~((np.hypot(x-.033,y-.025)<.022)|((x<.011)&(abs(y+.018)<.014))|((y<-.055)&((q[:,0]*60)%1.4<.45)));r=np.where(rim,.18,0)-np.where(abs(q[:,0]*.8+y*.6+.1)<.009,.3,0)+np.where(sk,.35,0);return r,rim|(sk&(q[:,2]>-.2)),'gold' 
    P.append((shield,'red',dict(sp=.4,g=90,tex=shtex)));return P
def skeleton(t=0,walk=0,at=0.):
    s=np.sin(t);P=[];lean=.14+.1*at;up=lambda x,y,z:np.array([x,y,z+lean*(y-.8)])
    B='bone'
    for sd,ph in((-1,1),(1,-1)):
        ly,fz=gait(t,walk,ph,.28);f=np.array([sd*.12,.04+ly,fz+(.09*sd)*(1-walk)]);h=np.array([sd*.085,.80,0]);kn,an=two(h,f+[0,.05,0],.385,.385,(sd*.1,0,1))
        P+=[(cap(h,kn,.034,.028),B,dict(g=1+sd)),(cap(kn,an,.028,.022),B,dict(g=4+sd)),(ell(kn,(.048,.05,.05)),B,dict(g=7+sd)),(ell(f+[0,-.01,.05],(.04,.03,.11)),B,dict(g=10+sd,tex=lambda p,n:np.where((p[:,0]*45)%1<.3,-.3,0)))]
    P+=[(cut(ell(up(0,.83,0),(.135,.085,.09)),ell(up(0,.90,.03),(.075,.07,.08))),B,dict(g=20,tex=lambda p,n:-np.where(np.hypot(abs(p[:,0])-.06,p[:,1]-.80)<.022,.5,0))),(cap(up(0,.85,-.02),up(0,1.36,-.03),.032),B,dict(g=21,tex=lambda p,n:np.where((p[:,1]*17)%1<.4,-.35,.05)))]
    for j,(y,r) in enumerate(((1.28,.125),(1.215,.15),(1.15,.158),(1.085,.15),(1.025,.125))):
        c=up(0,y,.0)
        def rib(p,c=c,r=r):q=p-c;q=q.copy();q[:,1]+=q[:,2]*.35;return np.maximum(np.hypot(np.hypot(q[:,0],q[:,2]*1.3)-r,q[:,1])-.017,(.02-abs(q[:,0]))*(q[:,2]>0)-.0)*.75
        P.append((rib,B,dict(g=22+j)))
    P+=[(cap(up(0,1.30,.10),up(0,1.13,.125),.022),B,dict(g=28)),(cap(up(-.2,1.33,0),up(.2,1.33,0),.026),B,dict(g=29))]
    # fille rundt hoftene
    P.append((inter(cone(.50,.86,.20,.15,sq=.8,fold=.03,n=6,ph=t*.3,wall=.012),lambda p:(.56+.09*np.sin(p[:,0]*31)+.05*np.sin(p[:,2]*43)-p[:,1])),'blood',dict(g=30,tex=lambda p,n:.25*np.sin(np.arctan2(p[:,0],p[:,2])*6)+.2)))
    hc=up(0,1.53,.05);hc=hc+[.012*s,0,0];HM=rx(-.36)
    def sk(p):
        q=(p-hc)@HM;a=ell((0,.025,-.01),(.118,.125,.135))(q);b=box((0,-.075,.05),(.062,.045,.055),.025)(q);k=np.clip(.5+.5*(b-a)/.03,0,1);return b*(1-k)+a*k-.03*k*(1-k)
    def stex(p,n):
        q=(p-hc)@HM;x=abs(q[:,0]);e=(np.hypot(x-.050,(q[:,1]+.005)*.95)<.041)&(q[:,2]>0);nose=(x<.017)&(abs(q[:,1]+.05)<.018)&(q[:,2]>0);teeth=(q[:,1]<-.082)&(q[:,2]>.05)&((q[:,0]*34+.5)%1<.33);cr=(abs(q[:,0]-.05-.02*np.sin(q[:,1]*60))<.007)&(q[:,1]>.04);return -.4*teeth-.45*cr+.05,e|nose,'dark'
    P+=[(sk,B,dict(g=40,tex=stex)),(box(hc+HM@np.array([0,-.142,.05]),(.054,.022,.05),.018),B,dict(g=41,tex=lambda p,n:np.where(((p[:,0]-hc[0])*34+.5)%1<.33,-.35,0)))]
    for x in(-.046,.046):P.append((ell(hc+HM@np.array([x,-.005,.112]),(.018,.018,.022)),'eye',dict(em=.5,g=42)))
    shR=up(-.2,1.32,0);shL=up(.2,1.32,0);hR=shR+np.array([-.12,-.30+.42*at,.22-.05*at+.05*s*walk]);hL=shL+np.array([.08,-.42,.2-s*.12*walk])
    for sd,sh,h in((-1,shR,hR),(1,shL,hL)):
        el,ha=two(sh,h,.27,.27,(sd*.7,-.4,-.7));P+=[(cap(sh,el,.03,.024),B,dict(g=60+sd)),(cap(el,ha,.024,.02),B,dict(g=63+sd)),(ell(sh,(.05,)*3),B,dict(g=66+sd)),(ell(el,(.036,)*3),B,dict(g=66+sd)),(ell(ha,(.043,.05,.043)),B,dict(g=69+sd,tex=lambda p,n:np.where((p[:,1]*50)%1<.35,-.3,0)))]
        if sd<0:hR=ha
    bl=blade(hR,(-.12,.75+.4*at,.65-.9*at),(1,0,.2),L=.82,w=.05);bl[0]=(bl[0][0],'steel',dict(tex=lambda p,n:-.18+np.where(np.sin(p[:,1]*83+p[:,2]*61)>.5,-.18,0),sp=.3,g=50));bl=[(a,('leather' if m=='gold' else m),o) for a,m,o in bl];return P+bl
