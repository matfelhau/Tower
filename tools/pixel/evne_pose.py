"""Stillinger for to evner. nova: Wizard hamrer staven i gulvet (Winter Grave). regn: Hunter skyter rett opp (Rain of Arrows).
Begge er i åtte retninger. Slaget og slippet kommer på bilde 4 (NOVA_HIT) og 5 (REGN_SLIPP)."""
import cast,ranger as rg,hunter_pose as hp
from cast import *
from rest import variant,key,nrm
NOVA,NOVA_HIT,REGN,REGN_SLIPP=8,4,10,5
A=hp.A
# Wizard: løfter staven loddrett med høyre hånd, og setter den i gulvet så venstre arm slår ut
exec(variant(cast.wizard,'wizard_nova',[
 ("hR=up(-.31,1.0+.02*s*walk,.17)*(1-a)+up(-.10,1.30,.44)*a","hR=key(draw,NT,[up(-.31,1.0,.17),up(-.22,1.24,.30),up(-.14,1.52,.30),up(-.13,1.60,.28),up(-.15,.98,.42),up(-.15,.94,.42),up(-.16,.98,.40),up(-.26,1.0,.26)])"),
 ("hL=up(.27,.93,.13+s*.06*walk)*(1-a)+up(.30,1.38,.30)*a","hL=key(draw,NT,[up(.27,.95,.14),up(.18,1.16,.32),up(.02,1.36,.32),up(.0,1.42,.30),up(.50,1.20,.16),up(.54,1.26,.10),up(.48,1.16,.14),up(.32,.98,.16)])"),
 ("dr=np.array([-.04,1,.05])*(1-a)+np.array([.02,.42,.95])*a","dr=key(draw,NT,[[-.04,1,.05],[-.02,1,.0],[.0,1,-.04],[.0,1,-.05],[.0,1,.04],[.0,1,.04],[.0,1,.05],[-.03,1,.05]])"),
 ("(.92-.45*a)","(float(np.interp(draw,NT,[.92,.92,.92,.92,.86,.84,.86,.92])))"),
 ("dict(em=.62+.3*a,g=53)","dict(em=float(np.interp(draw,NT,[.62,.75,.9,1,1,1,.85,.65])),g=53)"),
]).replace("def wizard_nova(","NT=list(range(8))\ndef wizard_nova(",1))
def nova(i):
    from export import body
    return body(wizard_nova(0,0,None,0,draw=i),[-.03,-.08,-.12,-.13,.17,.20,.14,.05][i],0,0,[1,1,1.01,1.02,.90,.88,.92,.98][i])
def regn_pose(i):
    if i==0:return hp.atk(1)
    if i>=8:return hp.atk(i+2)
    k=lambda *v:float(v[i-1])
    #        nokk hever halvt fullt slipp etter senker
    yaw=k(-.95,-.92,-.90,-.90,-.88,-.86,-.80);pitch=k(-.02,-.14,-.24,-.30,-.26,-.18,-.06);P=A(-.02,k(.86,.85,.84,.83,.86,.87,.87),k(-.02,-.05,-.08,-.10,-.06,-.04,-.02))
    aim=A(k(.05,.03,.02,.02,.02,.06,.12),k(.10,.62,1.45,1.9,1.9,1.5,.5),1);ai=hp.unit(aim);C=P+hp.ry(yaw)@hp.rx(pitch)@A(0,.47,0)
    g=C+A(.05,.10,.05)+ai*k(.50,.53,.55,.55,.55,.54,.48)+A(0,.04,0);pull=k(.05,.10,.55,1,0,0,0);S=g+A(0,.03,0)-ai*k(.22,.26,.42,.62,0,0,0)
    R=S if i<5 else [C+A(-.30,.02,-.26),C+A(-.36,.10,-.24),C+A(-.34,-.06,-.12)][i-5]
    up=A(k(-.30,-.25,-.2,-.2,-.25,-.25,-.3),.9,-ai[1]*1.2);arrow='string' if i<5 else None
    return hp.build(P,yaw,pitch,0,yaw*.7,(k(-.05,-.04,-.03,-.02,-.02,-.02,-.03),k(-.05,-.25,-.48,-.58,-.58,-.45,-.2),0),((-.17,.05,-.25,0,-.95),(.11,.05,.27,0,-.2)),g,R,elL=(.75,-.5,.1),elR=(-.8,k(.2,.0,-.2,-.35,-.4,-.3,-.3),-.8),aim=aim,up=up,pull=pull,draw=i<5,arrow=arrow,snap=k(0,0,0,0,1,.3,0),knee=((-.35,0,1),(-.1,0,1)))
def regn(i):return rg.dress(regn_pose(i),rg.NIGHTWOOD)
