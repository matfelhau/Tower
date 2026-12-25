import sys
from chars import *
rng=np.random.default_rng(7)
W,H,OX,OY=480,270,250,98; T=24; NX,NZ=8,7; WH=82
def blob(h,w,c):   # klyngete støy, ikke enkeltprikker
    a=rng.random((h//c+2,w//c+2));a=np.kron(a,np.ones((c,c)))[:h,:w];return a
def crack(t,x,y,a,n,d=-.42):
    h,w=t.shape
    for i in range(n):
        a+=rng.normal(0,.45);x+=np.cos(a);y+=np.sin(a);X,Y=int(x),int(y)
        if not(0<=X<w and 0<=Y<h):return
        t[Y,X]+=d
        if Y+1<h:t[Y+1,X]+=.12
        if rng.random()<.06 and n>10:crack(t,x,y,a+rng.choice([-1,1]),n//2)
def floor_map():
    h,w=NZ*T,NX*T;t=np.zeros((h,w));m=np.full((h,w),MI['floor'])
    done=np.zeros((NZ,NX),bool)
    for j in range(NZ):
        for i in range(NX):
            if done[j,i]:continue
            r=rng.random();a,b=1,1
            if r<.22 and i+1<NX and not done[j,i+1]:a=2
            elif r<.4 and j+1<NZ:b=2
            done[j:j+b,i:i+a]=True;x0,y0,x1,y1=i*T,j*T,(i+a)*T,(j+b)*T
            cuts=[(x0,y0,x1,y1)]
            if a==b==1 and rng.random()<.55:
                k=int(rng.integers(8,17));cuts=[(x0,y0,x0+k,y1),(x0+k,y0,x1,y1)] if rng.random()<.5 else [(x0,y0,x1,y0+k),(x0,y0+k,x1,y1)]
                if rng.random()<.4:q=cuts.pop();k=int(rng.integers(8,16));cuts+=[(q[0],q[1],q[2],q[1]+k),(q[0],q[1]+k,q[2],q[3])] if q[3]-q[1]>18 else [q]
            for (p,q,r2,s2) in cuts:
                t[q:s2,p:r2]+=rng.normal(0,.055);t[q:s2,p]=-.6;t[q,p:r2]=-.6;t[q+1:s2-1,p+1]+=.13;t[q+1,p+1:r2-1]+=.13;t[s2-1,p+1:r2]-=.14;t[q+1:s2,r2-1]-=.14
                for cx,cy in((p+1,q+1),(r2-1,q+1),(p+1,s2-1),(r2-1,s2-1)):
                    if rng.random()<.5:t[cy-(cy>q+2):cy+1,cx-(cx>p+2):cx+1]-=.3
    t+=(blob(h,w,3)>.86)*-.09+(blob(h,w,2)>.92)*.09+(blob(h,w,5)>.8)*-.06
    for _ in range(16):crack(t,rng.random()*w,rng.random()*h,rng.random()*6.28,int(rng.integers(8,34)))
    yy,xx=np.mgrid[0:h,0:w]
    def stain(cx,cy,r,mat,dens=.5):
        d=np.hypot(xx-cx,yy-cy)/r+blob(h,w,3)*.45;k=d<1;m[k&(t>-.45)]=MI[mat];k2=(d<1.25)&(blob(h,w,2)>.72);m[k2]=MI[mat];t[k]*=.55
    stain(112,112,17,'blood');stain(136,122,7,'blood')
    for _ in range(26):   # mose i fugene
        cx,cy=rng.random()*w,rng.random()*h;k=(np.hypot(xx-cx,yy-cy)<rng.uniform(4,11))&((t<-.4)|(blob(h,w,2)>.8));m[k]=MI['moss'];t[k]=np.where(t[k]<-.4,-.12,.1)
    return t,m
def wall_map(L,niches,door=None):
    w=L*T;t=np.zeros((WH,w));m=np.full((WH,w),MI['stone']);y=0;c=0
    top=np.full(w,WH)
    while y<WH:
        hh=13 if y==0 else int(rng.choice([8,9,10]));x=-int(rng.integers(0,14))
        while x<w:
            bw=int(rng.integers(20,30)) if y==0 else int(rng.integers(13,23));a,b=max(0,x),min(w,x+bw);y1=min(WH,y+hh)
            if b>a:
                t[y:y1,a:b]+=rng.normal(.0,.075)+(.05 if y==0 else 0);t[y1-1,a:b]+=.17;t[y:y1,a]+=.08
                t[y,a:b]=-.45;t[y:y1,b-1]=-.45
                if rng.random()<.16:k=int(rng.integers(3,6));t[y+1:y+1+k,a+1:a+1+k]-=.22
                if y>WH-26 and rng.random()<(y-(WH-26))/20:top[a:b]=np.minimum(top[a:b],y)
                if rng.random()<.07:t[y+1:y1-1,a+1:b-1]-=.2
            x+=bw
        y+=hh;c+=1
    t+=(blob(WH,w,3)>.87)*-.1+(blob(WH,w,2)>.93)*.08
    for _ in range(9):crack(t,rng.random()*w,rng.random()*WH,rng.random()*6.28,int(rng.integers(8,26)),-.35)
    yy,xx=np.mgrid[0:WH,0:w]
    for _ in range(12):
        cx=rng.random()*w;k=(abs(xx-cx+3*np.sin(yy*.4))<rng.uniform(2,6)*np.clip(1-yy/rng.uniform(10,34),0,1)**.6)&(blob(WH,w,2)>.25);m[k]=MI['moss'];t[k]=t[k]*.5
    for (cx,y0,ww,hh,kind) in niches+([door] if door else []):
        dx=abs(xx+.5-cx);yc=y0+hh-ww/2;ins=np.where(yy<yc,dx<ww/2,np.hypot(dx,yy-yc)<ww/2)&(yy>=y0);ww2=ww+10;ring=np.where(yy<yc,dx<ww2/2,np.hypot(dx,yy-yc)<ww2/2)&(yy>=y0)&~ins
        a=np.arctan2(yy-yc,xx+.5-cx);seg=np.where(yy<yc,(yy%9)==0,((a*ww2/2)%8)<1);t[ring]=.12;t[ring&seg]=-.45;e=np.where(yy<yc,dx>ww2/2-1.2,np.hypot(dx,yy-yc)>ww2/2-1.2);t[ring&e]=-.4;t[ring&~seg&(np.roll(ins,1,0)|np.roll(ins,1,1))]=.3;m[ring]=MI['stone']
        t[ins]=-.5;m[ins]=MI['dark']
        if kind=='d':
            r=np.hypot(dx,(yy-y0-hh*.45)*.62);an=np.arctan2(yy-y0-hh*.45,xx-cx);v=1.05-r/ww*1.35+.17*np.sin(an*3+r*.75);m[ins]=MI['soul'];t[ins]=v[ins];
        if y0>0:sh=(yy>=y0-4)&(yy<y0)&(dx<ww/2+6);t[sh]=.1;t[(yy==y0-1)&(dx<ww/2+6)]=.32;t[(yy==y0-4)&(dx<ww/2+6)]=-.4;m[sh]=MI['stone']
        if kind=='d':top[int(cx-ww2/2-3):int(cx+ww2/2+3)]=WH
    return t,m,top
def banner(t,m,cx,y1,w=22,h=46):
    yy,xx=np.mgrid[0:t.shape[0],0:t.shape[1]];dx=xx-cx;yb=y1-yy;low=h-5*abs(np.sin(xx*.55))-7*(abs(dx)<4)*(1-abs(dx)/4)+4*np.sin(xx*.21);k=(abs(dx)<=w/2)&(yb>=0)&(yb<low);m[k]=MI['red'];t[k]=(.02+.17*np.sin(xx*.62+yb*.05)-.004*yb)[k];b=k&(abs(dx)>=w/2-1.5);m[b]=MI['gold'];t[b]=-.12
    X=abs(dx);Y=yb-19;sk=((np.hypot(X,Y*1.0)<6.6)|((X<4)&(Y>3)&(Y<10)))&~((np.hypot(X-3,Y-.5)<1.9)|((X<1)&(abs(Y-4)<1.2))|((Y>6.5)&(xx%2==0)));sk&=k;m[sk]=MI['bone'];t[sk]=.05
    r=(abs(dx)<=w/2+3)&(yb<0)&(yb>=-3);m[r]=MI['wood'];t[r]=np.where(yb[r]==-3,.3,0.);return t,m
def static():
    B=Buf(W,H,OX,OY);O=B.O;d=D
    def plane(ax,val):s=(val-O[...,ax])/d[ax];return O+s[...,None]*d
    def look(P,iu,iv,mp,mm,n,oid,msk):
        h,w=mp.shape;u=np.clip(iu.astype(int),0,w-1);v=np.clip(iv.astype(int),0,h-1);B.put(msk,P@d,mm[v,u],np.array(n,float),P,mp[v,u],oid,em=np.where(mm[v,u]==MI['soul'],np.clip(mp[v,u],.02,.98),0.))
    ft,fm=floor_map();P=plane(1,0);x,z=P[...,0]*T,P[...,2]*T;edge=(blob(H,W,4)*0)
    ii=(P[...,0]>=0)&(P[...,2]>=0)&(P[...,0]<NX)&(P[...,2]<NZ)
    gone={(NX-1,NZ-1),(NX-1,NZ-2),(NX-2,NZ-1),(NX-1,0)}
    cx,cz=np.floor(P[...,0]).astype(int),np.floor(P[...,2]).astype(int);g=np.zeros(ii.shape,bool)
    for a,b in gone:g|=(cx==a)&(cz==b)
    look(P,x,z,ft,fm,(0,1,0),10,ii&~g)
    # murkanten ned i dypet
    st,sm,_=wall_map(9,[]);k=29.39
    faces=[]
    ex=lambda a,b:0<=a<NX and 0<=b<NZ and (a,b) not in gone
    for a in range(NX):
        for b in range(NZ):
            if not ex(a,b):continue
            if not ex(a+1,b):Q=plane(0,a+1.);y=-Q[...,1]*k;mk=(Q[...,2]>=b)&(Q[...,2]<b+1)&(y>=0)&(y<72);look(Q,Q[...,2]*T,(WH-1-y),st,sm,(1,0,0),20,mk)
            if not ex(a,b+1):Q=plane(2,b+1.);y=-Q[...,1]*k;mk=(Q[...,0]>=a)&(Q[...,0]<a+1)&(y>=0)&(y<72);look(Q,Q[...,0]*T,(WH-1-y),st,sm,(0,0,1),21,mk)
    # bakvegger, med tykkelse
    n1=[(30,26,18,27,'n'),(150,26,18,27,'n')];wt,wm,tp=wall_map(NX,n1,(92,0,34,58,'d'));wt,wm=banner(wt,wm,177,WH-16) if False else(wt,wm)
    Q=plane(2,0.);y=Q[...,1]*k;u=np.clip((Q[...,0]*T).astype(int),0,NX*T-1);look(Q,Q[...,0]*T,y,wt,wm,(0,0,1),30,(Q[...,0]>=0)&(Q[...,0]<NX)&(y>=0)&(y<tp[u]))
    vt,vm,tq=wall_map(NZ,[(120,26,18,27,'n'),(148,26,18,27,'n')]);tq[56:88]=WH;vt,vm=banner(vt,vm,72,WH-10)
    Q=plane(0,0.);y=Q[...,1]*k;u=np.clip((Q[...,2]*T).astype(int),0,NZ*T-1);look(Q,Q[...,2]*T,y,vt,vm,(1,0,0),31,(Q[...,2]>=0)&(Q[...,2]<NZ)&(y>=0)&(y<tq[u]))
    TH=.42
    for hgt in range(WH-30,WH+1):   # murens overside
        Q=plane(1,hgt/k);
        for ax,tt,LN,o in((0,tp,NX,32),(2,tq,NZ,33)):
            c=Q[...,ax];r=Q[...,2-ax];u=np.clip((c*T).astype(int),0,LN*T-1);mk=(c>=-(TH))&(c<LN)&(r<0)&(r>=-TH)&(np.where(c<0,tt[0],tt[u])==hgt)
            tx=np.where((np.abs(r)*T).astype(int)%10==0,-.3,.1)+np.where(u%17==0,-.3,0);B.put(mk,Q@d,MI['stone'],np.array([0,1.,0]),Q,tx,o)
    def side(ax,tt,LN):   # trappetrinn i den knuste toppen
        pass
    px._id[0]=100
    # søyle, sarkofag, lys, bein
    fl=lambda p,n:np.where(np.sin(np.arctan2(p[:,0],p[:,2])*9)>.55,-.24,.05)-np.where((np.sin(p[:,1]*37+p[:,0]*50)*np.sin(p[:,2]*60))>.85,.2,0)
    def pillar(x,z,h):
        draw(B,[(box((0,.10,0),(.42,.10,.42),.02),'stone',dict(g=0)),(tor((0,.25,0),.30,.07),'stone',dict(g=1)),(lambda p:np.maximum(np.maximum(np.hypot(p[:,0],p[:,2])-.29,p[:,1]-h-.10*np.sin(p[:,0]*13)-.08*np.sin(p[:,2]*17)),.2-p[:,1])*.8,'stone',dict(g=2,tex=lambda p,n:fl(p,n)-np.where(abs(p[:,1]-1.0)<.02,.35,0)))],(x,0,z),rad=.8,hgt=h+.4)
    pillar(.95,5.1,2.0);pillar(6.0,.95,1.15)
    skl=[q for q in skeleton() if q[2].get('g') in(40,41)]
    def skullat(x,y,z,yaw,s=1.):
        P=[(xf(f,np.eye(3),(0,-1.42,-.09)),m,dict(o,**({'tex':(lambda tx:(lambda p,n:tx(p+[0,1.42,.09],n)))(o['tex'])} if 'tex' in o else {}))) for f,m,o in skl];draw(B,P,(x,y,z),yaw,rad=.35,hgt=.45,scale=s)
    for cxn,ax in((30,0),(150,0),(120,2),(148,2)):
        for j,(o,yy) in enumerate(((-.16,.92),(.17,.92),(.0,1.13))):
            c=cxn/T+o;skullat(*((c,yy,-.0) if ax==0 else(-.0,yy,c)),yaw=(0 if ax==0 else 1.57)+[-.2,.25,.1][j],s=1.0)
    lid=lambda p,n:np.where((abs(p[:,0])<.05)&(abs(p[:,2])<.62)|(abs(p[:,2]+.28)<.05)&(abs(p[:,0])<.24),.26,0)-np.where((abs(abs(p[:,0])-.36)<.018)|(abs(abs(p[:,2])-.74)<.018),.3,0)-np.where(np.sin(p[:,0]*40+p[:,2]*23)*np.sin(p[:,2]*37)>.88,.2,0)
    sidet=lambda p,n:np.where((abs(p[:,1]-.30)<.17)&((p[:,2]*3.1+.5)%1<.12),-.3,0)+np.where(abs(p[:,1]-.52)<.02,.2,0)-np.where(abs(p[:,1]-.08)<.02,.3,0)+np.where((np.hypot(((p[:,2]*3.1)%1-.5)*.33,p[:,1]-.3)<.07),.28,0)
    draw(B,[(box((0,.28,0),(.44,.28,.86),.02),'stone',dict(g=0,tex=sidet)),(box((0,.05,0),(.52,.06,.94),.02),'stone',dict(g=2)),(box((0,.60,0),(.36,.05,.78)),'dark',dict(g=3)),(box((.17,.655,.07),(.49,.055,.90),.02,ry(.13)),'stone',dict(g=1,tex=lid))],(1.75,0,2.55),0.,rad=1.35,hgt=.9)
    fl0=[]
    def candle(x,y,z,h):
        draw(B,[(cap((0,0,0),(0,h,0),.045,.036),'bone',dict(g=0,tex=lambda p,n:np.where(np.sin(np.arctan2(p[:,0],p[:,2])*5+p[:,1]*20)>.6,-.15,.12)))],(x,y,z),rad=.2,hgt=h+.1);fl0.append((x,y+h+.05,z,.6))
    for a in((1.35,.71,1.92,.16),(1.52,.71,1.83,.09),(.45,0,3.6,.22),(.62,0,3.72,.13),(.38,0,3.8,.1),(3.0,.0,.32,.17),(2.86,0,.45,.09),(4.72,0,.35,.19)):candle(*a)
    def bones(x,z,n,s=.35):
        P=[]
        for i in range(n):
            a=rng.random()*3.14;c=np.array([rng.normal(0,s),.035+.05*(i%3),rng.normal(0,s)]);v=np.array([np.cos(a),rng.normal(0,.15),np.sin(a)])*.15;P+=[(cap(c-v,c+v,.02),'bone',dict(g=i*2)),(ell(c-v,(.036,)*3),'bone',dict(g=i*2)),(ell(c+v,(.036,)*3),'bone',dict(g=i*2))]
        draw(B,P,(x,0,z),rad=1,hgt=.5)
    bones(6.6,4.6,9,.27);skullat(6.75,.0+.02,4.75,.6,1.05);skullat(6.45,.1,4.5,1.2);bones(.9,6.2,7,.25);skullat(1.15,0.02,6.35,.5);bones(4.4,.9,3,.2);bones(2.6,6.4,3,.2);skullat(5.2,.0,5.9,.9)
    tor_=[]
    for (x,z,ax) in((2.35,0,0),(5.25,0,0),(0,4.05,2)):
        o=np.array([0,0,.0]);yaw=0 if ax==0 else 1.5708
        draw(B,[(box((0,1.45,.03),(.06,.12,.03)),'dark',dict(g=0,tex=lambda p,n:.4*np.ones(len(p)))),(cap((0,1.38,.05),(0,1.52,.2),.022),'steel',dict(g=1)),(cap((0,1.45,.2),(0,1.72,.24),.032,.045),'wood',dict(g=2)),(tor((0,1.71,.24),.055,.022),'steel',dict(g=3,sp=.6))],(x,0,z),yaw,rad=.5,hgt=2.0)
        p=np.array([x,1.84,z])+(np.array([0,0,.24]) if ax==0 else np.array([.24,0,0]));tor_.append(p);fl0.append((*p,1.))
    return B,tor_,fl0
def flames(col,B,fl,f):
    F=RAMPS['fire']
    for i,(x,y,z,s) in enumerate(fl):
        sx,sy=B.scr((x,y,z));q0=(x+y+z)*0+np.array([x,y,z])@D
        if B.z[min(B.h-1,int(sy)),min(B.w-1,int(sx))]<q0-.25 and s<1:continue
        hh=13 if s==1 else 5;ww=4.2 if s==1 else 1.6;ph=f*2*np.pi/16
        for yy in range(-2,hh+3):
            for xx in range(-7,8):
                h=yy/hh;sw=(1.3*np.sin(ph*2+i*1.7+yy*.55)+.6*np.sin(ph*4+i+yy*.9))*max(h,0)*(1 if s==1 else .45)
                r=abs(xx-sw)/ww/(max(.03,(1-h))**.75*(1.15 if h>.12 else .75))
                top=1+.13*np.sin(ph*3+i*2.1);q=1-max(r,h/top)
                if q>0:
                    X,Y=int(sx)+xx,int(sy)-yy
                    if 0<=X<B.w and 0<=Y<B.h and (x+y+z)>-9:col[Y,X]=F[min(5,int(1.2+q*(5.6 if s==1 else 6.5)*(1-.45*max(h,0))))]
        if s==1:
            for k in range(3):
                a=((f/16+k/3+i*.21)%1);X=int(sx+3*np.sin(a*9+k*2+i));Y=int(sy-hh-a*22)
                if 0<=Y<B.h:col[Y,X]=F[3 if a<.5 else 1]
def hud(col):
    from PIL import Image,ImageDraw,ImageFont
    im=Image.fromarray(col.astype(np.uint8));dr=ImageDraw.Draw(im);dr.fontmode='1';f=ImageFont.truetype('j.ttf',20);g=ImageFont.truetype('j.ttf',10)
    def tx(x,y,s,c,fo):
        for ps in(0,1):
            X=x
            for ch in s:
                if ps==0:
                    for a,b in((1,0),(-1,0),(0,1),(0,-1),(1,1)):dr.text((X+a,y+b),ch,font=fo,fill='#0b0610')
                else:dr.text((X,y),ch,font=fo,fill=c)
                X+=round(fo.getlength(ch))+1
    tx(12,6,'Beinkrypten','#f6e2b4',f)
    ht=['.##.##.','#######','#######','#######','.#####.','..###..','...#...']
    for i in range(6):
        for y in range(-1,8):
            for x in range(-1,8):
                on=lambda a,b:0<=b<7 and 0<=a<7 and ht[b][a]=='#'
                if on(x,y):c='#ff6a4a' if (x,y) in((1,1),(2,1),(1,2)) else '#c4222e' if x+y<8 else '#7c1226';c=c if i<5 else '#2a1620'
                elif any(on(x+a,y+b) for a,b in((1,0),(-1,0),(0,1),(0,-1))):c='#0b0610'
                else:continue
                im.putpixel((13+i*10+x,29+y),tuple(int(c[k:k+2],16) for k in(1,3,5)))
    tx(12,40,'Sjeler 4/9','#9fe8cf',f)
    return np.asarray(im).astype(float)
def frame(B0,tr,fl,f,N=16,ui=True):
    B=Buf.__new__(Buf);B.__dict__.update({k:(v.copy() if isinstance(v,np.ndarray) else v) for k,v in B0.__dict__.items()});px._id[0]=20000
    ph=f/N*2*np.pi;wp=np.array([3.45,0,3.75]);yw=2.35-2.35+2.62;sp=np.array([4.75,0,3.55]);d=sp-wp;yw=np.arctan2(d[0],d[2])
    # helten sett forfra: hugger mot skjelettet foran seg
    sw=np.clip((f-3)/9,0,1);sw=None if sw in(0,1) else sw
    hitf=f in(7,8);kb=np.interp(f,[6,8,11,15],[0,.28,.22,0]);d/=np.linalg.norm(d)
    draw(B,warrior(ph,0,sw,np.sin(ph)),wp,yw);i0=px._id[0];draw(B,skeleton(ph,0,np.interp(f,[0,4,6,8,12,16],[.7,1,1,.1,.3,.7])),sp+d*kb,yw+np.pi+.25);i1=px._id[0]
    draw(B,skeleton(ph,1,.2),(2.0,0,5.0),1.9);draw(B,skeleton(ph+2,1,.6),(5.0,0,1.45),-.5)
    k=1+.07*np.sin(ph*3);L=[(p,(.85*(1+.06*np.sin(ph*(2+i)+i*2))),5.0) for i,p in enumerate(tr)]+[((92/T,1.0,.7),.75+.05*np.sin(ph),3.6,'c'),((wp+[.6,2.3,1.6]),.42,4.2)]
    # skygger
    sh=np.ones(B.z.shape);fl_=(B.id==10);yy,xx=np.mgrid[0:H,0:W];b=BAY[yy%4,xx%4]
    for c in(wp,sp+d*kb,np.array([2.0,0,5.0]),np.array([5.0,0,1.45])):r=np.hypot(B.p[...,0]-c[0]-.12,B.p[...,2]-c[2]-.12);sh=np.where(fl_&(r+b*.12<.42),.45,sh)
    a=np.minimum(B.p[...,0],B.p[...,2]);sh=np.where(fl_&(a+b*.2<.28),sh*.72,sh)
    dep=np.clip(1+B.p[...,1]/2.2,0,1);dep=np.floor(dep*6+b*.9+.4)/6;sh=np.where((B.id==20)|(B.id==21),np.clip(dep,0,1)*.75,sh)
    col=shade(B,L,amb=.17,dith=.42,shadow=sh,bg='#09060f')
    if hitf:q=(B.id>=i0)&(B.id<i1);col[q]=np.where(col[q].sum(-1,keepdims=True)>90,hexc('#fff6dc'),col[q])
    # huggspor
    if 6<=f<=9:
        an0=yw;P=B.O+((.95-B.O[...,1])/D[1])[...,None]*D;dx,dz=P[...,0]-wp[0],P[...,2]-wp[2];r=np.hypot(dx,dz);a=(np.arctan2(dx,dz)-an0+np.pi)%(2*np.pi)-np.pi;hd=[-.5,.9,1.75,2.0][f-6];tl=[1.2,2.3,1.9,.8][f-6];q=(hd-a)/tl;w=.30*np.clip(1-q,0,1);k=(q>=0)&(q<1)&(r<1.42)&(r>1.42-w);c=np.select([(r>1.36)|(q<.18),r>1.28],[hexc('#fffbe0')[:,None,None],hexc('#ffd36a')[:,None,None]],hexc('#e0702c')[:,None,None]);c=np.moveaxis(c,0,-1);col[k]=c[k]
    if 7<=f<=11:
        r2=np.random.default_rng(3);a=(f-6)
        for i in range(16):
            v=r2.normal(0,1,3)*[.32,.3,.32]+[d[0]*.25,.5,d[2]*.25];p=sp+[0,1.1,0]+v*a*.32-[0,.045*a*a,0];x,y=B.scr(p);x,y=int(x),int(y)
            if 0<=x<W-1 and 0<=y<H:col[y,x:x+1+(i%3==0)]=hexc(['#fff6dc','#cdb388','#ffb63a'][i%3])
    flames(col,B,fl,f)
    return hud(col) if ui else col
if __name__=='__main__':
    B,tr,fl=static()
    fs=[int(a) for a in sys.argv[1:]] or range(16)
    from multiprocessing import Pool
    with Pool(4) as p:r=p.starmap(frame,[(B,tr,fl,f) for f in fs])
    np.save('fr.npy',np.array(r).astype(np.uint8))
    for f,c in zip(fs,r):save(c,f'r{f}.png',4)
