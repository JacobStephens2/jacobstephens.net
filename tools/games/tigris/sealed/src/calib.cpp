#include "common.hpp"
using namespace std;
// one position per game, from self-play of the fixed search player with secret seeds
int gen_calib(){int want=envi("COUNT",420);ofstream o(SEALED+"/data/calib.txt");Rng r(0x5EA1ED0C41Bull);int n=0;for(int g=0;n<want;g++){State s;s.init(r.next());int N=g%4==0?200:80;auto a=fxsearch(r.next(),N);vector<State> c;int gd=0;while(s.ph!=OVER&&gd++<3000){if(s.ph==ACTION&&s.turns>=2)c.push_back(s);s.apply(a.pick(s));}
  if(c.empty())continue;o<<pack(c[r.below(c.size())])<<"\n";o.flush();n++;}printf("calibration positions: %d\n",n);return 0;}
// results file: index stated wins games ; appended, so a stopped run goes on where it left off
int run_calib(){string tag=getenv("TAG")?getenv("TAG"):"x";int pos=envi("CAL_POS",400),games=envi("CAL_GAMES",40),st=envi("STATE_BUDGET",600),pb=envi("PLAY_BUDGET",20);double lim=envi("CAL_SECONDS",1100),t0=now();
 auto L=lines(SEALED+"/data/calib.txt");pos=min<int>(pos,L.size());string f=SEALED+"/results/calib_"+tag+"_s"+to_string(st)+"_p"+to_string(pb)+"_g"+to_string(games)+".txt";map<int,array<double,2>> R;{ifstream i(f);int k,g;double a,b;while(i>>k>>a>>b>>g)R[k]={a,b/g};}
 ofstream o(f,ios::app);for(int k=0;k<pos&&now()-t0<lim;k++){if(R.count(k))continue;State s=unpack(L[k]);int p=s.toMove();double q=prog_think(s,st,k*7919+17)[0].win,w=0;
  for(int g=0;g<games;g++){Rng r(u64(k)*1000003+g*31+5);State t=reshuffle(s,p,r);int gd=0;while(t.ph!=OVER&&gd++<3000)t.apply(prog_think(t,pb,r.next())[0].m);w+=t.ph==OVER?t.result(p):0.5;}
  o<<k<<' '<<q<<' '<<w<<' '<<games<<endl;R[k]={q,w/games};}
 int n=0,bn[10]={};double sg=0,sa=0,bs[10]={},bw[10]={},b2[10]={},sq=0,noise=0,g2=0;for(auto&[k,a]:R){if(k>=pos)continue;int b=min(9,(int)(a[0]*10));double d=a[0]-a[1];n++;bn[b]++;bs[b]+=a[0];bw[b]+=a[1];b2[b]+=d*d;sg+=d;sa+=fabs(d);sq+=d*d;noise+=a[1]*(1-a[1])/(games-1.0);g2+=d*d;}
 printf("WIN CHANCES: %d of %d positions done, %d games each (stated at budget %d, played at budget %d)\n",n,pos,games,st,pb);if(!n)return 0;
 double ece=0;for(int b=0;b<10;b++)if(bn[b]){double d=(bs[b]-bw[b])/bn[b],v=b2[b]/bn[b]-d*d;ece+=fabs(d)*bn[b]/n;printf("  stated %2d-%3d%%: n=%3d stated %.3f won %.3f gap %+.3f (se %.3f)\n",b*10,b*10+10,bn[b],bs[b]/bn[b],bw[b]/bn[b],d,bn[b]>1?sqrt(max(0.0,v)/(bn[b]-1)):NAN);}
 double m=sg/n;printf("  overall: mean gap (stated-won) %+.3f (se %.3f); average size of bin gap %.3f; typical error per position %.3f (sampling noise removed)\n",m,sqrt(max(0.0,g2/n-m*m)/n),ece,sqrt(max(0.0,(sq-noise)/n)));return 0;}
