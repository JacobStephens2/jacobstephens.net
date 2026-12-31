#include "common.hpp"
using namespace std;
// each seed is played twice with the seats exchanged; the standard error is taken over pairs. Resumable.
int run_match(){string tag=getenv("TAG")?getenv("TAG"):"x";int b=envi("MATCH_BUDGET",600);const char*nm[3]={"greedy","SearchBot 80","SearchBot 600"};int pr[3]={envi("PAIRS_GREEDY",50),envi("PAIRS_80",50),envi("PAIRS_600",50)};double lim=envi("MATCH_SECONDS",1100);
 printf("STRENGTH: program at budget %d, paired seats\n",b);
 for(int e=0;e<3;e++){if(pr[e]<=0)continue;double t0=now();string f=SEALED+"/results/match_"+tag+"_b"+to_string(b)+"_e"+to_string(e)+".txt";map<int,array<double,6>> R;{ifstream i(f);int k;array<double,6> a;while(i>>k){for(auto&x:a)i>>x;R[k]=a;}}
  ofstream o(f,ios::app);for(int k=0;k<pr[e]&&now()-t0<lim;k++){if(R.count(k))continue;array<double,6> a{};for(int sw=0;sw<2;sw++){State s;s.init(0x7E57ull*1000003+u64(e)*1000000+k);fx::GreedyBot gb(k*4+sw+71,fx::HAND());auto sb=fxsearch(k*4+sw+90001,e==2?600:80);u64 q=k*8+sw+1;int gd=0;Rng r(q*2654435761u);
    while(s.ph!=OVER&&gd++<3000){bool me=s.toMove()==sw;double t=now();Move m=me?prog_think(s,b,r.next())[0].m:e==0?gb.pick(s):sb.pick(s);t=now()-t;a[me?2:4]+=t;a[me?3:5]++;s.apply(m);}a[sw]=s.ph==OVER?s.result(sw):0;}
   R[k]=a;o<<k;for(double x:a)o<<' '<<x;o<<endl;}
  int n=0,w=0,d=0,l=0;double m=0,sq=0,tm=0,cm=0,to=0,co=0;for(auto&[k,a]:R){if(k>=pr[e])continue;n++;double p=(a[0]+a[1])/2;m+=p;sq+=p*p;for(int j=0;j<2;j++)(a[j]>.75?w:a[j]<.25?l:d)++;tm+=a[2];cm+=a[3];to+=a[4];co+=a[5];}
  if(!n)continue;m/=n;printf("  v %-13s: %d-%d-%d (won-drawn-lost) in %d games = %.3f (se %.3f); ms per decision %.1f v %.1f\n",nm[e],w,d,l,2*n,m,n>1?sqrt(max(0.0,sq/n-m*m)/(n-1)):NAN,1000*tm/max(1.0,cm),1000*to/max(1.0,co));}
 return 0;}
