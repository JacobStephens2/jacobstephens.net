// Engine and player as a small C interface for the page. Text goes out as JSON in one buffer.
#include "player.hpp"
#include <cstdlib>
#ifdef __wasm__
#define EX(n) extern "C" __attribute__((export_name(#n)))
extern "C" int __cxa_thread_atexit(void(*)(void*),void*,void*){return 0;} // one thread, never torn down
#else
#define EX(n) extern "C"
#endif
using std::string;
static std::vector<State> Hs;static std::vector<Move> Ms;static string out;static Brain brain;static std::vector<uint8_t> in;
static string I(long v){return std::to_string(v);}
static string F(double v){char b[32];snprintf(b,sizeof b,"%.5g",std::isfinite(v)?v:0.0);return b;}
static string arr(const u8*a,int n){string s="[";for(int i=0;i<n;i++)s+=(i?",":"")+I(a[i]);return s+"]";}
static string cells(const BB&b){string s="[";b.each([&](int c){if(s.size()>1)s+=",";s+=I(c);});return s+"]";}
static string mv(const Move&m){return "["+I(m.t)+","+I(m.a)+","+I(m.b)+","+I(m.c)+","+I(m.d)+"]";}
static const char*ret(string s){out=std::move(s);return out.c_str();}
static bool legalMove(const State&s,const Move&m){if(s.ph==OVER)return false;std::vector<Move> v;s.moves(v);for(auto&x:v)if(x==m)return true;return false;}
static BB side(const State&s,int p){int c=s.lcell[p][s.ccol];if(!s.isWar)return ST.nbc[c]&s.tile[R];return flood(one(c),s.link().minus(s.unif))&s.tile[s.ccol];}
static string conflict(const State&s){int a=s.cur,d=1-a;return "{\"war\":"+I(s.isWar)+",\"col\":"+I(s.ccol)+",\"att\":"+I(a)+",\"ba\":"+I(s.base(a))+",\"bd\":"+I(s.base(d))+",\"ca\":"+(s.ph==DEF?I(s.commitA):string("null"))+",\"cellsA\":"+cells(side(s,a))+",\"cellsD\":"+cells(side(s,d))+"}";}
// what seat may see of state s: own hand only; for the other side just how many tiles
static string viewOf(const State&s,int seat){
 string j="{\"ph\":"+I(s.ph)+",\"p\":"+I(s.ph==OVER?-1:s.toMove())+",\"cur\":"+I(s.cur)+",\"left\":"+I(s.left)+",\"turns\":"+I(s.turns);
 j+=",\"tiles\":[";for(int k=0;k<4;k++)j+=(k?",":"")+cells(s.tile[k]);j+="],\"flip\":"+cells(s.flip)+",\"cat\":"+cells(s.cat)+",\"tr\":"+cells(s.tr)+",\"unif\":"+(s.unifCell==255?string("null"):"["+I(s.unifCell)+","+I(s.unifCol)+"]");
 j+=",\"lead\":["+arr(s.lcell[0],4)+","+arr(s.lcell[1],4)+"],\"hand\":"+(seat<0?string("null"):arr(s.hand[seat],4))+",\"hn\":["+I(s.hc(0))+","+I(s.hc(1))+"],\"cats\":"+arr(s.cats,2)+",\"vp\":["+arr(s.vp[0],4)+","+arr(s.vp[1],4)+"],\"tre\":"+arr(s.tre,2)+",\"bag\":"+I(s.nbag());
 int q[4];j+=",\"fin\":[";for(int p=0;p<2;p++){s.finalSorted(p,q);j+=string(p?",":"")+"["+I(q[0])+","+I(q[1])+","+I(q[2])+","+I(q[3])+"]";}j+="]";
 j+=",\"mon\":[";for(int i=0;i<s.nmon;i++)j+=(i?",[":"[")+I(s.mon[i].cell)+","+I(s.mon[i].pair)+"]";j+="],\"kings\":[";
 {BB lk=s.link().minus(s.unif),done;bool f=true;for(int p=0;p<2;p++)for(int c=0;c<4;c++)if(s.on(p,c)&&!done.has(s.lcell[p][c])){BB r=flood(one(s.lcell[p][c]),lk);done=done|r;int own=0;for(int k=0;k<4;k++)for(int e=0;e<2;e++)if(s.on(e,k)&&r.has(s.lcell[e][k]))own|=1<<e;j+=(f?"":",")+string("{\"own\":")+I(own)+",\"cells\":"+cells(r)+"}";f=false;}}
 j+="]";if(s.ph==ATT||s.ph==DEF)j+=",\"conflict\":"+conflict(s);
 if(s.ph==WARCHOOSE){int o[4],n=s.warCols(o);j+=",\"wars\":[";State t=s;for(int i=0;i<n;i++){t.ccol=o[i];t.isWar=true;j+=(i?",":"")+conflict(t);}j+="]";}
 if(s.ph==TREAS){int p;BB o;s.treasureNeed(p,o);j+=",\"keep\":"+cells(o);}
 if(s.ph==OVER)j+=",\"res\":["+F(s.result(0))+","+F(s.result(1))+"]";
 return j+"}";}
// everything that happened between s and t by move m, public facts only
static string factsOf(const State&s,const State&t,const Move&m,int seat){int p=s.toMove();
 string j="{\"p\":"+I(p)+",\"turn\":"+I(s.turns)+",\"act\":"+I(s.cur)+",\"left\":"+I(s.left);
 if(m.t==SWAP&&p!=seat&&seat>=0)j+=",\"m\":[4,"+I(m.a+m.b+m.c+m.d)+"],\"hidden\":1";else j+=",\"m\":"+mv(m);
 int inc[2][4]={};bool end=t.turns>s.turns;if(end){BB lk=t.link();for(int i=0;i<t.nmon;i++){BB r=flood(one(t.mon[i].cell),lk);for(int k=0;k<2;k++){int c=PAIR[t.mon[i].pair][k];if(t.on(s.cur,c)&&r.has(t.lcell[s.cur][c]))inc[s.cur][c]++;}}}
 j+=",\"gain\":[";for(int q=0;q<2;q++){j+=q?",[":"[";for(int c=0;c<4;c++)j+=(c?",":"")+I(t.vp[q][c]-s.vp[q][c]-inc[q][c]);j+="]";}
 j+="],\"inc\":[";for(int c=0;c<4;c++)j+=(c?",":"")+I(inc[s.cur][c]);j+="],\"tre\":["+I(t.tre[0]-s.tre[0])+","+I(t.tre[1]-s.tre[1])+"],\"lost\":[";
 bool f=true;for(int q=0;q<2;q++)for(int c=0;c<4;c++)if(s.on(q,c)&&!t.on(q,c)&&!(m.t==WITHDRAW&&q==p&&c==m.a)){j+=(f?"[":",[")+I(q)+","+I(c)+","+I(s.lcell[q][c])+"]";f=false;}
 BB gone;for(int c=0;c<4;c++)gone=gone|s.tile[c].minus(t.tile[c]);j+="],\"gone\":"+cells(m.t==MONUMENT?BB():gone);
 if(s.ph==ATT||s.ph==DEF)j+=",\"conflict\":"+conflict(s);
 if(s.ph==DEF){bool aw=s.base(s.cur)+s.commitA>s.base(1-s.cur)+m.a;j+=",\"won\":"+I(aw?s.cur:1-s.cur)+",\"cd\":"+I(m.a);}
 if(t.ph==ATT&&s.ph!=ATT)j+=",\"starts\":["+conflict(t)+"]";
 if(t.ph==WARCHOOSE){int o[4],n=t.warCols(o);State u=t;j+=",\"starts\":[";for(int i=0;i<n;i++){u.ccol=o[i];j+=(i?",":"")+conflict(u);}j+="]";}
 if(m.t==LEADER)j+=",\"from\":"+I(s.lcell[p][m.a]);
 return j+",\"end\":"+I(end||t.ph==OVER)+",\"mon\":"+I(t.ph==MON)+",\"over\":"+I(t.ph==OVER)+"}";}

EX(inbuf) uint8_t*inbuf(int n){in.resize(n);return in.data();}
EX(load) int load(int n){return brain.load(in.data(),n);}
EX(newgame) void newgame(unsigned lo,unsigned hi){Hs.clear();Ms.clear();State s;s.init((u64)hi<<32|lo);Hs.push_back(s);}
EX(play) int play(int t,int a,int b,int c,int d){Move m{(u8)t,(u8)a,(u8)b,(u8)c,(u8)d};if(!legalMove(Hs.back(),m))return 0;State s=Hs.back();s.apply(m);Hs.push_back(s);Ms.push_back(m);return 1;}
EX(back) void back(int n){Hs.resize(n+1);Ms.resize(n);}
EX(len) int len(){return Ms.size();}
EX(view) const char*view(int i,int seat){return ret(viewOf(Hs[i],seat));}
EX(facts) const char*facts(int i,int seat){return ret(factsOf(Hs[i],Hs[i+1],Ms[i],seat));}
EX(legal) const char*legal(int i){std::vector<Move> v;if(Hs[i].ph!=OVER)Hs[i].moves(v);string j="[";bool f=true;for(auto&m:v)if(m.t!=SWAP){j+=(f?"":",")+mv(m);f=false;}return ret(j+"]");}
EX(preview) const char*preview(int i,int t,int a,int b,int c,int d){Move m{(u8)t,(u8)a,(u8)b,(u8)c,(u8)d};if(!legalMove(Hs[i],m))return ret("null");State s=Hs[i],u=s;u.apply(m);string j=factsOf(s,u,m,s.toMove());j.pop_back();return ret(j+",\"after\":"+viewOf(u,-1)+"}");}
// ---- the program. It is always handed a state in which everything its seat cannot know has been redrawn at random.
static State masked(const State&s,int p,u64 seed){State t=s;Rng r(seed);t.determinize(p,r);return t;}
EX(think) const char*think(int i,int budget,unsigned seed){const State&s=Hs[i];State t=masked(s,s.toMove(),seed*2654435761ull+17);lookAhead(brain,budget>0);auto v=brain.think(t,budget,seed+1);string j="[";for(size_t k=0;k<v.size();k++)j+=(k?",[":"[")+mv(v[k].m)+","+F(v[k].win)+","+F(v[k].se)+","+I(v[k].visits)+"]";return ret(j+"]");}
EX(easy) const char*easy(int i,unsigned seed){const State&s=Hs[i];State t=masked(s,s.toMove(),seed*2654435761ull+17);Rng r(seed+1);return ret(mv(greedyPick(t,t.toMove(),HAND(),r,30)));} // looks at 30 moves chosen at random, one step ahead
// ---- review: play each listed move forward in the same simulated futures; report chances and what tended to happen
static int defWins(const State&s,int n){return s.base(s.cur)+s.commitA>s.base(1-s.cur)+n?s.cur:1-s.cur;} // who wins if the defender adds n
static int income(const State&s,const State&t,int p){if(t.turns==s.turns||s.cur!=p)return 0;int n=0;BB lk=t.link();for(int i=0;i<t.nmon;i++){BB r=flood(one(t.mon[i].cell),lk);for(int k=0;k<2;k++){int c=PAIR[t.mon[i].pair][k];n+=t.on(p,c)&&r.has(t.lcell[p][c]);}}return n;}
// lost: how often each leader fell (mine, theirs); extra: winner of the conflict under way (-1 none), monument points mine, theirs
static double roll(State&s,int p,int depth,Rng&q,int*lost,int*extra=nullptr){int end=s.turns+depth,g=0;bool open=extra&&(s.ph==ATT||s.ph==DEF||s.ph==WARCHOOSE);while(s.ph!=OVER&&(s.turns<end||s.ph!=ACTION)&&g++<300){Move m=futureMove(brain,s,q);if(open&&s.ph==DEF){extra[0]=defWins(s,m.a);open=false;}State b=s;s.apply(m);if(extra){extra[1]+=income(b,s,p);extra[2]+=income(b,s,1-p);}if(m.t!=WITHDRAW)for(int c=0;c<4;c++){if(b.on(p,c)&&!s.on(p,c))lost[c]++;if(b.on(1-p,c)&&!s.on(1-p,c))lost[4+c]++;}}return brain.win(s,p);}
// in: count, then 5 bytes a move. seat p is the side to move at i.
EX(compare) const char*compare(int i,int count,int n,unsigned seed,int depth){const State&s=Hs[i];int p=s.toMove();struct A{double z=0,zz=0,d=0,dd=0,vp[8]={},lost[8]={},on[8]={},cw=0,cn=0,inc[2]={},tre[2]={},low[2]={};};std::vector<A> a(count);Rng r(seed*7919ull+3);
 for(int j=0;j<n;j++){State x=s;x.determinize(p,r);u64 sd=r.next();double z0=0;for(int k=0;k<count;k++){const uint8_t*b=in.data()+5*k;Move m{b[0],b[1],b[2],b[3],b[4]};State y=x;int L[8]={};y.apply(m);for(int c=0;c<4;c++)if(m.t!=WITHDRAW){L[c]+=x.on(p,c)&&!y.on(p,c);L[4+c]+=x.on(1-p,c)&&!y.on(1-p,c);}int X[3]={-1,0,0};if(m.t==COMMIT&&x.ph==DEF)X[0]=defWins(x,m.a);int won=X[0];X[1]=income(x,y,p);Rng q(sd);double z=roll(y,p,depth,q,L,X);if(won>=0)X[0]=won;if(!k)z0=z;A&e=a[k];e.z+=z;e.zz+=z*z;e.d+=z-z0;e.dd+=(z-z0)*(z-z0);
   for(int c=0;c<4;c++){e.vp[c]+=y.vp[p][c]-s.vp[p][c];e.vp[4+c]+=y.vp[1-p][c]-s.vp[1-p][c];}if(X[0]>=0){e.cn++;e.cw+=X[0]==p;}e.inc[0]+=X[1];e.inc[1]+=X[2];for(int c=0;c<8;c++){e.lost[c]+=L[c]>0;e.on[c]+=y.on(c<4?p:1-p,c&3);}e.tre[0]+=y.tre[p]-s.tre[p];e.tre[1]+=y.tre[1-p]-s.tre[1-p];int f[4];y.finalSorted(p,f);e.low[0]+=f[0];y.finalSorted(1-p,f);e.low[1]+=f[0];}}
 string o="[";for(int k=0;k<count;k++){A&e=a[k];auto se=[&](double S,double Q){double q=S/n;return n>1?std::sqrt(std::max(0.0,Q/n-q*q)/(n-1)):.5;};o+=(k?",":"")+string("{\"win\":")+F(e.z/n)+",\"se\":"+F(se(e.z,e.zz))+",\"diff\":"+F(e.d/n)+",\"dse\":"+F(se(e.d,e.dd))+",\"n\":"+I(n)+",\"vp\":[";
  for(int c=0;c<8;c++)o+=(c?",":"")+F(e.vp[c]/n);o+="],\"lost\":[";for(int c=0;c<8;c++)o+=(c?",":"")+F(e.lost[c]/n);o+="],\"on\":[";for(int c=0;c<8;c++)o+=(c?",":"")+F(e.on[c]/n);o+="],\"fight\":"+(e.cn?F(e.cw/e.cn):string("null"))+",\"inc\":["+F(e.inc[0]/n)+","+F(e.inc[1]/n);o+="],\"tre\":["+F(e.tre[0]/n)+","+F(e.tre[1]/n)+"],\"low\":["+F(e.low[0]/n)+","+F(e.low[1]/n)+"]}";}
 return ret(o+"]");}
EX(chance) const char*chance(int i,int seat,int n,unsigned seed,int depth){const State&s=Hs[i];if(s.ph==OVER)return ret("["+F(s.result(seat))+",0]");Rng r(seed*104729ull+5);double z=0,zz=0;for(int j=0;j<n;j++){State x=s;x.determinize(seat,r);Rng q(r.next());int L[8]={};double v=roll(x,seat,depth,q,L);z+=v;zz+=v*v;}double m=z/n;return ret("["+F(m)+","+F(std::sqrt(std::max(0.0,zz/n-m*m)/std::max(1,n-1)))+"]");}
