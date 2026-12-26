"""Fliser, vegger, veggpynt og rekvisitter for de fem temaene."""
from export import *
T=24;NB=8;L=NB*T;WH=84
class Pn:
    def __init__(s,seed):s.r=np.random.default_rng(seed)
    def blob(s,h,w,c):return np.kron(s.r.random((h//c+1,w//c+1)),np.ones((c,c)))[:h,:w]
    def crack(s,t,x,y,a,n,d=-.42):
        h,w=t.shape
        for i in range(n):
            a+=s.r.normal(0,.45);x+=np.cos(a);y+=np.sin(a);X,Y=int(x)%w,int(y)
            if not 0<=Y<h:return
            t[Y,X]+=d
            if Y+1<h:t[Y+1,X]+=.12
            if s.r.random()<.06 and n>10:s.crack(t,x,y,a+s.r.choice([-1,1]),n//2)
def slab(t,p,q,r2,s2,tone,g=-.6,hi=.13,lo=.14):
    t[q:s2,p:r2]+=tone;t[q:s2,p]=g;t[q,p:r2]=g;t[q+1:s2-1,p+1]+=hi;t[q+1,p+1:r2-1]+=hi;t[s2-1,p+1:r2]-=lo;t[q+1:s2,r2-1]-=lo
YX=np.mgrid[0:L,0:L]
def grime(P,t):t+=(P.blob(L,L,3)>.86)*-.09+(P.blob(L,L,2)>.92)*.08+(P.blob(L,L,5)>.8)*-.06
def patch(P,t,m,mat,n,r0,r1,tone=.1):
    yy,xx=YX
    for _ in range(n):
        cx,cy=P.r.random(2)*L;dx=abs(xx-cx);dy=abs(yy-cy);dx=np.minimum(dx,L-dx);dy=np.minimum(dy,L-dy);k=(np.hypot(dx,dy)<P.r.uniform(r0,r1))&((t<-.4)|(P.blob(L,L,2)>.78));m[k]=MI[mat];t[k]=np.where(t[k]<-.4,-.1,tone)
def floors(k):
    P=Pn({'krypt':7,'druknet':11,'kapell':13,'galleri':17,'klokke':19}[k]);t=np.zeros((L,L));yy,xx=YX;r=P.r
    if k=='krypt':
        m=np.full((L,L),MI['floor']);done=np.zeros((NB,NB),bool)
        for j in range(NB):
            for i in range(NB):
                if done[j,i]:continue
                q=r.random();a=b=1
                if q<.22 and i+1<NB and not done[j,i+1]:a=2
                elif q<.4 and j+1<NB:b=2
                done[j:j+b,i:i+a]=True;x0,y0,x1,y1=i*T,j*T,(i+a)*T,(j+b)*T;c=[(x0,y0,x1,y1)]
                if a==b==1 and r.random()<.55:h=int(r.integers(8,17));c=[(x0,y0,x0+h,y1),(x0+h,y0,x1,y1)] if r.random()<.5 else [(x0,y0,x1,y0+h),(x0,y0+h,x1,y1)]
                for s in c:slab(t,*s,r.normal(0,.055))
        grime(P,t);patch(P,t,m,'moss',22,4,11)
        for _ in range(2):
            cx,cy=r.random(2)*L*.7+25;d=np.hypot(xx-cx,yy-cy)/r.uniform(9,15)+P.blob(L,L,3)*.45;q=((d<1)&(t>-.45))|((d<1.25)&(P.blob(L,L,2)>.72));m[q]=MI['blood'];t[q]*=.5
    if k=='druknet':
        m=np.full((L,L),MI['f_d'])
        for j in range(NB*2):
            for i in range(NB):
                o=(j%2)*12;x0=i*T+o;x1=x0+T;tn=r.normal(0,.06)
                for a,b in(((x0,min(x1,L)),) if x1<=L else ((x0,L),(0,x1-L))):t[j*12:j*12+12,a:b]+=tn;t[j*12,a:b]=-.6;t[j*12+1,a:b]+=.12;t[j*12+11,a:b]-=.12
                t[j*12:j*12+12,x0%L]=-.6;t[j*12+1:j*12+11,(x0+1)%L]+=.12
        grime(P,t)
        for cx,cy in((48,48),(144,144)):   # mosaikksol
            d=np.hypot(xx+.5-cx,yy+.5-cy);a=np.arctan2(yy+.5-cy,xx+.5-cx);q=d<21;m[q]=MI['w_d'];t[q]=np.where((np.sin(a*8)>.2)&(d>7)&(d<17),.32,-.05)[q];m[q&(np.sin(a*8)>.2)&(d>7)&(d<17)]=MI['gold'];t[q&(np.sin(a*8)>.2)&(d>7)&(d<17)]=-.12;t[(abs(d-21)<.8)|(abs(d-6.5)<.6)]=-.5;t[q&(P.blob(L,L,3)>.84)]-=.2
        patch(P,t,m,'alge',30,5,13,.05);q=(P.blob(L,L,2)>.985);m[q]=MI['bone'];t[q]=.1
    if k=='kapell':
        m=np.zeros((L,L),int);c=((xx//T)+(yy//T))%2;m[:]=np.where(c==0,MI['f_c'],MI['f_c2'])
        for j in range(NB):
            for i in range(NB):slab(t,i*T,j*T,i*T+T,j*T+T,r.normal(0,.04),hi=.10,lo=.10)
        for _ in range(30):P.crack(t,r.random()*L,r.random()*L,r.random()*6.28,int(r.integers(6,20)),.13)
        for j in range(0,NB,2):
            for i in range(0,NB,2):
                cx,cy=(i+1)*T,(j+1)*T;d=abs(xx+.5-cx)+abs(yy+.5-cy);q=d<7.5;m[q]=MI['gold'];t[q]=np.where(d<4.5,-.42,-.12)[q];t[(d>=7.5)&(d<8.6)]=-.55
        grime(P,t);t+=(P.blob(L,L,3)>.93)*.07
    if k=='galleri':
        m=np.full((L,L),MI['f_g'])
        for j in range(NB):
            for i in range(NB):slab(t,i*T,j*T,i*T+T,j*T+T,r.normal(0,.03),g=-.38,hi=.06,lo=.08)
        u,v=xx%T,yy%T;du=np.minimum(u,T-u);dv=np.minimum(v,T-v);q=(du+dv)<6;m[q]=MI['f_g2'];t[q]=-.12;t[(du+dv)==6]=-.42
        for _ in range(12):
            tt=np.zeros((L,L));P.crack(tt,r.random()*L,r.random()*L,r.random()*6.28,int(r.integers(12,40)),1);q=tt>.5;m[q]=MI['gold'];t[q]=-.1
        t+=(P.blob(L,L,3)>.88)*-.05+(P.blob(L,L,6)>.85)*-.04
    if k=='klokke':
        m=np.full((L,L),MI['f_b'])
        for j in range(NB):
            for i in range(NB):
                x0,y0=i*T,j*T;slab(t,x0,y0,x0+T,y0+T,r.normal(0,.05));
                if (i+j)%4==0:
                    s=(slice(y0+3,y0+21),slice(x0+3,x0+21));m[s]=MI['iron'];t[s]=np.where(((xx%T)%5==0)|((yy%T)%5==0),.22,-.35)[s]
                    for a,b in((4,4),(19,4),(4,19),(19,19)):m[y0+b,x0+a]=MI['bronze'];t[y0+b,x0+a]=.25
                elif r.random()<.5:slab(t,x0+12,y0,x0+T,y0+T,r.normal(0,.05))
        grime(P,t);q=(P.blob(L,L,3)>.99);m[q]=MI['blood'];t[q]*=.4
    if k in('krypt','druknet','klokke'):
        for _ in range(22):P.crack(t,r.random()*L,r.random()*L,r.random()*6.28,int(r.integers(8,30)))
    return t,m
def walls(k):
    P=Pn({'krypt':3,'druknet':5,'kapell':6,'galleri':8,'klokke':9}[k]);t=np.zeros((WH,L));m=np.full((WH,L),MI[dict(krypt='stone',druknet='w_d',kapell='w_c',galleri='w_g',klokke='w_b')[k]]);r=P.r;yy,xx=np.mgrid[0:WH,0:L];y=0;first=True
    BW=dict(krypt=(13,23),druknet=(18,34),kapell=(24,25),galleri=(24,25),klokke=(9,13))[k];BH=dict(krypt=[8,9,10],druknet=[11,13],kapell=[16],galleri=[84],klokke=[6])[k]
    if k!='galleri':
        n=0
        while y<WH:
            h=(13 if k!='klokke' else 12) if first else int(r.choice(BH));w0=int(r.integers(0,14)) if k in('krypt','druknet') else (n%2)*(BW[0]//2);x=0;cu=[]
            while x<L:w=int(r.integers(*BW)) if not first else 24;w=L-x if L-x<BW[0]+4 else w;cu.append((x,min(L,x+w)));x+=w
            y1=min(WH,y+h)
            for a,b in cu:
                c=(np.arange(a,b)+w0)%L;t[y:y1,c]+=r.normal(0,.07 if k!='kapell' else .035);t[y1-1,c]+=.17;t[y,c]=-.45;t[y:y1,c[-1]]=-.45;t[y+1:y1,c[0]]+=.08
                if r.random()<.1:t[y+1:y1-1,c[1:-1]]-=.17
            y+=h;first=False;n+=1
        t+=(P.blob(WH,L,3)>.87)*-.1+(P.blob(WH,L,2)>.93)*.08
    if k=='krypt':
        for _ in range(12):
            cx=r.random()*L;q=(abs((xx-cx+L/2)%L-L/2+3*np.sin(yy*.4))<r.uniform(2,6)*np.clip(1-yy/r.uniform(10,34),0,1)**.6)&(P.blob(WH,L,2)>.25);m[q]=MI['moss'];t[q]*=.5
    if k=='druknet':
        ln_=30+4*np.sin(xx*2*np.pi/L*3)+2*np.sin(xx*2*np.pi/L*11);t[yy<ln_]-=.10;q=(abs(yy-ln_)<1.2)|((yy<ln_)&(P.blob(WH,L,2)>.80));m[q]=MI['alge'];t[q]=.02
        for _ in range(16):
            cx=r.random()*L;l=r.uniform(14,42);d=abs((xx-cx+L/2)%L-L/2+1.5*np.sin(yy*.3+cx));q=(yy>WH-l)&(d<2.6*np.clip((yy-(WH-l))/l,0,1)+.5);m[q]=MI['alge'];t[q]=(.12-.3*(d>1.4))[q]
    if k=='kapell':
        for x0 in range(0,L,48):
            for o,tn in((0,-.4),(1,.22),(2,.1),(3,.04),(4,-.12),(5,-.4)):t[:,x0+o]=tn
        for y0,mt in((13,'gold'),(62,'gold')):m[y0:y0+3]=MI[mt];t[y0:y0+3]=np.array([-.4,-.12,.16])[:,None];t[y0+1,xx[0]%6==0]=-.3
    if k=='galleri':
        u=(xx%24)-11.5;v=((yy-28)%28)-13.5;a=np.arctan2(v,u);d=np.hypot(u,v*.85);q=(d<7.5+2.2*np.cos(a*4))&(d>3.4)|(d<1.6);t+=np.where(q,.11,0);t+=np.where((xx%24)==0,-.06,0)+(P.blob(WH,L,3)>.93)*-.08
        lo=yy<25;m[lo]=MI['f_g'];t[lo]=-.12;pu=xx%24;q=lo&(pu>3)&(pu<21)&(yy>5)&(yy<20);t[q]=-.2;t[lo&(((pu==3)|(pu==21))&(yy>4)&(yy<21))]=.1;t[lo&((yy==5)&(pu>2)&(pu<22))]=.12;t[lo&((yy==20)&(pu>2)&(pu<22))]=-.38;t[yy<2]=-.35
        for y0 in(25,WH-9):m[y0:y0+3]=MI['gold'];t[y0:y0+3]=np.array([-.35,-.05,.2])[:,None]
        m[WH-6:]=MI['f_g'];t[WH-6:]=np.array([-.3,-.05,-.05,-.2,.0,.1])[:,None]
        for _ in range(5):P.crack(t,r.random()*L,WH-10,-1.57+r.normal(0,.4),int(r.integers(10,30)),-.35)
    if k=='klokke':
        for y0 in(12,56):m[y0:y0+5]=MI['iron'];t[y0:y0+5]=np.array([-.45,-.05,-.02,.08,.28])[:,None];q=(yy==y0+2)&(xx%8==3);m[q]=MI['bronze'];t[q]=.3
    if k in('krypt','druknet','klokke'):
        for _ in range(9):P.crack(t,r.random()*L,r.random()*WH,r.random()*6.28,int(r.integers(8,26)),-.35)
    return t,m
def decals(k):
    """24 brede felt som legges over veggen. mat -1 = gjennomsiktig."""
    yy,xx=np.mgrid[0:WH,0:T];cx=12;dx=abs(xx+.5-cx);out=[]
    base=dict(krypt='stone',druknet='w_d',kapell='w_c',galleri='f_g',klokke='w_b')[k]
    def arch(y0,w,h,fill):
        t=np.zeros((WH,T));m=np.full((WH,T),-1);yc=y0+h-w/2;ins=np.where(yy<yc,dx<w/2,np.hypot(dx,yy+.5-yc)<w/2)&(yy>=y0);w2=w+8;ring=np.where(yy<yc,dx<w2/2,np.hypot(dx,yy+.5-yc)<w2/2)&(yy>=y0)&~ins;a=np.arctan2(yy-yc,xx+.5-cx);sg=np.where(yy<yc,yy%8==0,((a*w2/2)%7)<1);m[ring]=MI[base];t[ring]=.12;t[ring&sg]=-.45;e=np.where(yy<yc,dx>w2/2-1.2,np.hypot(dx,yy+.5-yc)>w2/2-1.2);t[ring&e]=-.4
        s=(yy>=y0-4)&(yy<y0);m[s]=MI[base];t[s]=.1;t[yy==y0-1]=.32;t[yy==y0-4]=-.4;fill(t,m,ins);return t,m
    def dark(t,m,q):m[q]=MI['dark'];t[q]=-.5
    def ban(c1,c2,emb):
        t=np.zeros((WH,T));m=np.full((WH,T),-1);yb=WH-14-yy;low=46-5*abs(np.sin(xx*.55))-7*(dx<4)*(1-dx/4)+4*np.sin(xx*.21);q=(dx<=10)&(yb>=0)&(yb<low);m[q]=MI[c1];t[q]=(.02+.17*np.sin(xx*.62+yb*.05)-.004*yb)[q];b=q&(dx>=8.6);m[b]=MI[c2];t[b]=-.12;e=emb(dx,yb-19)&q;m[e]=MI['bone' if c1!='rose' else 'gold'];t[e]=.05;r=(dx<=12)&(yb<0)&(yb>=-3);m[r]=MI['wood'];t[r]=np.where(yb[r]==-3,.3,0.);return t,m
    sk=lambda X,Y:((np.hypot(X,Y)<6.6)|((X<4)&(Y>3)&(Y<10)))&~((np.hypot(X-3,Y-.5)<1.9)|((X<1)&(abs(Y-4)<1.2))|((Y>6.5)&(xx%2==0)))
    bel=lambda X,Y:((Y>-7)&(Y<5)&(X<2.5+(Y+7)*.33))|((Y>=5)&(Y<7)&(X<7.5))|((Y>=8)&(np.hypot(X,Y-9)<2))
    if k=='krypt':out=[arch(26,14,25,dark),ban('red','gold',sk),arch(26,14,25,dark)]
    if k=='druknet':
        def gr(t,m,q):m[q]=MI['dark'];t[q]=-.5;g=q&((xx%4==0)|(yy%9==0));m[g]=MI['rust'];t[g]=.0;w=q&(yy<30)&~g;m[w]=MI['alge'];t[w]=-.1
        def fi(t,m,q):m[q]=MI['w_d'];t[q]=-.25;y=yy-44;f=(np.hypot(dx*1.6,y)<9)|((y<-6)&(y>-15)&(dx<(-y-5)*.6));f&=q;m[f]=MI['bronze'];t[f]=(-.05+.25*((xx+yy)%3==0))[f];e=(np.hypot(dx-2,y-3)<1.5)&q;m[e]=MI['dark'];t[e]=0
        out=[arch(22,14,34,gr),arch(26,16,34,fi),arch(22,14,34,gr)]
    if k=='kapell':
        def gl(c):
            def f(t,m,q):
                ym=yy-22;cel=((xx//3)*7+(yy//6)*5+c)%5;m[q]=np.array([MI['glasb'],MI['glasr'],MI['glasb'],MI['glasg'],MI['glasb']])[cel][q];t[q]=(-.05+.18*((xx*3+yy)%7<2))[q];ld=q&(((xx-1)%4==0)&((yy//6)%2==0)|(yy%6==0)|(abs(dx-abs(((yy)%24)-12)*.6)<.6));m[ld]=MI['dark'];t[ld]=-.2
                s=q&(np.hypot(dx,(yy-50)*.9)<4.2);m[s]=MI['bone' if c else 'glasg'];t[s]=.1;s=q&((np.hypot(dx-1.6,yy-51)<1.1)|((dx<2.2)&(yy<47)&(yy>44)&(xx%2==0)))&(c>0);m[s]=MI['dark'];t[s]=0
            return f
        out=[arch(18,14,48,gl(0)),arch(18,14,48,gl(2)),ban('purple','gold',lambda X,Y:((X<1.6)&(abs(Y-1)<9))|((abs(Y+2)<1.6)&(X<5.5)))]
    if k=='galleri':
        def por(c):
            t=np.zeros((WH,T));m=np.full((WH,T),-1);q=(dx<11)&(yy>=30)&(yy<66);m[q]=MI['gold'];t[q]=np.where((xx+yy)%5==0,.25,-.05)[q];t[q&((dx>10)|(yy==30)|(yy==65))]=-.3;i=(dx<8)&(yy>=33)&(yy<63);m[i]=MI['petrol'];t[i]=(-.25+.008*(yy-33))[i];b=i&(yy<44-dx*.45)&(dx<7);m[b]=MI[['red','green','crim'][c]];t[b]=.05*np.sin(xx*2.)[b];h=i&(np.hypot(dx*1.1,yy-49)<5.2);m[h]=MI[['skin','bone','skin'][c]];t[h]=np.where(xx>12,-.2,.08)[h]
            if c==1:e=(np.hypot(dx-2,yy-49.5)<1.4)|((dx<2.5)&(yy==46)&(xx%2==0))
            else:hr=i&(yy>50)&(np.hypot(dx,yy-50)<6);m[hr]=MI[['hair','hair','wood'][c]];t[hr]=-.1;e=((abs(dx-2)<.6)&(yy==49)) if c==0 else i&(abs(yy-49)<1.2)&(dx<4)
            m[e]=MI['dark'];t[e]=0;gl=i&(abs((xx-yy*.5)%17-3)<.8);t[gl]+=.18;return t,m
        out=[por(0),por(1),por(2)]
    if k=='klokke':
        def fu(t,m,q):m[q]=MI['fr'];v=np.clip(.95-(yy-22)/30-.25*abs(np.sin(xx*1.1)),.05,.95);t[q]=v[q];g=q&((xx%4==0)|(yy%12==0));m[g]=MI['iron'];t[g]=-.1
        out=[ban('crim','bronze',bel),arch(24,14,30,fu),ban('crim','bronze',sk)]
    return out
def enc(t,m):
    e=np.isin(m,list(EM|{MI['fr'],MI['fg']}));return np.stack([np.where(m<0,255,m),np.where(e,np.clip(t,0,1)*255,np.clip(np.round((t+1)*110),0,255)),np.zeros(t.shape)],-1).astype(np.uint8)
# ---------- rekvisitter ----------
cr=lambda p,n:-np.where((np.sin(p[:,1]*37+p[:,0]*50)*np.sin(p[:,2]*60))>.82,.2,0)
fl=lambda p,n:np.where(np.sin(np.arctan2(p[:,0],p[:,2])*9)>.55,-.24,.05)+cr(p,n)
rg=np.random.default_rng(4)
SK=[(f,m,o) for f,m,o in skeleton() if o['g'] in(40,41)]
def skull_(x,y,z,yaw,s=1.,g=10):
    R_=ry(yaw);c=np.array([x,y,z],float);return [(lambda p,f=f:f(((p-c)@R_)/s+[0,1.42,.1522])*s,m,dict(o,g=g+i,tex=(lambda TX:lambda p,n:TX(((p-c)@R_)/s+[0,1.42,.1522],n))(o['tex']))) for i,(f,m,o) in enumerate(SK)]
def bones(n,s,g=30):
    P=[]
    for i in range(n):
        a=rg.random()*3.14;c=np.array([rg.normal(0,s),.035+.05*(i%3),rg.normal(0,s)]);v=np.array([np.cos(a),rg.normal(0,.12),np.sin(a)])*.15;P+=[(cap(c-v,c+v,.02),'bone',dict(g=g+i)),(ell(c-v,(.036,)*3),'bone',dict(g=g+i)),(ell(c+v,(.036,)*3),'bone',dict(g=g+i))]
    return P
def cand(x,z,h,y=0,g=60):return [(cap((x,y,z),(x,y+h,z),.045,.036),'bone',dict(g=g,tex=lambda p,n:np.where(np.sin(np.arctan2(p[:,0]-x,p[:,2]-z)*5+p[:,1]*20)>.6,-.15,.12)))]
def cands(l,y=0):
    P=[];F=[]
    for i,(x,z,h) in enumerate(l):P+=cand(x,z,h,y,60+i);F.append([x,y+h+.05,z,.6])
    return P,F
def pillar(h,brk,mat='stone',cap_=False,extra=[]):
    P=[(box((0,.10,0),(.42,.10,.42),.02),mat,dict(g=0,tex=cr)),(tor((0,.25,0),.30,.07),mat,dict(g=1)),(lambda p:np.maximum(np.maximum(np.hypot(p[:,0],p[:,2])-.29,p[:,1]-h-(.10*np.sin(p[:,0]*13)+.08*np.sin(p[:,2]*17))*brk),.2-p[:,1])*.8,mat,dict(g=2,tex=lambda p,n:fl(p,n)-np.where(abs(p[:,1]-1.0)<.02,.35,0)))]
    if cap_:P+=[(tor((0,h-.05,0),.30,.06),mat,dict(g=3)),(box((0,h+.08,0),(.40,.10,.40),.02),mat,dict(g=4))]
    return P+list(extra)
def bell_(c,s,g=20,tilt=np.eye(3)):
    c=np.array(c,float);v=lambda p:((p-c)@tilt)/s
    def f(p):k=v(p);y=k[:,1];r=np.hypot(k[:,0],k[:,2]);h=np.clip(y/.30,0,1);R1=.225-.085*h**.55-.09*h**6;return np.maximum(np.maximum(r-R1,-(r-R1+.035)*(y<.24)-1*(y>=.24)),np.maximum(-y,y-.31))*.6*s
    return [(f,'bronze',dict(sp=1,g=g,tex=lambda p,n:np.where(v(p)[:,1]<.035,.25,0)-np.where(abs(v(p)[:,1]-.07)<.008,.35,0)+np.where(abs(v(p)[:,1]-.2)<.012,.25,0)+cr(p,n))),(lambda p:(np.hypot(np.hypot(v(p)[:,0],v(p)[:,1]-.34)-.04,v(p)[:,2])-.014)*s,'bronze',dict(g=g+1)),(lambda p:ell((0,-.02,0),(.045,.06,.045))(v(p))*s,'iron',dict(g=g+2))]
def props():
    J={}
    def add(n,P,F=[],yaw=0.):J[n]=(P,F,yaw)
    def big(P,q):
        # Samme form, q ganger så stor
        def one(f,m,o):
            o=dict(o)
            if 'tex' in o:t=o['tex'];o['tex']=lambda p,n:t(p/q,n)
            return (lambda p:f(p/q)*q),m,o
        return [one(*e) for e in P]
    ar=[(box((-.72,.10,0),(.24,.10,.24),.02),'stone',dict(g=0,tex=cr)),(box((.72,.10,0),(.24,.10,.24),.02),'stone',dict(g=1,tex=cr))]+[(box((s*.72,.80,0),(.15,.62,.16),.02),'stone',dict(g=2+(s>0),tex=lambda p,n:cr(p,n)-np.where((p[:,1]*3.6)%1<.09,.4,0))) for s in(-1,1)]
    def ring(p):r=np.hypot(p[:,0],p[:,1]-1.38);return np.maximum(np.maximum(abs(r-.72)-.15,abs(p[:,2])-.17),1.38-p[:,1])
    ar+=[(ring,'stone',dict(g=5,tex=lambda p,n:cr(p,n)-np.where(((np.arctan2(p[:,1]-1.38,p[:,0])/np.pi*7)%1)<.1,.4,0)))]+skull_(0,2.17,.16,0,1.25,40);add('port',ar,yaw=.785)
    for nm,yw in(('porX',np.pi/2),('porZ',0.)):add(nm,ar+[(box((0,.035,.30),(.80,.035,.20),.01),'stone',dict(g=60,tex=cr))],yaw=yw)
    # The Endless Stair: dobbel bue i blek stein, uten fløyer, med en stein for hver Echo-familie
    def ring2(p):r=np.hypot(p[:,0],p[:,1]-1.38);return np.maximum(np.maximum(abs(r-.90)-.055,abs(p[:,2])-.23),1.38-p[:,1])
    st=ar[:5]+[(ring2,'w_c',dict(g=70,tex=lambda p,n:cr(p,n)-.20-np.where(((np.arctan2(p[:,1]-1.38,p[:,0])/np.pi*15)%1)<.12,.35,0)))]+[(box((s*.90,.74,0),(.055,.64,.23),.015),'w_c',dict(g=71+(s>0),tex=lambda p,n:cr(p,n)-.20-np.where((p[:,1]*3.6)%1<.07,.35,0))) for s in(-1,1)]
    for q,(an,m) in enumerate(((2.36,'fire'),(np.pi/2,'arc'),(.78,'bone'))):
        c=np.array([.82*np.cos(an),1.38+.82*np.sin(an),.20]);st+=[(ell(c,(.15,.15,.07)),'bronze',dict(g=74+q,tex=lambda p,n:-.25+0*p[:,0])),((lambda p,c=c:(abs(p[:,0]-c[0])/.095+abs(p[:,1]-c[1])/.115+abs(p[:,2]-c[2]-.05)/.07-1)*.05),m,dict(g=78+q,em=.42 if m!='bone' else .55))]
    st+=[(box((0,.05,.36),(.98,.05,.26),.012),'w_c',dict(g=82,tex=lambda p,n:cr(p,n)-.20))]
    add('porS',st,yaw=0.)
    pl=lambda p,n:np.where((p[:,1]*11)%1<.12,-.3,0)+.07*np.sin(p[:,0]*37+np.floor(p[:,1]*11)*5)
    add('benk',[(box((0,.36,.02),(.92,.04,.21),.01),'wood',dict(g=0,tex=lambda p,n:np.where((p[:,2]*13)%1<.13,-.28,.04))),(box((0,.68,-.19),(.92,.36,.035),.01),'wood',dict(g=1,tex=pl)),(box((0,1.05,-.19),(.95,.035,.06),.015),'wood',dict(g=2,tex=lambda p,n:.18+0*p[:,0])),(box((0,.17,-.16),(.88,.16,.03)),'wood',dict(g=3,tex=lambda p,n:-.2+0*p[:,0]))]
        +[(lambda p,s=s:np.maximum(box((s*.93,.50,-.01),(.045,.50,.25),.02)(p),(p[:,1]-.72)+(p[:,2]+.12)*1.1),'wood',dict(g=4+s,tex=lambda p,n:np.where(np.hypot(p[:,1]-.5,p[:,2])<.09,.3,0))) for s in(-1,1)])
    soul=[(lambda p:np.maximum(np.maximum(np.hypot(p[:,0],p[:,2])-.52-.03*np.sin(np.arctan2(p[:,0],p[:,2])*8),abs(p[:,1]-.09)-.09),-9),'stone',dict(g=0,tex=cr)),(cone(.16,.78,.30,.20,fold=.03,n=8),'stone',dict(g=1,tex=fl)),(cone(.74,1.0,.24,.47,wall=None),'stone',dict(g=2,tex=lambda p,n:cr(p,n)+np.where(abs(p[:,1]-.93)<.02,.3,0)+np.where(np.sin(np.arctan2(p[:,0],p[:,2])*10)>.8,-.3,0))),(ell((0,1.0,0),(.40,.05,.40)),'soul',dict(g=3,em=.6))]
    for i,a in enumerate((.4,1.97,3.54,5.11)):soul+=skull_(np.sin(a)*.47,.86,np.cos(a)*.47,a,.8,10+i*4)
    add('alter',soul,[[0,1.02,0,2.2]])
    rk=[(cap((s*.62,0,-.1),(s*.62,1.35,-.1),.05),'wood',dict(g=1+s)) for s in(-1,1)]+[(box((0,y,-.1),(.66,.05,.06)),'wood',dict(g=3+i)) for i,y in enumerate((.35,1.15))]+[(cap((x,.12,.08),(x*1.02,1.5,-.02),.022),'wood',dict(g=6+i)) for i,x in enumerate((-.42,.0))]+[(cap((-.42,1.45,-.02),(-.43,1.80,-.03),.055,.006),'steel',dict(g=9,sp=1)),(box((.11,1.40,-.02),(.10,.13,.02),.02),'steel',dict(g=10,sp=.8)),(box((.40,.85,.03),(.05,.50,.015),.01),'steel',dict(g=11,sp=1)),(box((.40,1.36,.03),(.13,.025,.03)),'gold',dict(g=12)),(cap((.40,1.36,.03),(.40,1.52,.03),.025),'leather',dict(g=13))]
    add('stativ',rk,yaw=0.)
    r=np.random.default_rng(3);bk_=[(box((0,1.0,0),(.72,1.0,.20),.02),'wood',dict(g=0,tex=lambda p,n:-.12+.1*np.sin(p[:,1]*40)))]
    for j in range(4):
        bk_.append((box((0,.32+.46*j,.06),(.64,.19,.16)),'dark',dict(g=1)));x=-.60
        while x<.55:w=r.uniform(.035,.07);h=r.uniform(.11,.17);c=['crim','blue','leather','green','purple'][r.integers(5)];bk_.append((box((x+w,.13+.46*j+h,.17),(w*.9,h,.10),.01),c,dict(g=2+len(bk_),tex=lambda p,n,y=.13+.46*j+h:np.where(abs(p[:,1]-y-.05)<.012,.35,0))));x+=2*w+r.uniform(0,.03)*(r.random()<.3)*8
    add('hylle',bk_)
    add('lys',[(box((0,.08,0),(.34,.08,.34),.02),'stone',dict(g=0,tex=cr)),(cone(.14,.62,.24,.12),'stone',dict(g=1,tex=fl)),(cone(.60,.86,.14,.30),'bronze',dict(g=2,sp=.7,tex=lambda p,n:np.where(p[:,1]>.80,.25,0)+np.where(np.sin(np.arctan2(p[:,0],p[:,2])*8)>.7,-.3,0))),(ell((0,.86,0),(.24,.05,.24)),'dark',dict(g=3))]+[(cap((s*.27,.80,c*.27),(s*.33,.98,c*.33),.03,.012),'bronze',dict(g=4)) for s,c in((1,0),(-1,0),(0,1),(0,-1))])
    for nm,yw in(('brX',np.pi/2),('brZ',0.)):add(nm,[(box((0,1.45,.03),(.06,.12,.03)),'iron',dict(g=0)),(cap((0,1.38,.05),(0,1.52,.2),.022),'iron',dict(g=1)),(cap((0,1.45,.2),(0,1.72,.24),.032,.045),'wood',dict(g=2)),(tor((0,1.71,.24),.055,.022),'iron',dict(g=3,sp=.6))],[[0,1.84,.24,1.]],yw)
    for nm,yw in(('niX',np.pi/2),('niZ',0.)):add(nm,skull_(-.15,.94,.02,-.2,.95,10)+skull_(.15,.94,.02,.25,.95,14)+skull_(0,1.13,.0,.1,.95,18),yaw=yw)
    hv=[(box((0,.80,0),(.36,.80,.20),.03),'stone',dict(g=0,tex=lambda p,n:cr(p,n)+np.where(abs(abs(p[:,0])-.29)<.015,-.3,0))),(ell((0,1.33,.18),(.13,.16,.09)),'stone',dict(g=1)),(ell((0,.95,.16),(.24,.30,.10)),'stone',dict(g=2,tex=lambda p,n:np.where(abs(p[:,0]+p[:,1]*.5-.5)<.02,-.3,0)+np.where(abs(-p[:,0]+p[:,1]*.5-.5)<.02,-.3,0))),(ell((0,.45,.16),(.18,.38,.09)),'stone',dict(g=3)),(box((0,.05,0),(.42,.06,.30),.02),'stone',dict(g=4)),(cap((0,.35,.27),(0,1.05,.27),.022),'steel',dict(g=5)),(cap((-.1,.88,.27),(.1,.88,.27),.022),'gold',dict(g=6))]
    add('krypt_s0',pillar(2.0,1.));add('krypt_s1',pillar(1.05,1.6));add('krypt_s2',hv,yaw=.785);add('steinZ',hv,yaw=0.);add('steinX',hv,yaw=np.pi/2)
    add('krypt_d0',bones(7,.17)+skull_(.18,.10,.18,.6,.95));add('krypt_d1',bones(4,.18));P,F=cands([(-.12,0,.24),(.06,.08,.14),(-.02,-.14,.10)]);add('krypt_d2',P,F);add('krypt_d3',skull_(0,.10,0,.5)+skull_(.22,.10,-.14,1.2)+skull_(.08,.30,-.05,.3))
    rope=[(tor((0,.70+.05*i,0),.31,.03),'wood',dict(g=20+i,tex=lambda p,n:np.where((np.arctan2(p[:,0],p[:,2])*9)%1<.4,-.25,.1))) for i in range(4)];barn=[(ell((np.sin(a)*.29,y,np.cos(a)*.29),(.055,.05,.055)),'bone',dict(g=30+i,tex=lambda p,n:.2*np.sin(p[:,1]*90))) for i,(a,y) in enumerate(((.5,.36),(.7,.44),(1.0,.35),(2,.4),(.2,1.3),(.35,1.38)))];wd=[(cap((np.sin(a)*.32,1.62,np.cos(a)*.32),(np.sin(a)*.34,y,np.cos(a)*.34),.045,.012),'alge',dict(g=40+i)) for i,(a,y) in enumerate(((.1,1.0),(.6,.75),(1.2,1.1),(1.7,.6),(-.4,1.2)))]
    add('druknet_s0',pillar(1.75,.5,extra=rope+barn+wd));add('druknet_s1',pillar(.8,1.7,extra=barn[:4]+wd[1:2]))
    st=[(box((0,.20,0),(.34,.20,.34),.02),'stone',dict(g=0,tex=cr)),(cone(.38,1.15,.27,.15,sq=.85,fold=.03,n=8),'f_g' if 0 else 'stone',dict(g=1,tex=lambda p,n:.2*np.sin(np.arctan2(p[:,0],p[:,2])*8)+cr(p,n)+.12)),(ell((0,1.18,0),(.18,.18,.13)),'stone',dict(g=2)),(ell((0,1.50,.03),(.10,.13,.11)),'stone',dict(g=3,tex=lambda p,n:.12)),(cap((-.17,1.25,0),(-.06,1.05,.24),.05),'stone',dict(g=4)),(cap((.17,1.25,0),(.06,1.05,.24),.05),'stone',dict(g=5)),(cap((0,1.1,.26),(.0,1.32,.26),.035),'bronze',dict(g=6))]+[(cap((s*.10,1.62,-.03),(s*.17,1.15,-.05),.05,.03),'alge',dict(g=8+s)) for s in(-1,1)]
    add('druknet_s2',st,yaw=.785)
    def fan(c,a,col,g):
        P=[]
        for i in range(5):v=np.array([np.sin(a+(i-2)*.45),1.2,np.cos(a+(i-2)*.45)*.6]);v/=np.linalg.norm(v);c_=np.array(c,float);P+=[(cap(c_,c_+v*(.22+.05*(i%2)),.028,.018),col,dict(g=g)),(ell(c_+v*(.25+.05*(i%2)),(.028,)*3),col,dict(g=g))]
        return P
    add('druknet_d0',fan((0,0,0),0,'rose',0)+fan((.2,0,.12),1,'gold',2));add('druknet_d1',[(cap((.1*np.sin(i*2.1),0,.1*np.cos(i*2.1)),(.17*np.sin(i*2.1+.4),.28+.1*(i%3),.17*np.cos(i*2.1)),.035,.012),'alge',dict(g=i)) for i in range(6)])
    kiste=big([(box((0,.13,0),(.24,.13,.16),.02),'wood',dict(g=0,tex=lambda p,n:np.where((p[:,1]*13)%1<.15,-.3,0))),(lambda p:np.maximum(np.hypot((p[:,1]-.27)*1.1,p[:,2])-.16,np.maximum(abs(p[:,0])-.24,.27-p[:,1])),'wood',dict(g=1,tex=lambda p,n:np.where((p[:,2]*13)%1<.15,-.3,0))),(box((0,.25,.165),(.04,.05,.015)),'gold',dict(g=2,sp=1)),(box((-.17,.2,0),(.025,.24,.17),.01),'gold',dict(g=3,sp=.6)),(box((.17,.2,0),(.025,.24,.17),.01),'gold',dict(g=3,sp=.6))],1.6);add('kisteZ',kiste,yaw=0.);add('kisteX',kiste,yaw=np.pi/2);add('druknet_d3',bones(3,.14)+skull_(0,.1,0,.8)+wd[:0]+[(cap((-.1,.2,.05),(.12,.02,.2),.03,.01),'alge',dict(g=50))])
    cl=[(box((0,.12,0),(.42,.12,.42),.02),'stone',dict(g=0))]+[(lambda p,x=x,z=z,r=r:np.maximum(np.hypot(p[:,0]-x,p[:,2]-z)-r,np.maximum(p[:,1]-2.2,.2-p[:,1])),'stone',dict(g=1+i,tex=lambda p,n:np.where(abs(p[:,1]-1.1)<.025,.25,0)-np.where(abs(p[:,1]-1.15)<.015,.3,0))) for i,(x,z,r) in enumerate(((0,0,.2),(.2,.2,.11),(-.2,.2,.11),(.2,-.2,.11),(-.2,-.2,.11)))]+[(box((0,2.28,0),(.38,.09,.38),.03),'gold',dict(g=8,sp=.5))]
    add('kapell_s0',cl)
    arms=[(cap((0,.05,0),(0,1.35,0),.03),'gold',dict(g=0,sp=.8)),(tor((0,.05,0),.18,.05),'gold',dict(g=1,sp=.8)),(ell((0,.7,0),(.06,.06,.06)),'gold',dict(g=2,sp=.8))]+[(cap((0,1.0,0),(x,1.2,z),.022),'gold',dict(g=3)) for x,z in((.3,0),(-.3,0),(0,.3),(0,-.3))];P,F=cands([(.3,0,.17),(-.3,0,.17),(0,.3,.17),(0,-.3,.17)],1.2);P2,F2=cands([(0,0,.2)],1.35);add('kapell_s1',arms+P+[(a,b,dict(c,g=70)) for a,b,c in P2],F+F2,.4)
    al=[(box((0,.42,0),(.42,.42,.26),.02),'stone',dict(g=0,tex=lambda p,n:cr(p,n)+np.where(abs(p[:,1]-.10)<.015,-.3,0))),(box((0,.86,0),(.46,.05,.31),.02),'stone',dict(g=1,tex=lambda p,n:.2)),(box((0,.52,.27),(.17,.40,.012)),'purple',dict(g=2,tex=lambda p,n:(np.where(abs(abs(p[:,0])-.145)<.015,.3,0),(abs(p[:,0])<.02)&(abs(p[:,1]-.55)<.13)|(abs(p[:,1]-.6)<.02)&(abs(p[:,0])<.07),'gold'))),(box((0,.93,.02),(.17,.03,.13),0,rx(.0)),'leather',dict(g=3)),(box((0,.965,.02),(.15,.015,.11)),'bone',dict(g=4,tex=lambda p,n:np.where(abs(p[:,0])<.012,-.4,0)-np.where((p[:,2]*30)%1<.35,.2,0)))];P,F=cands([(.34,.05,.18),(-.34,.05,.12),(-.3,-.12,.2)],.91);add('kapell_s2',al+P,F,.785)
    bk=lambda y,a,m,g:[(box((0,y,0),(.15,.035,.11),.008,ry(a)),m,dict(g=g)),(box((0,y,0),(.153,.018,.105),0,ry(a)),'bone',dict(g=g+1))]
    add('kapell_d0',bk(.04,.3,'crim',0)+bk(.12,.9,'blue',2)+bk(.20,.1,'leather',4));P,F=cands([(-.1,0,.3),(.08,.08,.2),(.02,-.15,.12),(-.2,.14,.08)]);add('kapell_d1',P,F);add('kapell_d2',[(box((0,.24,0),(.42,.035,.13),.01),'wood',dict(g=0,tex=lambda p,n:np.where((p[:,2]*16)%1<.2,-.25,0))),(box((0,.44,-.13),(.42,.13,.025),.01),'wood',dict(g=1)),(box((-.38,.22,-.02),(.03,.22,.13)),'wood',dict(g=2)),(box((.38,.22,-.02),(.03,.22,.13)),'wood',dict(g=3))],yaw=.3);add('kapell_d3',[(cap((-.16,.05,0),(.18,.05,.05),.04),'gold',dict(g=0,sp=.8)),(ell((.2,.06,.05),(.08,.07,.08)),'gold',dict(g=1,sp=.8))]+cand(-.1,.2,.05))
    W_='f_g';ped=[(box((0,.10,0),(.38,.10,.38),.02),'f_g2',dict(g=0)),(box((0,.38,0),(.30,.20,.30),.01),W_,dict(g=1,tex=lambda p,n:np.where((abs(p[:,1]-.38)<.12)&(np.maximum(abs(p[:,0]),abs(p[:,2]))>.28)&(np.minimum(abs(p[:,0]),abs(p[:,2]))<.19),-.13,0))),(box((0,.60,0),(.35,.04,.35),.01),'gold',dict(g=2,sp=.5))]
    fig=[(cone(.62,1.35,.23,.13,sq=.85,fold=.03,n=7),W_,dict(g=4,tex=lambda p,n:.15*np.sin(np.arctan2(p[:,0],p[:,2])*7))),(ell((0,1.38,0),(.17,.18,.12)),W_,dict(g=5)),(cap((0,1.5,0),(0,1.62,.01),.05),W_,dict(g=6)),(cap((.16,1.46,0),(.34,1.70,.10),.05,.04),W_,dict(g=8)),(cap((.34,1.70,.10),(.28,1.95,.16),.04,.03),W_,dict(g=9)),(cap((-.16,1.46,0),(-.24,1.25,.06),.052),W_,dict(g=10,tex=cr))]
    add('galleri_s0',ped+fig+[(ell((0,1.74,.02),(.10,.125,.11)),W_,dict(g=7,tex=lambda p,n:-np.where((abs(abs(p[:,0])-.04)<.02)&(abs(p[:,1]-1.75)<.015),.4,0)))],yaw=.6);add('galleri_s1',ped+fig[:3]+[(ell((.02,1.62,0),(.07,.05,.07)),'f_g2',dict(g=7))]+[fig[5]],yaw=.9)
    mir=[(lambda p:np.maximum(ell((0,1.0,0),(.38,.86,.4))(p),abs(p[:,2])-.05),'gold',dict(g=0,sp=.8,tex=lambda p,n:np.where((np.arctan2(p[:,0],p[:,1]-1)*7)%1<.3,-.25,.05))),(lambda p:np.maximum(ell((0,1.0,0),(.30,.75,.4))(p),abs(p[:,2]-.02)-.05),'petrol',dict(g=1,tex=lambda p,n:np.where(abs((p[:,0]*1.4+p[:,1])%.55-.2)<.05,.35,.12)-np.where((abs(p[:,0]-.4*(p[:,1]-1.1))<.012)|(abs(p[:,0]+.8*(p[:,1]-1.15))<.012)|(abs(p[:,1]-1.1-.2*p[:,0])<.012),.6,0))),(box((-.28,.1,0),(.06,.1,.2),.02),'gold',dict(g=2)),(box((.28,.1,0),(.06,.1,.2),.02),'gold',dict(g=3))];add('galleri_s2',mir,yaw=.785)
    sh=[(lambda p,c=c,a=a,s=s:np.maximum(np.maximum(abs(p[:,1]-.03-.1*(p[:,0]-c[0]))-.012,((p-[c[0],0,c[1]])@ry(a))[:,0]-s),np.maximum(-((p-[c[0],0,c[1]])@ry(a))[:,0]+((p-[c[0],0,c[1]])@ry(a))[:,2]-s*.5,-((p-[c[0],0,c[1]])@ry(a))[:,2]-s*.7)),'petrol',dict(g=i,tex=lambda p,n:.35)) for i,(c,a,s) in enumerate((((0,0),.3,.15),((.22,.12),1.7,.1),((-.2,.16),3,.11),((.05,-.24),4.2,.09)))];add('galleri_d0',sh)
    add('galleri_d1',[(ell((0,.13,0),(.12,.13,.14)),W_,dict(g=0,tex=lambda p,n:-np.where((np.hypot(abs(p[:,0])-.045,p[:,1]-.16)<.022),.5,0))),(ell((0,.2,-.05),(.13,.09,.12)),W_,dict(g=1,tex=lambda p,n:.2*np.sin(p[:,0]*60)))],yaw=1.0)
    ro=[]
    for i,(x,z) in enumerate(((0,0),(.2,.1),(-.15,.16))):ro+=[(cap((x,.02,z),(x+.15,.03,z-.1),.014),'green',dict(g=i*2)),(ell((x,.06,z),(.06,.05,.06)),'rose',dict(g=i*2+1,tex=lambda p,n:.25*np.sin(np.hypot(p[:,0]*70,p[:,2]*70))))]
    add('galleri_d2',ro);add('galleri_d3',[(box((0,.05,0),(.27,.035,.2),.01,ry(.2)),'gold',dict(g=0,tex=lambda p,n:np.where((p[:,0]*20+p[:,2]*20)%1<.3,.2,0))),(box((0,.075,0),(.2,.02,.13),0,ry(.2)),'crim',dict(g=1,tex=lambda p,n:.2*np.sin(p[:,0]*30)))])
    fr=[(cap((s*.36,0,.0),(s*.30,1.9,0),.055),'wood',dict(g=0+(s>0),tex=lambda p,n:.15*np.sin(p[:,1]*30))) for s in(-1,1)]+[(cap((-.42,1.9,0),(.42,1.9,0),.06),'wood',dict(g=2)),(box((0,.05,0),(.44,.05,.22),.02),'iron',dict(g=3)),(cap((0,1.75,0),(0,1.88,0),.03),'iron',dict(g=4))];b=fr+bell_((0,.82,0),1.35)
    add('klokke_s0',b,yaw=.785);add('klokke_s1',b,yaw=.785);add('klokke_s2',b,yaw=.785);add('klokke_d0',bell_((-.05,.17,0),.75,20,rz(1.35)));add('klokke_d1',bones(6,.17)+skull_(.1,.1,.15,.6));add('klokke_d2',[(lambda p,c=(-.36+.12*i,.03+.02*(i%2),.12*np.sin(i*1.1)),q=i%2:(np.hypot(np.hypot((p[:,0]-c[0])*.8,(p[:,2] if not q else p[:,1]*1.)-(c[2] if not q else c[1]))-.05,(p[:,1]-c[1]) if not q else (p[:,2]-c[2]))-.018),'iron',dict(g=i,tex=lambda p,n:.2)) for i in range(7)]);P,F=cands([(-.12,0,.24),(.06,.08,.14)]);add('klokke_d3',P,F)
    # Ting som kan knuses
    add('krukke',[(cone(.02,.30,.11,.24),'leather',dict(g=0,tex=lambda p,n:np.where(abs(p[:,1]-.25)<.018,-.35,0))),(cone(.29,.46,.24,.11),'leather',dict(g=1,tex=lambda p,n:np.where(abs(p[:,1]-.36)<.02,.3,0))),(cone(.45,.56,.10,.15),'leather',dict(g=2,tex=lambda p,n:.12+0*p[:,1])),(ell((0,.57,0),(.11,.02,.11)),'dark',dict(g=3))])
    plank=lambda p,n:np.where((p[:,1]*8.5)%1<.12,-.35,0)+.08*np.sin(p[:,0]*31+p[:,2]*27+np.floor(p[:,1]*8.5)*4)
    add('kasse',[(box((0,.27,0),(.24,.25,.24),.01),'wood',dict(g=0,tex=plank))]+[(box((x,.27,z),(.04,.27,.04),.01),'wood',dict(g=1,tex=lambda p,n:.16+0*p[:,0])) for x in(-.23,.23) for z in(-.23,.23)]+[(box((0,y,0),(.265,.035,.265),.01),'wood',dict(g=2+i,tex=lambda p,n:.10+.1*np.sin(p[:,0]*40))) for i,y in enumerate((.04,.50))])
    stav=lambda p,n:np.where((np.arctan2(p[:,0],p[:,2])*2.4)%1<.13,-.35,.03)
    add('tonne',[(lambda p:np.maximum(np.hypot(p[:,0],p[:,2])-.25+.6*(p[:,1]-.34)**2,abs(p[:,1]-.34)-.33)*.85,'wood',dict(g=0,tex=stav))]+[(tor((0,y,0),.245,.025),'iron',dict(g=1+i,sp=.6)) for i,y in enumerate((.16,.52))]+[(box((0,.665,0),(.18,.012,.18)),'wood',dict(g=4,tex=lambda p,n:np.where((p[:,0]*9)%1<.14,-.3,.1)))])
    return J
_J=None
def prj(n):
    global _J
    if _J is None:
        rg.bit_generator.state=np.random.default_rng(4).bit_generator.state;_J=props()
    P,F,yaw=_J[n];r=raw(P,yaw,1.,150,150,75,115,rad=1.5,hgt=2.9,depth=True);R_=ry(yaw);r['fl']=[[*np.round(R_@np.array(f[:3]),3).tolist(),f[3]] for f in F];return r
if __name__=='__main__':
    K=['krypt','druknet','kapell','galleri','klokke'];A=np.full((5*L+5*WH,L+72,3),255,np.uint8)
    for i,k in enumerate(K):
        A[i*L:(i+1)*L,:L]=enc(*floors(k));A[5*L+i*WH:5*L+(i+1)*WH,:L]=enc(*walls(k))
        for j,d in enumerate(decals(k)):A[5*L+i*WH:5*L+(i+1)*WH,L+j*24:L+(j+1)*24]=enc(*d)
    print('tex',write('tex',A,dict(k=K))//1024,'kB')
    import cells, vault # delene til The Endless Cells og The Vault ligger i samme ark
    N=list(props());C=list(cells.deler());V=list(vault.deler())
    with Pool(4) as p:F=p.map(prj,N)+p.map(cells.prj,C)+p.map(vault.prj,V)
    N+=C+V
    im,meta=pack(F,512);print('props',im.shape,write('props',im,dict(f={n:m for n,m in zip(N,meta)},fl={n:f['fl'] for n,f in zip(N,F) if f['fl']}))//1024)
