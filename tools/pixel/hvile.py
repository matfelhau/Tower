"""Heltene med våpenet hylstret, for The Hearth. Bygger på figurene i chars.py uten å endre dem. Lager assets/h_*.js med idle og walk."""
import inspect,chars;from chars import *
# Krigeren: sverdet i slire ved hofta og skjoldet på ryggen
S=inspect.getsource(chars.warrior).replace('def warrior(','def hvile_warrior(')
def sub(a,b):
    global S
    assert a in S,a;S=S.replace(a,b)
sub("hR=up(-.34,.93+.03*s*walk,.17-s*.17*walk)","hR=up(-.335,.80+.02*abs(s)*walk,.05-s*.27*walk)");sub("hL=up(.31,1.0,.22+s*.13*walk)","hL=up(.345,.82+.02*abs(s)*walk,.07+s*.24*walk)");sub("(sd*.8,-.5,-.6)","(sd*.35,-.2,-1)")
sub("P+=blade(hR,dr,nr)","""
    hs=up(.235,.93,.13);ds=np.array([.16,-.80,-.58+.10*s*walk]);ds/=np.linalg.norm(ds);P+=blade(hs,ds,(1,0,0))[1:]
    P+=[(cap(hs+ds*.13,hs+ds*.98,.040,.026),'leather',dict(g=95,sp=.3,tex=lambda p,n:np.where((((p-hs)@ds)*7)%1<.10,-.25,.02))),(cap(hs+ds*.13,hs+ds*.20,.046),'gold',dict(g=96,sp=.8)),(cap(hs+ds*.92,hs+ds*1.0,.034,.016),'gold',dict(g=96,sp=.8))]""")
sub("sc=hL+T@np.array([.07,-.02,.06]);M=T@ry(1.0)","sc=up(0,1.10,-.30-.10*walk);M=T@ry(np.pi)@rz(.18)")
exec(S)
def job(a):
    from export import raw,hero,ranger
    nm,an,d,i=a;return raw(ranger(dict(idle='rest',walk='stroll')[an],i) if nm=='hunter' else hero(REST[nm],an,i),d*np.pi/4,1.,170,170,85,125,rad=1.75,hgt=2.75)
from hvile_w import hvile_wizard
REST={'warrior':hvile_warrior,'wizard':hvile_wizard,'hunter':None} # buen på ryggen, fra hunter_pose.py
if __name__=='__main__':
    from multiprocessing import Pool
    from export import pack,write
    N=dict(idle=6,walk=12)
    with Pool(4) as p:
        for nm in REST:
            im,meta=pack(p.map(job,[(nm,an,d,i) for an,n in N.items() for d in range(8) for i in range(n)],chunksize=6))
            print(nm,im.shape,write('h_'+nm,im,dict(a=dict(idle=[0,6,8],walk=[48,12,8]),f=meta))//1024,'kB')
