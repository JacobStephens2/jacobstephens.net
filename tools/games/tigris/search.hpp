// Player: learned evaluation (net.hpp) plus search over what the side to move cannot see.
#pragma once
#include "net.hpp"
#include <memory>
#include <unordered_map>
// position after p's move m in s; known = what p knows to be in hand afterwards (tiles just drawn are not known)
inline void after(const State&s,const Move&m,int p,State&t,u8*known){t=s;for(int c=0;c<4;c++)known[c]=s.hand[p][c];
 if(m.t==TILE)known[m.a]--;else if(m.t==SWAP){known[0]-=m.a;known[1]-=m.b;known[2]-=m.c;known[3]-=m.d;}else if(m.t==COMMIT)known[s.isWar?s.ccol:R]-=m.a;t.apply(m);}
// moves worth looking at in fast play: tiles next to something, catastrophes only on tiles of live kingdoms, a few swap patterns
inline void fastMoves(const State&s,std::vector<Move>&v){int p=s.toMove();if(s.ph!=ACTION){s.moves(v,false);return;}
 State t=s;t.cats[p]=0;t.moves(v,false);BB lk=s.link(),near=nb(lk);size_t j=0;for(size_t i=0;i<v.size();i++)if(v[i].t!=TILE||near.has(v[i].b))v[j++]=v[i];v.resize(j);
 if(s.cats[p])(flood(s.leaders(),lk)&(s.tile[0]|s.tile[1]|s.tile[2]|s.tile[3])).minus(s.tr).each([&](int x){v.push_back({CATA,(u8)x});});}
struct Policy{const tnet::Net*n;tnet::Batch b;std::vector<Move> mv;std::vector<float> q,pri;int width=8;bool warm=false;float alpha=.3;/* weight of the chooser's score next to the evaluation */
 Policy(const tnet::Net*n_):n(n_),b(n_){}
 // logit of p's win chance after each move in mv
 void score(const State&s,int p){q.resize(mv.size());if(!warm)b.reset();warm=false;State t;u8 k[4];for(size_t i=0;i<mv.size();i++){after(s,mv[i],p,t,k);if(t.ph==OVER){double r=t.result(p);q[i]=r>.75?12:r<.25?-12:0;}else q[i]=b.logit(t,p,k);}}
 // the move chooser's scores for mv, without looking ahead
 void prior(const State&s,int p){tnet::Feat f;tnet::features(s,p,s.hand[p],f);alignas(64) float a[tnet::H1],h[tnet::HP];n->first(f,a);b.base(f,a);warm=true;tnet::Net::relu(a,tnet::H1);n->chooser(a,h);
  tnet::MoveFacts mf(s,p);tnet::Rows r;float loc[tnet::NROW-tnet::LT];for(int i=tnet::LT;i<tnet::NROW;i++)loc[i-tnet::LT]=n->row(h,i);float e[tnet::HE],ex[tnet::HE];n->ebase(h,e);
  pri.resize(mv.size());for(size_t i=0;i<mv.size();i++){mf.rows(mv[i],r);float x=n->joint(r,e,ex);for(int j=0;j<r.n;j++)x+=r.r[j]>=tnet::LT?loc[r.r[j]-tnet::LT]:n->row(h,r.r[j]);pri[i]=x;}}
 // keep the w most promising moves
 void prune(const State&s,int w){if(s.ph!=ACTION){pri.assign(mv.size(),0);return;}prior(s,s.toMove());if((int)mv.size()<=w)return;static thread_local std::vector<std::pair<float,int>> o;o.clear();for(size_t i=0;i<mv.size();i++)o.push_back({-pri[i],(int)i});std::nth_element(o.begin(),o.begin()+w,o.end());std::vector<Move> k(w);std::vector<float> z(w);for(int i=0;i<w;i++){k[i]=mv[o[i].second];z[i]=pri[o[i].second];}mv.swap(k);pri.swap(z);}
 int best(const State&s,bool full=false){fastMoves(s,mv);if(mv.size()==1){q.assign(1,0);return 0;}if(!full&&width)prune(s,width);score(s,s.toMove());if(!full&&width&&alpha>0){int k=0;for(size_t i=1;i<q.size();i++)if(q[i]+alpha*pri[i]>q[k]+alpha*pri[k])k=i;return k;}int k=0;for(size_t i=1;i<q.size();i++)if(q[i]>q[k])k=i;return k;}
 Move pick(const State&s){return mv[best(s)];}
};
// Exact check for a win this turn. A move is reported only if it wins against every opponent hand, every reply and every draw
// that fits what the mover knows. Opponent hands are not looked at: only their size and the pool of unseen tiles count.
struct Finish{int p,o,turn=0;long nodes=0,cap=4000000;Finish(int p_):p(p_),o(1-p_){}
 static void pool(const State&s,int o,int*k){for(int c=0;c<4;c++)k[c]=s.hand[o][c]+s.disc[o][c]+s.bag[c];}
 // redistribute unseen tiles, keeping all counts, so that the opponent holds at least x of colour c
 static void arrange(State&s,int o,const int*pl,int nh,int nd,int c,int x){int k[4];for(int i=0;i<4;i++){k[i]=pl[i];s.hand[o][i]=s.disc[o][i]=0;}s.hand[o][c]=x;k[c]-=x;nh-=x;for(int i=0;i<4&&nh;i++){int t=std::min(nh,k[i]);s.hand[o][i]+=t;k[i]-=t;nh-=t;}for(int i=0;i<4&&nd;i++){int t=std::min(nd,k[i]);s.disc[o][i]+=t;k[i]-=t;nd-=t;}for(int i=0;i<4;i++)s.bag[i]=k[i];}
 // most treasures any one new piece could bring together (upper bound), per cell
 static int reach(const State&s,u8*sum){memset(sum,0,N);BB lk=s.link(),left=s.tr;int mx=0;while(left.any()){int f=left.w[0]?__builtin_ctzll(left.w[0]):left.w[1]?64+__builtin_ctzll(left.w[1]):128+__builtin_ctzll(left.w[2]);BB r=flood(one(f),lk);int t=(r&s.tr).count();left=left.minus(r);nb(r).minus(lk).each([&](int x){sum[x]+=t;mx=std::max<int>(mx,sum[x]);});}return mx;}
 static bool possible(const State&s){int T=s.tr.count()-2;if(s.nbag()<(s.left==2?18:12)||T<=0)return true;if(T>10)return false;u8 sum[N];int m=reach(s,sum);return T<=(s.left==2?2*m-1:m-1);}
 // could p be ahead at the end of this turn if everything went well? (generous upper bound on points, the opponent's never fall)
 static bool hope(const State&s,int p){int o=1-p,u[4],b[4];BB lk=s.link();bool sq=false;for(int c=0;c<4;c++)sq|=tnet::corners(s.tile[c]).minus(lk|s.cat).any()||s.left==2;
  bool war[4];for(int c=0;c<4;c++){war[c]=s.left==2&&s.on(o,c);if(s.left==1&&s.on(p,c)&&s.on(o,c)){BB a=flood(one(s.lcell[p][c]),lk);if(!a.has(s.lcell[o][c]))war[c]=(nb(a)&nb(flood(one(s.lcell[o][c]),lk))).minus(lk|s.cat).any();}}
  for(int c=0;c<4;c++){u[c]=s.vp[p][c]+(war[c]?1+s.tile[c].count():0)+(sq?s.left:0)+(c==R?s.left:0);for(int i=0;i<s.nmon;i++)if(PAIR[s.mon[i].pair][0]==c||PAIR[s.mon[i].pair][1]==c)u[c]++;}
  int wild=s.left+s.tre[p]+s.tr.count()-1;std::sort(u,u+4);for(;wild>0;wild--){u[0]++;for(int i=0;i<3&&u[i]>u[i+1];i++)std::swap(u[i],u[i+1]);}s.finalSorted(o,b);for(int i=0;i<4;i++)if(u[i]!=b[i])return u[i]>b[i];return false;}
 std::vector<signed char> memo; // after a first swap only its size and the resulting hand matter
 bool over(const State&s)const{return s.result(p)>.75;}
 bool wins(const State&s){ // can p force a win from here before this turn is over?
  if(s.ph==OVER)return over(s);if(s.turns!=turn||s.cur!=p||++nodes>cap)return false;
  if(s.ph==DEF){int c=s.isWar?s.ccol:R,pl[4];pool(s,o,pl);int nh=s.hc(o),nd=s.disc[o][0]+s.disc[o][1]+s.disc[o][2]+s.disc[o][3];for(int x=std::min(nh,pl[c]);x>=0;x--){State y=s;arrange(y,o,pl,nh,nd,c,x);y.apply({COMMIT,(u8)x});if(!wins(y))return false;}return true;}
  if(s.ph==TREAS&&s.pad!=p){std::vector<Move> v;s.moves(v);for(auto&m:v){State y=s;y.apply(m);if(!wins(y))return false;}return true;}
  Move m;return find(s,m);}
 bool good(const State&s,const Move&m){State y=s;int k=m.t==SWAP?m.a+m.b+m.c+m.d:0;if(!k||k>s.nbag()||s.left==1){y.apply(m);return wins(y);}
  // a swap with an action to follow: every possible draw must leave a winning action
  int pl[4];pool(s,o,pl);int nh=s.hc(o),nd=s.disc[o][0]+s.disc[o][1]+s.disc[o][2]+s.disc[o][3];y.apply(m);u8 keep[4]={(u8)(s.hand[p][0]-m.a),(u8)(s.hand[p][1]-m.b),(u8)(s.hand[p][2]-m.c),(u8)(s.hand[p][3]-m.d)};
  for(int a=0;a<=k&&a<=pl[0];a++)for(int b=0;a+b<=k&&b<=pl[1];b++)for(int c=0;a+b+c<=k&&c<=pl[2];c++){int d=k-a-b-c;if(d>pl[3])continue;State z=y;int q[4]={pl[0]-a,pl[1]-b,pl[2]-c,pl[3]-d};z.hand[p][0]=keep[0]+a;z.hand[p][1]=keep[1]+b;z.hand[p][2]=keep[2]+c;z.hand[p][3]=keep[3]+d;int key=(((k*7+z.hand[p][0])*7+z.hand[p][1])*7+z.hand[p][2])*7+z.hand[p][3];if(memo.empty())memo.assign(16807,-1);if(memo[key]<0){arrange(z,o,q,nh,nd,0,0);memo[key]=wins(z);}if(!memo[key])return false;}
  return true;}
 bool find(const State&s,Move&best){std::vector<Move> v;if(s.ph!=ACTION){s.moves(v);for(auto&m:v)if(good(s,m)){best=m;return true;}return false;}
  if(!possible(s)||!hope(s,p))return false;s.moves(v);int bagn=s.nbag();
  if(s.left==2){for(int pass=0;pass<2;pass++)for(auto&m:v)if((m.t==SWAP)==(pass==1)){if(pass&&bagn>=18&&!treasure2(s))break;if(good(s,m)){best=m;return true;}}return false;}
  // last action: skip moves that cannot end the game
  u8 sum[N];reach(s,sum);int T=s.tr.count()-2,miss=6-s.hc(p)+6-s.hc(o);BB lk=s.link(),k1,k2,seen,rv[4];for(int q=0;q<2;q++)for(int c=0;c<4;c++)if(s.on(q,c)){BB r=flood(one(s.lcell[q][c]),lk);if(q==o)rv[c]=nb(r);if(seen.has(s.lcell[q][c]))continue;seen=seen|r;BB a=nb(r);k2=k2|(k1&a);k1=k1|a;}
  bool tried[7]={};for(auto&m:v){bool go;if(m.t==SWAP){int k=m.a+m.b+m.c+m.d;if(tried[k])continue;tried[k]=true;go=T<=0||k+miss>bagn;}
   else if(m.t==TILE)go=T<=0||miss+1>bagn||sum[m.b]-1>=T||(bagn<12&&k2.has(m.b));
   else if(m.t==LEADER)go=T<=0||miss>bagn||sum[m.b]-1>=T||(bagn<12&&rv[m.a].has(m.b));
   else go=T<=0||miss>bagn;
   if(go&&good(s,m)){best=m;return true;}}
  return false;}
 static bool treasure2(const State&s){int T=s.tr.count()-2;if(T<=0)return true;u8 sum[N];return T<=2*reach(s,sum)-1;}
 // entry: true and the move if the side to move can force a win within this turn
 static bool get(const State&s,Move&m){int p=s.toMove();if(s.ph==OVER||s.cur!=p||!possible(s))return false;Finish f(p);f.turn=s.turns;return f.find(s,m);}
};
// weights.bin: "TNE2", sizes, then half floats; the board rows are 8-bit with one scale each. Raw training floats also load.
inline bool readNet(tnet::Net&n,const uint8_t*d,size_t len){using namespace tnet;size_t P=Net::count();float*w=n.raw();if(len==P*4){memcpy(w,d,len);return true;}
 const size_t A=(size_t)ND*H1,B=(size_t)NI*H1;if(len!=20+(P-(B-A))*2+(size_t)(NI-ND)*(H1+4)||memcmp(d,"TNE2",4))return false;uint32_t h[4];memcpy(h,d+4,16);if(h[0]!=NI||h[1]!=ND||h[2]!=H1||h[3]!=NROW)return false;d+=20;
 auto half=[&](size_t a,size_t b){for(size_t i=a;i<b;i++,d+=2){uint16_t x;memcpy(&x,d,2);w[i]=fromHalf(x);}};half(0,A);for(int r=ND;r<NI;r++){float s;memcpy(&s,d,4);d+=4;for(int j=0;j<H1;j++)n.w1[r][j]=s*(int8_t)*d++;}half(B,P);return true;}
inline std::vector<uint8_t> packNet(tnet::Net&n){using namespace tnet;std::vector<uint8_t> o;auto put=[&](const void*x,size_t k){o.insert(o.end(),(const uint8_t*)x,(const uint8_t*)x+k);};uint32_t h[4]={(uint32_t)NI,(uint32_t)ND,(uint32_t)H1,(uint32_t)NROW};put("TNE2",4);put(h,16);
 auto half=[&](size_t a,size_t b){for(size_t i=a;i<b;i++){uint16_t x=toHalf(n.raw()[i]);put(&x,2);}};half(0,(size_t)ND*H1);for(int r=ND;r<NI;r++){float m=1e-9f;for(float x:n.w1[r])m=std::max(m,std::fabs(x));float s=m/127;put(&s,4);for(float x:n.w1[r]){int8_t q=(int8_t)std::lround(x/s);put(&q,1);}}half((size_t)NI*H1,Net::count());return o;}
struct Player{
 bool search=true,exact=true; // exact: look for a certain win this turn
 struct Line{Move m;float win;float se;int visits;};
 std::unique_ptr<tnet::Net> own;const tnet::Net*net=nullptr;std::unique_ptr<Policy> pol;bool quickRoot=false,early=true;int K=12,depth=2;bool sized=true;float ncap=1e9; /* playouts share an error that more of them cannot remove: evidence stops growing around ncap */float n0=5,n1=3; // n0: weight in playouts of the evaluation's own judgement; n1: how fast the chooser's say fades
 bool load(const uint8_t*data,size_t n){own=std::make_unique<tnet::Net>();net=nullptr;if(!readNet(*own,data,n)){own.reset();return false;}attach(own.get());return true;}
 void attach(const tnet::Net*n){net=n;pol=std::make_unique<Policy>(n);}
 float win(const State&s,int p){if(s.ph==OVER)return s.result(p);return tnet::sigm(net->logit(s,p,s.hand[p]));}
 // tree > 0: inside look-ahead both sides remember how their choices turned out in earlier playouts and lean to what worked for them
 float tree=0;struct Arm{uint32_t k;int n;float w;};struct Node{int n=0;std::vector<Arm> a;};std::unordered_map<u64,Node> mem;struct Step{u64 h;uint32_t k;bool me;};std::vector<Step> path;
 static uint32_t key(const Move&m){return m.t|m.a<<4|m.b<<12|(uint32_t)m.c<<20|(uint32_t)m.d<<24;}
 float rollTree(State s,int p,int d,u64 h){int end=s.turns+d,g=0;path.clear();while(s.ph!=OVER&&(s.turns<end||s.ph!=ACTION)&&g++<200){int i=pol->best(s);int M=pol->mv.size();if(M>1&&path.size()<8){Node&nd=mem[h];auto&q=pol->q;auto&pr=pol->pri;float top=-1e9;static thread_local std::vector<float> S;S.resize(M);for(int k=0;k<M;k++){S[k]=q[k]+pol->alpha*pr[k];top=std::max(top,S[k]);}float z=0;for(int k=0;k<M;k++){S[k]=std::exp((S[k]-top)/.25f);z+=S[k];}
    if(nd.n){float best=-1e9,mp=-1e9;for(int k=0;k<M;k++)mp=std::max(mp,pr[k]);for(int k=0;k<M;k++){int n=0;float w=0;uint32_t K=key(pol->mv[k]);for(auto&a:nd.a)if(a.k==K){n=a.n;w=a.w;break;}float m=(w+5*tnet::sigm(q[k]))/(n+5);float v=m+.2f*pol->alpha*(pr[k]-mp)*3/(3+n)+tree*std::sqrt((float)nd.n)/(1+n)*S[k]/z;if(v>best){best=v;i=k;}}}
    path.push_back({h,key(pol->mv[i]),s.toMove()==p});}
   Move m=pol->mv[i];h=(h^key(m))*0x9E3779B97F4A7C15ull;h^=h>>29;s.apply(m);}
  float v=win(s,p),o=s.ph==OVER?1-v:win(s,1-p);for(auto&x:path){Node&nd=mem[x.h];nd.n++;float r=x.me?v:o;bool f=false;for(auto&a:nd.a)if(a.k==x.k){a.n++;a.w+=r;f=true;break;}if(!f)nd.a.push_back({x.k,1,r});}return v;}
 // play on with the evaluation's own choices for some turns, then judge from p's side
 float roll(State s,int p,int d){int end=s.turns+d,g=0;while(s.ph!=OVER&&(s.turns<end||s.ph!=ACTION)&&g++<200)s.apply(pol->pick(s));return win(s,p);}
 struct C{Move m;float q=0,pr=0;double sum=0,sq=0;int n=0;float S=0;};
 std::vector<C> c; // candidates of the last search, best first
 // Search: score every legal move with the evaluation; give a wide list (picked by evaluation and chooser together, by either alone,
 // and in training some at random) a few playouts each; then halve the list again and again. All moves in a round meet the same hidden tiles.
 int wide=48,first=4,dice=0;float n0w=3,n1w=2; // with sized set, K, wide and first follow the budget
 std::vector<Line> think(const State&s0,int budget,u64 seed){std::vector<Line> out;c.clear();mem.clear();if(s0.ph==OVER)return out;int p=s0.toMove();Rng r(seed);State s=s0;s.determinize(p,r);Policy&P=*pol;Move fm;bool sure=exact&&Finish::get(s,fm);if(sure)budget=std::min(budget,240);if(sized){K=budget<300?8:budget<1000?12:20;wide=std::min(100,budget/13);first=budget<300?2:budget<1000?3:4;}
  if(quickRoot)fastMoves(s,P.mv);else s.moves(P.mv,true);if(P.mv.size()>1&&s.ph==ACTION)P.prior(s,p);else P.pri.assign(P.mv.size(),0);P.score(s,p);for(size_t i=0;i<P.mv.size();i++)c.push_back({P.mv[i],P.q[i],P.pri[i]});
  float mp=-1e9;for(auto&a:c)mp=std::max(mp,a.pr);
  auto judge=[&](C&a,float w0,float w1){double ne=a.n/(1+a.n/ncap),m=((a.n?a.sum/a.n:0)*ne+w0*tnet::sigm(a.q))/(ne+w0);m=std::min(.999,std::max(.001,m));a.S=std::log(m/(1-m))+P.alpha*(a.pr-mp)*w1/(w1+ne);};auto by=[](const C&a,const C&b){return a.S>b.S;};
  for(auto&a:c)judge(a,n0,n1);std::stable_sort(c.begin(),c.end(),by);bool go=search&&budget>0&&c.size()>1;
  auto round=[&](int m,int each){for(int j=0;j<each;j++){State x=s;x.determinize(p,r);for(int k=0;k<m;k++){State y=x;y.apply(c[k].m);double z=tree>0?rollTree(y,p,depth,key(c[k].m)*0x9E3779B97F4A7C15ull+1):roll(y,p,depth);c[k].sum+=z;c[k].sq+=z*z;c[k].n++;}}};
  int M=wide;if(go&&M>K&&(int)c.size()>K&&budget>=M*first*2&&s.ph==ACTION){int m=std::min((int)c.size(),M),h=std::min(m,std::max(K,M/2));size_t rest=c.size();auto pull=[&](auto better){int z=h;for(size_t i=h;i<rest;i++)if(better(c[i],c[z]))z=i;std::swap(c[h],c[z]);h++;};
    int d=dice;for(int i=0;h<m;i++){if(d>0){d--;std::swap(c[h],c[h+r.below(rest-h)]);h++;}else if(i&1)pull([](const C&a,const C&b){return a.pr>b.pr;});else pull([](const C&a,const C&b){return a.q>b.q;});}
    round(m,first);budget-=m*first;for(int i=0;i<m;i++)judge(c[i],n0w,n1w);std::stable_sort(c.begin(),c.begin()+m,by);}
  if((int)c.size()>K)c.resize(K);
  int alive=c.size(),rounds=0;for(int a=alive;a>1;a=(a+1)/2)rounds++;
  if(go)for(int i=0;i<rounds;i++){round(alive,std::max(1,budget/rounds/alive));
   for(int k=0;k<alive;k++)judge(c[k],n0,n1);std::stable_sort(c.begin(),c.begin()+alive,by);
   if(early&&alive>1&&c[0].n>=60){auto e2=[](const C&a){double m=a.sum/a.n;return std::max(0.0,a.sq/a.n-m*m)/a.n;};double gap=c[0].sum/c[0].n;double o=-1;for(int k=1;k<alive;k++)o=std::max(o,c[k].sum/c[k].n+3*std::sqrt(e2(c[0])+e2(c[k])));if(gap>o)break;} // clearly best: stop early
   alive=(alive+1)/2;}
  for(auto&a:c){Line l{a.m,tnet::sigm(a.q),0.5f,a.n};if(a.n){double m=a.sum/a.n;l.win=m;l.se=a.n>1?std::sqrt(std::max(0.0,a.sq/a.n-m*m)/(a.n-1)):.5;}out.push_back(l);}
  if(sure){size_t i=0;while(i<out.size()&&!(out[i].m==fm))i++;if(i==out.size())out.push_back({fm,0,0,0});out[i].win=.999f;out[i].se=0;out[i].visits=std::max(1,out[i].visits);std::rotate(out.begin(),out.begin()+i,out.begin()+i+1);}return out;}
};
