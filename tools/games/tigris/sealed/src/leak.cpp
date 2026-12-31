#include "common.hpp"
using namespace std;
int gen_leak(){int want=envi("COUNT",330);ofstream o(SEALED+"/data/leak.txt");Rng r(0x1EA4BADC0DEull);int n=0,conf=0,conflictWant=want/3;vector<Move> v;
 for(int g=0;n<want;g++){State s;s.init(r.next());fx::GreedyBot a(r.next(),fxw(),0.12);int gd=0,took=0;while(s.ph!=OVER&&gd++<3000){s.moves(v);if(v.size()>1&&s.turns>=1){bool c=s.ph==ATT||s.ph==DEF;
    // skip positions where nothing is hidden, or where only one hand is possible
    if(took<4&&((c&&conf<conflictWant&&r.below(3)==0)||(!c&&n-conf<want-conflictWant&&r.below(40)==0))&&s.nbag()>0){o<<pack(s)<<"\n";n++;conf+=c;took++;if(n>=want)break;}}s.apply(a.pick(s));}}
 printf("leak positions: %d (%d in conflicts)\n",n,conf);return 0;}
typedef function<vector<PLine>(const State&,int,u64)> Think;
bool finishMove(const State&s,Move&m,bool peek);
struct Tally{int pos=0,list=0,win=0,choice=0,any=0,unsteady=0;};
static bool sameChoice(const vector<PLine>&a,const vector<PLine>&b){return a.empty()==b.empty()&&(a.empty()||a[0].m==b[0].m);}
static bool sameWin(const vector<PLine>&a,const vector<PLine>&b){if(a.size()!=b.size())return false;for(size_t i=0;i<a.size();i++)if(!(a[i].m==b[i].m)||a[i].win!=b[i].win||a[i].se!=b[i].se||a[i].visits!=b[i].visits)return false;return true;}
static function<void(State&,vector<Move>&)> hookMoves; // for the planted move-list leak
static Tally test(const vector<string>&L,int n,int extra,int budget,const Think&f){Tally t;for(int i=0;i<n&&i<(int)L.size();i++){State s=unpack(L[i]);int p=s.toMove();u64 seed=i*131+9;Rng r(i*977+3);vector<Move> m0,m1;s.moves(m0);if(hookMoves)hookMoves(s,m0);auto a=f(s,budget,seed);bool l=false,w=false,c=false;
  for(int k=0;k<8+extra;k++){State x=reshuffle(s,p,r,k<8?k:-1);x.moves(m1);if(hookMoves)hookMoves(x,m1);l|=!(m0==m1)||x.toMove()!=p;auto b=f(x,budget,seed);c|=!sameChoice(a,b);w|=!sameWin(a,b);}
  auto z=f(s,budget,seed);if(!sameWin(a,z)){t.unsteady++;}t.pos++;t.list+=l;t.win+=w;t.choice+=c;t.any+=l||w||c;}return t;}
int run_leak(){auto L=lines(SEALED+"/data/"+(getenv("LEAK_SET")?getenv("LEAK_SET"):"leak.txt"));int n=envi("LEAK_POS",330),b=envi("LEAK_BUDGET",80),ex=envi("LEAK_EXTRA",4);
 Tally t=test(L,n,ex,b,prog_think);
 printf("HIDDEN HAND: %d positions x %d reshuffles (8 extreme, %d random): move list changed in %d, win chances in %d, choice in %d; positions with any leak %d%s\n",t.pos,8+ex,ex,t.list,t.win,t.choice,t.any,t.any?"  <-- LEAK":"");
 if(t.unsteady)printf("  note: %d positions gave different answers for the very same position and seed (not repeatable), which can show as a leak\n",t.unsteady);
 {int d=0,q=0;for(int i=0;i<n&&i<(int)L.size();i++){State s=unpack(L[i]);int p=s.toMove();Rng r(i+1);double w=prog_win(s,p);bool x=false;for(int k=0;k<8;k++)x|=prog_win(reshuffle(s,p,r,k),p)!=w;d+=x;q++;}printf("  win() called on the real position differs with hidden tiles in %d of %d (for information: harmless only if callers hide the tiles first)\n",d,q);}
 // planted leakers, built on the fixed greedy scorer; the clean one must pass and each of the others must be caught
 auto clean=[&](const State&s0,u64 seed){Rng r(seed);State s=s0;int p=s.toMove();s.determinize(p,r);vector<Move> v;s.moves(v,false);vector<PLine> o;for(auto&m:v){double q=(s.ph==ACTION)?fx::score1(s,m,p,fxw()):(m==fx::quick(s)?1:0);o.push_back({m,fx::sig(q),0,1});}stable_sort(o.begin(),o.end(),[](const PLine&a,const PLine&b){return a.win>b.win;});return o;};
 struct Pl{const char*n;Think f;function<void(State&,vector<Move>&)> h;};
 auto opp=[](const State&s){return 1-s.toMove();};
 vector<Pl> P={
  {"clean control",[&](const State&s,int,u64 d){return clean(s,d);},{}},
  {"nudges win chances by one part in a million on one hidden colour",[&](const State&s,int,u64 d){auto o=clean(s,d);if(s.hand[opp(s)][R]>=3)for(auto&l:o)l.win+=1e-6;return o;},{}},
  {"changes only its choice in conflicts",[&](const State&s,int,u64 d){auto o=clean(s,d);int c=s.isWar?s.ccol:0;if((s.ph==ATT||s.ph==DEF)&&s.hand[opp(s)][c]==0&&o.size()>1)swap(o[0].m,o[1].m);return o;},{}},
  {"reads the face-down discards",[&](const State&s,int,u64 d){auto o=clean(s,d);if(s.disc[opp(s)][K]>=2)o[0].win+=0.01;return o;},{}},
  {"reads the bag",[&](const State&s,int,u64 d){auto o=clean(s,d);if(s.bag[R]&1)o[0].win+=0.01;return o;},{}},
  {"uses the coming draws (tile generator)",[&](const State&s,int,u64 d){return clean(s,d^s.rng.s);},{}},
  {"searches the real hands without hiding them",[&](const State&s,int,u64){vector<PLine> o;vector<Move> v;s.moves(v,false);for(auto&m:v){State t=s;t.apply(m);fx::settle(t,s.toMove());State u=t;double q=fx::val(u,s.toMove(),fxw());if(u.ph!=OVER)q-=0.1*u.hand[opp(s)][G];o.push_back({m,fx::sig(q),0,1});}stable_sort(o.begin(),o.end(),[](const PLine&a,const PLine&b){return a.win>b.win;});return o;},{}},
  {"win-this-turn check trusts the real hand",[&](const State&s,int,u64 d){auto o=clean(s,d);Move m;if(finishMove(s,m,true)){o.insert(o.begin(),{m,0.999,0,1});}return o;},{}},
  {"move list depends on the hidden hand",[&](const State&s,int,u64 d){return clean(s,d);},[&](State&s,vector<Move>&v){if(s.hand[1-s.toMove()][K]==0&&v.size()>1)v.pop_back();}}};
 if(!getenv("LEAK_SET"))P.erase(P.begin()+P.size()-2); // the win-this-turn leaker only shows in the late positions
 int caught=0,falseA=0;ofstream pr(SEALED+"/private/leak_planted.txt");for(size_t i=0;i<P.size();i++){hookMoves=P[i].h;Tally q=test(L,n,ex,0,P[i].f);hookMoves={};pr<<P[i].n<<": flagged in "<<q.any<<" of "<<q.pos<<"\n";if(i==0)falseA=q.any;else caught+=q.any>0;}
 printf("  planted leakers caught: %zu of %zu (%d caught); clean control wrongly flagged in %d positions\n",(size_t)caught,P.size()-1,caught,falseA);
 printf("  verdict: %s\n",t.any==0&&caught==(int)P.size()-1&&falseA==0?"no leak found":t.any?"LEAK":"test itself failed");return 0;}
