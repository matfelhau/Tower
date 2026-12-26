"""Heltene med våpenet vekk, til The Hearth: stå, gå og trekke. Bygger på warrior() og wizard() uten å endre dem.
draw går fra 0 (våpenet er vekk) til 1 (klar til kamp). Baklengs gir bevegelsen når våpenet settes bort."""
import inspect,cast,chars
from cast import *
def variant(f,name,swaps):
    s=inspect.getsource(f).replace(f'def {f.__name__}(',f'def {name}(').replace('breath=0','breath=0,draw=0.',1)
    for a,b in swaps:
        assert s.count(a)==1,a;s=s.replace(a,b)
    return s
key=lambda d,ts,ps:np.array([np.interp(d,ts,c) for c in np.transpose(np.array(ps,float))])
def mix(a,b,k):k=float(np.clip(k,0,1));k=k*k*(3-2*k);v=np.array(a,float)*(1-k)+np.array(b,float)*k;return v
def nrm(v):return v/np.linalg.norm(v)
# Krigeren: sverdet i slire ved venstre hofte og skjoldet på ryggen
exec(variant(chars.warrior,'warrior_rest',[
 ("hR=up(-.34,.93+.03*s*walk,.17-s*.17*walk);dr=np.array([-.22,.93,.22]);nr=(1,0,.4)",
  """hs=up(.235,.93,.13);ds=nrm(np.array([.16,-.80,-.58+.10*s*walk]));out=draw>.3;hR=key(draw,[0,.28,.42,.62,.8,1],[up(-.335,.80+.02*abs(s)*walk,.05-s*.27*walk),hs+[-.02,.0,.04],up(.10,1.20,.40),up(-.20,1.52,.36),up(-.38,1.18,.30),up(-.34,.93+.03*s*walk,.17-s*.17*walk)]);dr=nrm(key(draw,[0,.3,.45,.62,.8,1],[ds,ds,[.55,-.55,-.1],[.55,.75,.35],[-.3,.95,.35],[-.22,.93,.22]]));nr=(1,0,.4)"""),
 ("hL=up(.31,1.0,.22+s*.13*walk)","hL=key(draw,[0,.3,.55,.8,1],[up(.345,.82+.02*abs(s)*walk,.07+s*.24*walk),up(.33,.92,.10),up(.30,1.16,-.16),up(.40,1.10,.10),up(.31,1.0,.22+s*.13*walk)])"),
 ("(sd*.8,-.5,-.6)","mix((sd*.35,-.2,-1),(sd*.8,-.5,-.6),draw*2)"),
 ("P+=blade(hR,dr,nr)","""if out:P+=blade(hR,dr,nr)
    else:P+=blade(hs,ds,(1,0,0))[1:]
    hs=up(.235,.93,.13);ds=nrm(np.array([.16,-.80,-.58+.10*s*walk]))
    P+=[(cap(hs+ds*.13,hs+ds*.98,.040,.026),'leather',dict(g=95,sp=.3,tex=lambda p,n:np.where((((p-hs)@ds)*7)%1<.10,-.25,.02))),(cap(hs+ds*.13,hs+ds*.20,.046),'gold',dict(g=96,sp=.8)),(cap(hs+ds*.92,hs+ds*1.0,.034,.016),'gold',dict(g=96,sp=.8))]"""),
 ("sc=hL+T@np.array([.07,-.02,.06]);M=T@ry(1.0)","k=float(np.clip((draw-.5)/.4,0,1));sc=mix(up(0,1.10,-.30-.10*walk),hL+T@np.array([.07,-.02,.06]),k)+np.array([.20*np.sin(np.pi*k),0,0]);M=T@ry(np.pi*(1-k)+k)@rz(.18*(1-k))"),
]))
# Trollmannen: staven er en gåstav som settes ned i takt med skrittene, og krystallen gløder svakt til den løftes
exec(variant(cast.wizard,'wizard_rest',[
 ("hR=up(-.31,1.0+.02*s*walk,.17)*(1-a)","hR=key(draw,[0,.4,.7,1],[up(-.33,.99+.045*max(0,np.cos(t))*walk,.20+.10*s*walk),up(-.30,1.30,.30),up(-.28,1.24,.34),up(-.31,1.0+.02*s*walk,.17)])*(1-a)"),
 ("dr=np.array([-.04,1,.05])*(1-a)","dr=key(draw,[0,.4,.7,1],[[-.05,1,.04-.16*s*walk],[-.10,1,-.22],[.05,1,.30],[-.04,1,.05]])*(1-a)"),
 ("dict(em=.62+.3*a,g=53)","dict(em=float(np.interp(draw,[0,.3,.6,1],[.16,.3,.95,.62])),g=53)"),
 ("hL=up(.27,.93,.13+s*.06*walk)*(1-a)","hL=key(draw,[0,.5,1],[up(.30,.84,.09-s*.16*walk),up(.36,1.12,.26),up(.27,.93,.13+s*.06*walk)])*(1-a)"),
]))
DRAW=6
def rest(f,a,i):
    """a: rest (6 bilder), stroll (12), draw (6) eller drawgo (6, trekker mens helten går)."""
    from export import body
    if a=='rest':return body(f(i*np.pi/3,0,None,np.sin(i*np.pi/3)),0,.012*np.sin(i*np.pi/3))
    if a=='stroll':t=np.pi*i/6;return body(f(t,.95),.05,.035*abs(np.cos(t))-.01,.10*np.sin(t),.99)
    d=(i+.5)/DRAW
    if a=='drawgo':t=np.pi*i/3;return body(f(t,1.05,None,0,draw=d),.07,.035*abs(np.cos(t))-.01,.10*np.sin(t),.99)
    return body(f(0,0,None,0,draw=d),[.02,.05,.0,-.05,-.02,0][i],0,[.06,.16,.0,-.12,-.06,0][i],[.99,.975,1,1.01,.99,.99][i])
