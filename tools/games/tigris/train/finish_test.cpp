// Finish check against a slow brute force with none of its shortcuts, then every proven win is played out against shuffled hidden tiles.
// finish_test weights.bin seconds seed
#include "../search.hpp"
#include <chrono>
#include <fstream>
#include <iterator>
#include <cstdlib>
static double now(){return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();}
static long bn,big;
// independent version: explicit opponent hands (every multiset), every move, every draw, no move ordering or skipping
static bool brute(const State&s,int p,int turn){int o=1-p;if(s.ph==OVER)return s.result(p)>.75;if(s.turns!=turn)return false;bn++;int q=s.toMove();std::vector<Move> v;
 int k[4];for(int c=0;c<4;c++)k[c]=s.hand[o][c]+s.disc[o][c]+s.bag[c];int nh=s.hc(o);
 if(q!=p){ if(s.ph==DEF){int c=s.isWar?s.ccol:R;bool seen[7]={};
   for(int a=0;a<=nh;a++)for(int b=0;a+b<=nh;b++)for(int d=0;a+b+d<=nh;d++){int h[4]={a,b,d,nh-a-b-d};bool ok=true;for(int i=0;i<4;i++)ok&=h[i]<=k[i];if(!ok)continue;for(int x=0;x<=h[c];x++)if(!seen[x]){seen[x]=true;State y=s;int nd=0;for(int i=0;i<4;i++){nd+=s.disc[o][i];y.hand[o][i]=h[i];y.disc[o][i]=0;y.bag[i]=k[i]-h[i];}for(int i=0;i<4;i++)while(nd&&y.bag[i]){y.bag[i]--;y.disc[o][i]++;nd--;}
     y.apply({COMMIT,(u8)x});if(!brute(y,p,turn))return false;}}return true;}
  s.moves(v);for(auto&m:v){State y=s;y.apply(m);if(!brute(y,p,turn))return false;}return true;}
 s.moves(v);for(auto&m:v){State y=s;y.apply(m);if(m.t==SWAP&&s.left==2&&y.ph!=OVER){int n=m.a+m.b+m.c+m.d;u8 e[4]={m.a,m.b,m.c,m.d};bool all=true;
   for(int a=0;all&&a<=n;a++)for(int b=0;all&&a+b<=n;b++)for(int d=0;all&&a+b+d<=n;d++){int g[4]={a,b,d,n-a-b-d};bool ok=true;for(int i=0;i<4;i++)ok&=g[i]<=k[i];if(!ok)continue;State z=y;int l[4];for(int i=0;i<4;i++){z.hand[p][i]=s.hand[p][i]-e[i]+g[i];l[i]=k[i]-g[i];z.hand[o][i]=z.disc[o][i]=0;}int r=nh,nd=s.disc[o][0]+s.disc[o][1]+s.disc[o][2]+s.disc[o][3];
     for(int i=3;i>=0;i--)while(r&&l[i]){l[i]--;z.hand[o][i]++;r--;}for(int i=3;i>=0;i--)while(nd&&l[i]){l[i]--;z.disc[o][i]++;nd--;}for(int i=0;i<4;i++)z.bag[i]=l[i];all=brute(z,p,turn);}
   if(all)return true;}else if(brute(y,p,turn))return true;}
 return false;}
int main(int ac,char**av){setlinebuf(stdout);std::ifstream i(av[1],std::ios::binary);std::vector<uint8_t> d((std::istreambuf_iterator<char>(i)),{});Player P;if(!P.load(d.data(),d.size()))return 1;double lim=atof(av[2]);u64 sd=atoll(av[3]);Rng r(sd);P.search=false;
 long n[3]={},w[3]={},bad=0,plays=0,lost=0,all=0,poss=0,kinds[3]={},proof2=0;double tf=0,tb=0,tq=0,mx=0;double t0=now();
 for(int g=0;now()-t0<lim;g++){State s;s.init(sd*100000+g);while(s.ph!=OVER&&now()-t0<lim){int p=s.toMove();
   if(s.cur==p){all++;double a=now();Move m;bool f=Finish::get(s,m);double e=now()-a;if(e>.02)big++;mx=std::max(mx,e);if(e>.3)printf("slow fast %.2f s left %d ph %d tr %d bag %d -> %d\n",e,s.left,s.ph,s.tr.count(),s.nbag(),f);if(!Finish::possible(s))tq+=e;else{poss++;tf+=e;}
    bool gate=Finish::possible(s);int cls=s.ph!=ACTION?2:s.left==2?1:0;bool chk=f||(gate?(cls==1?r.below(12)==0:true):r.below(cls==1?400:20)==0);
    if(chk&&(cls!=1||!f||r.below(12)==0)){a=now();bn=0;State t=s;t.determinize(p,r);bool b=brute(t,p,t.turns);tb+=now()-a;if(now()-a>5)printf("slow brute %.1f s, %ld nodes: left %d ph %d tr %d bag %d -> %d\n",now()-a,bn,s.left,s.ph,s.tr.count(),s.nbag(),b);n[cls]++;w[cls]+=b;if(b!=f){bad++;printf("DIFFER seed %d turn %d left %d ph %d: fast %d brute %d tr %d bag %d\n",g,s.turns,s.left,s.ph,f,b,s.tr.count(),s.nbag());}}
    if(f){kinds[cls]++;for(int z=0;z<40;z++){State t=s;t.determinize(p,r);int T=t.turns;bool ok=true;while(t.ph!=OVER&&ok){if(t.turns!=T){ok=false;break;}Move q;if(t.toMove()==p){auto L=P.think(t,0,z);ok=L[0].win>.99;q=L[0].m;}else{std::vector<Move> v;t.moves(v);q=v[z&1?v.size()-1:r.below(v.size())];}t.apply(q);}plays++;if(!ok||t.result(p)<.75)lost++;}}}
   if(r.below(12)==0){std::vector<Move> v;s.moves(v,false);s.apply(v[r.below(v.size())]);}else s.apply(P.pol->pick(s));}}
 printf("checked against brute force: last action %ld (%ld wins), two actions %ld (%ld wins), inside a conflict or choice %ld (%ld wins); disagreements %ld\n",n[0],w[0],n[1],w[1],n[2],w[2],bad);
 printf("proven wins met %ld/%ld/%ld; played out %ld times against shuffled tiles, not won this turn %ld\n",kinds[0],kinds[1],kinds[2],plays,lost);
 printf("cost: %ld decisions, %.2f us when a finish is impossible, %.0f us when possible (%ld, max %.1f ms, over 20 ms %ld); brute force %.1f ms each\n",all,1e6*tq/(all-poss),1e6*tf/poss,poss,1e3*mx,big,1e3*tb/(n[0]+n[1]+n[2]));return bad||lost;}
