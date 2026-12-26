"""Wizard uten kamp: staven er en gåstav som settes ned i takt med skrittene, og krystallen gløder svakt. Bygger på wizard() i cast.py uten å endre den."""
import inspect,cast;from cast import *
S=inspect.getsource(cast.wizard).replace('def wizard(','def hvile_wizard(')
def sub(a,b):
    global S
    assert a in S,a;S=S.replace(a,b)
sub("hR=up(-.31,1.0+.02*s*walk,.17)*(1-a)","hR=up(-.33,.99+.045*max(0,np.cos(t))*walk,.20+.10*s*walk)*(1-a)")
sub("dr=np.array([-.04,1,.05])*(1-a)","dr=np.array([-.05,1,.04-.16*s*walk])*(1-a)");sub("dict(em=.62+.3*a,g=53)","dict(em=.16,g=53)")
sub("hL=up(.27,.93,.13+s*.06*walk)*(1-a)","hL=up(.30,.84,.09-s*.16*walk)*(1-a)")
exec(S)
