import sys,numpy as np
d=np.concatenate([np.loadtxt(f,delimiter=',') for f in sys.argv[1:]]) if len(sys.argv)>2 else np.loadtxt(sys.argv[1],delimiter=',')
g,p,net,opp,th,y=d[:,0],d[:,1],d[:,2],d[:,3],d[:,4],d[:,5]
def show(n,v,y,g):
    print(n);
    for i in range(10):
        m=(v>=i/10)&((v<(i+1)/10)|(i==9))
        if m.sum()==0: continue
        # standard error clustered by game
        r=(y-v)[m];gg=g[m];u,ix=np.unique(gg,return_inverse=True);s=np.bincount(ix,r);se=np.sqrt((s**2).sum())/m.sum()
        print(f"  {i/10:.1f}-{i/10+.1:.1f} n={m.sum():6d} said {100*v[m].mean():5.1f} won {100*y[m].mean():5.1f} diff {100*r.mean():+5.1f} (se {100*se:.1f})")
show("net, side to move",net,y,g);show("net, other side",opp,1-y,g);k=th>=0;show("think",th[k],y[k],g[k])
def ll(v,y): v=np.clip(v,.002,.998);return -(y*np.log(v)+(1-y)*np.log(1-v)).mean()
print("logloss net %.4f think %.4f"%(ll(net[k],y[k]),ll(th[k],y[k])))
