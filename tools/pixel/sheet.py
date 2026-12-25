from chars import *
def one(P,yaw):
    b=Buf(84,80,42,68);px._id[0]=20000;draw(b,P,yaw=yaw);return shade(b,[((1.8,2.8,1.6),.72,8)],amb=.16,bg='#241d2b')
t=np.linspace(0,2*np.pi,7)[:-1]
R=[[one(warrior(0,0),y) for y in(.25,.785,1.57,2.6,3.93,5.6)],[one(warrior(q,1),.45) for q in t],[one(warrior(0,0,q),.35) for q in(.12,.28,.42,.55,.7,.9)],[one(skeleton(q,1),.45) for q in t[:3]]+[one(skeleton(0,0,a),.9) for a in(0,.6,1)]]
save(np.concatenate([np.concatenate(r,1) for r in R]),'sheet.png',4)
