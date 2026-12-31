// Player: learned evaluation (net.hpp) plus search over what the side to move cannot see.
#pragma once
#include "net.hpp"
#include <memory>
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
// weights.bin: "TNE2", sizes, then half floats; the board rows are 8-bit with one scale each. Raw training floats also load.
inline bool readNet(tnet::Net&n,const uint8_t*d,size_t len){using namespace tnet;size_t P=Net::count();float*w=n.raw();if(len==P*4){memcpy(w,d,len);return true;}
 const size_t A=(size_t)ND*H1,B=(size_t)NI*H1;if(len!=20+(P-(B-A))*2+(size_t)(NI-ND)*(H1+4)||memcmp(d,"TNE2",4))return false;uint32_t h[4];memcpy(h,d+4,16);if(h[0]!=NI||h[1]!=ND||h[2]!=H1||h[3]!=NROW)return false;d+=20;
 auto half=[&](size_t a,size_t b){for(size_t i=a;i<b;i++,d+=2){uint16_t x;memcpy(&x,d,2);w[i]=fromHalf(x);}};half(0,A);for(int r=ND;r<NI;r++){float s;memcpy(&s,d,4);d+=4;for(int j=0;j<H1;j++)n.w1[r][j]=s*(int8_t)*d++;}half(B,P);return true;}
inline std::vector<uint8_t> packNet(tnet::Net&n){using namespace tnet;std::vector<uint8_t> o;auto put=[&](const void*x,size_t k){o.insert(o.end(),(const uint8_t*)x,(const uint8_t*)x+k);};uint32_t h[4]={(uint32_t)NI,(uint32_t)ND,(uint32_t)H1,(uint32_t)NROW};put("TNE2",4);put(h,16);
 auto half=[&](size_t a,size_t b){for(size_t i=a;i<b;i++){uint16_t x=toHalf(n.raw()[i]);put(&x,2);}};half(0,(size_t)ND*H1);for(int r=ND;r<NI;r++){float m=1e-9f;for(float x:n.w1[r])m=std::max(m,std::fabs(x));float s=m/127;put(&s,4);for(float x:n.w1[r]){int8_t q=(int8_t)std::lround(x/s);put(&q,1);}}half((size_t)NI*H1,Net::count());return o;}
struct Player{
 bool search=true;
 struct Line{Move m;float win;float se;int visits;};
 std::unique_ptr<tnet::Net> own;const tnet::Net*net=nullptr;std::unique_ptr<Policy> pol;bool quickRoot=false,early=true;int K=12,depth=2;bool sized=true;float n0=5,n1=3; // n0: weight in playouts of the evaluation's own judgement; n1: how fast the chooser's say fades
 bool load(const uint8_t*data,size_t n){own=std::make_unique<tnet::Net>();net=nullptr;if(!readNet(*own,data,n)){own.reset();return false;}attach(own.get());return true;}
 void attach(const tnet::Net*n){net=n;pol=std::make_unique<Policy>(n);}
 float win(const State&s,int p){if(s.ph==OVER)return s.result(p);return tnet::sigm(net->logit(s,p,s.hand[p]));}
 // play on with the evaluation's own choices for some turns, then judge from p's side
 float roll(State s,int p,int d){int end=s.turns+d,g=0;while(s.ph!=OVER&&(s.turns<end||s.ph!=ACTION)&&g++<200)s.apply(pol->pick(s));return win(s,p);}
 struct C{Move m;float q=0,pr=0;double sum=0,sq=0;int n=0;float S=0;};
 std::vector<C> c; // candidates of the last search, best first
 // Search: score every legal move with the evaluation; give a wide list (picked by evaluation and chooser together, by either alone,
 // and in training some at random) a few playouts each; then halve the list again and again. All moves in a round meet the same hidden tiles.
 int wide=48,first=4,dice=0;float n0w=3,n1w=2; // with sized set, K, wide and first follow the budget
 std::vector<Line> think(const State&s0,int budget,u64 seed){std::vector<Line> out;c.clear();if(s0.ph==OVER)return out;int p=s0.toMove();Rng r(seed);State s=s0;s.determinize(p,r);Policy&P=*pol;if(sized){K=budget<300?8:budget<1000?12:20;wide=std::min(100,budget/13);first=budget<300?2:budget<1000?3:4;}
  if(quickRoot)fastMoves(s,P.mv);else s.moves(P.mv,true);if(P.mv.size()>1&&s.ph==ACTION)P.prior(s,p);else P.pri.assign(P.mv.size(),0);P.score(s,p);for(size_t i=0;i<P.mv.size();i++)c.push_back({P.mv[i],P.q[i],P.pri[i]});
  float mp=-1e9;for(auto&a:c)mp=std::max(mp,a.pr);
  auto judge=[&](C&a,float w0,float w1){double m=(a.sum+w0*tnet::sigm(a.q))/(a.n+w0);m=std::min(.999,std::max(.001,m));a.S=std::log(m/(1-m))+P.alpha*(a.pr-mp)*w1/(w1+a.n);};auto by=[](const C&a,const C&b){return a.S>b.S;};
  for(auto&a:c)judge(a,n0,n1);std::stable_sort(c.begin(),c.end(),by);bool go=search&&budget>0&&c.size()>1;
  auto round=[&](int m,int each){for(int j=0;j<each;j++){State x=s;x.determinize(p,r);for(int k=0;k<m;k++){State y=x;y.apply(c[k].m);double z=roll(y,p,depth);c[k].sum+=z;c[k].sq+=z*z;c[k].n++;}}};
  int M=wide;if(go&&M>K&&(int)c.size()>K&&budget>=M*first*2&&s.ph==ACTION){int m=std::min((int)c.size(),M),h=std::min(m,std::max(K,M/2));size_t rest=c.size();auto pull=[&](auto better){int z=h;for(size_t i=h;i<rest;i++)if(better(c[i],c[z]))z=i;std::swap(c[h],c[z]);h++;};
    int d=dice;for(int i=0;h<m;i++){if(d>0){d--;std::swap(c[h],c[h+r.below(rest-h)]);h++;}else if(i&1)pull([](const C&a,const C&b){return a.pr>b.pr;});else pull([](const C&a,const C&b){return a.q>b.q;});}
    round(m,first);budget-=m*first;for(int i=0;i<m;i++)judge(c[i],n0w,n1w);std::stable_sort(c.begin(),c.begin()+m,by);}
  if((int)c.size()>K)c.resize(K);
  int alive=c.size(),rounds=0;for(int a=alive;a>1;a=(a+1)/2)rounds++;
  if(go)for(int i=0;i<rounds;i++){round(alive,std::max(1,budget/rounds/alive));
   for(int k=0;k<alive;k++)judge(c[k],n0,n1);std::stable_sort(c.begin(),c.begin()+alive,by);
   if(early&&alive>1&&c[0].n>=60){auto e2=[](const C&a){double m=a.sum/a.n;return std::max(0.0,a.sq/a.n-m*m)/a.n;};double gap=c[0].sum/c[0].n;double o=-1;for(int k=1;k<alive;k++)o=std::max(o,c[k].sum/c[k].n+3*std::sqrt(e2(c[0])+e2(c[k])));if(gap>o)break;} // clearly best: stop early
   alive=(alive+1)/2;}
  for(auto&a:c){Line l{a.m,tnet::sigm(a.q),0.5f,a.n};if(a.n){double m=a.sum/a.n;l.win=m;l.se=a.n>1?std::sqrt(std::max(0.0,a.sq/a.n-m*m)/(a.n-1)):.5;}out.push_back(l);}return out;}
};
