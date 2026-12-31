#pragma once
#include "engine.hpp"
#include <chrono>
const int NF=17,NW=2*NF;
// features from p's own side only; differenced later
inline void side(const State&s,int p,const BB*regs,const BB&lk,float*f){
 memset(f,0,NF*sizeof(float));int q[4];s.finalSorted(p,q);for(int i=0;i<4;i++)f[i]=q[i];
 int lo=q[0];int mn=99;for(int c=0;c<4;c++)mn=std::min(mn,(int)s.vp[p][c]);(void)lo;
 for(int c=0;c<4;c++)if(s.on(p,c)){const BB&r=regs[c];f[4]+=1;bool need=s.vp[p][c]<=mn+1;if(need)f[5]+=1;
  int st=(r&s.tile[c]).count();f[6]+=std::min(st,6);if(need)f[7]+=std::min(st,6);
  int t=s.temples(s.lcell[p][c]);f[8]+=std::min(t,3);if(t==1)f[9]+=1;
  for(int i=0;i<s.nmon;i++)if((PAIR[s.mon[i].pair][0]==c||PAIR[s.mon[i].pair][1]==c)&&r.has(s.mon[i].cell)){f[10]+=1;if(need)f[11]+=1;}
  if(c==G)f[12]+=(nb(r)&nb(s.tr)).any()?1:0;
 }
 f[13]=std::min<int>(s.hand[p][R],3);int kinds=0;for(int c=0;c<4;c++)kinds+=s.hand[p][c]>0;f[14]=kinds;f[15]=s.cats[p];
 f[16]=(s.toMove()==p&&s.ph==ACTION)?s.left:0;}
inline double prog(const State&s){return std::max((10-s.tr.count())/8.0,1-s.nbag()/131.0);}
inline void phi(const State&s,int p,double*x){BB lk=s.link();BB regs[2][4];BB ks[8];int nk=0;for(int q=0;q<2;q++)for(int c=0;c<4;c++)if(s.on(q,c)){int i=0;for(;i<nk;i++)if(ks[i].has(s.lcell[q][c]))break;if(i==nk)ks[nk++]=flood(one(s.lcell[q][c]),lk);regs[q][c]=ks[i];}
 float a[NF],b[NF];side(s,p,regs[p],lk,a);side(s,1-p,regs[1-p],lk,b);double g=prog(s);for(int i=0;i<NF;i++){x[i]=a[i]-b[i];x[NF+i]=x[i]*g;}}
struct Wt{double w[NW];};
inline Wt HAND(){Wt k;memset(&k,0,sizeof k);double h[NF]={.45,.2,.08,.03,.25,.1,.04,.05,.08,-.08,.3,.2,.1,.05,.08,.05,.1};for(int i=0;i<NF;i++)k.w[i]=h[i];for(int i=0;i<4;i++)k.w[NF+i]=h[i];return k;}
inline double val(const State&s,int p,const Wt&w){if(s.ph==OVER){double r=s.result(p);return r>.75?30:r<.25?-30:0;}double x[NW];phi(s,p,x);double v=0;for(int i=0;i<NW;i++)v+=x[i]*w.w[i];return v;}
inline double sig(double v){return 1/(1+std::exp(-v));}
// default handling of conflict support, etc. Uses only what the acting player knows.
inline Move quick(const State&s){int p=s.toMove();
 if(s.ph==ATT||s.ph==DEF){int c=s.isWar?s.ccol:R,a=s.cur,d=1-a;int A=s.base(a),D=s.base(d),h=s.hand[p][c];
  if(s.ph==DEF){int n=A+s.commitA-D;return{COMMIT,(u8)(n<=0?0:n<=h?n:0)};}
  int exp=1;int n=D+exp+1-A;if(n<=0)return{COMMIT,0};if(n<=h)return{COMMIT,(u8)n};if(D+1-A<=h)return{COMMIT,(u8)h};return{COMMIT,0};}
 std::vector<Move> v;s.moves(v);return v[0];}
inline Move greedyPick(const State&s0,int p,const Wt&w,Rng&r,int cap);
inline void settle(State&s,int root){int g=0;while(s.ph!=ACTION&&s.ph!=OVER&&g++<20)s.apply(quick(s));(void)root;}
inline double score1(const State&s,const Move&m,int p,const Wt&w){State t=s;t.apply(m);settle(t,p);return val(t,p,w)+(m.t==CATA?-0.15:0);}
// s0 must already be determinized for p
inline Move greedyPick(const State&s,int p,const Wt&w,Rng&r,int cap){
 if(s.ph==ATT||s.ph==DEF)return quick(s);
 static thread_local std::vector<Move> v;std::vector<Move> mv;s.moves(mv,false);
 if(cap&&(int)mv.size()>cap){for(int i=0;i<cap;i++)std::swap(mv[i],mv[i+r.below(mv.size()-i)]);mv.resize(cap);}
 double best=-1e9;Move bm=mv[0];for(auto&m:mv){double q=score1(s,m,p,w)+1e-6*r.u();if(q>best){best=q;bm=m;}}return bm;}
struct Cand{Move m;double sum=0;int n=0;double q=0;double sq=0;};
struct Bot{virtual Move pick(const State&s)=0;virtual~Bot(){}};
struct RandomBot:Bot{Rng r;RandomBot(u64 x):r(x){}Move pick(const State&s){std::vector<Move> v;s.moves(v);bool ty[10]={};int k[10],n=0;for(auto&m:v)if(!ty[m.t]){ty[m.t]=1;k[n++]=m.t;}int t=k[r.below(n)];/* random kind, then random move of that kind */std::vector<Move> o;for(auto&m:v)if(m.t==t)o.push_back(m);return o[r.below(o.size())];}};
struct GreedyBot:Bot{Rng r;Wt w;double eps;GreedyBot(u64 x,Wt k,double e=0):r(x),w(k),eps(e){}Move pick(const State&s0){State s=s0;int p=s.toMove();s.determinize(p,r);if(eps>0&&r.u()<eps){std::vector<Move> v;s.moves(v,false);return v[r.below(v.size())];}return greedyPick(s,p,w,r,0);}};
struct SearchBot:Bot{Rng r;Wt w;int K,N,depth,cap;std::vector<Cand> last;SearchBot(u64 x,Wt k,int K_,int N_,int d,int c):r(x),w(k),K(K_),N(N_),depth(d),cap(c){}
 double roll(State s,int p,Rng&q){int end=s.turns+depth;int g=0;while(s.ph!=OVER&&(s.turns<end||s.ph!=ACTION)&&g++<200){Move m=greedyPick(s,s.toMove(),w,q,cap);s.apply(m);}return s.ph==OVER?s.result(p):sig(val(s,p,w));}
 Move pick(const State&s0){int p=s0.toMove();std::vector<Move> v;s0.moves(v,false);last.clear();if(v.size()==1)return v[0];
  State d[3];for(auto&x:d){x=s0;x.determinize(p,r);}
  for(auto&m:v){Cand c;c.m=m;if(s0.ph==ACTION){for(auto&x:d)c.q+=score1(x,m,p,w)/3;}last.push_back(c);}
  std::sort(last.begin(),last.end(),[](const Cand&a,const Cand&b){return a.q>b.q;});if((int)last.size()>K)last.resize(K);
  int alive=last.size();int rounds=0;for(int a=alive;a>1;a=(a+1)/2)rounds++;int per=N/std::max(1,rounds);
  for(int i=0;i<rounds;i++){int each=std::max(2,per/alive);for(int j=0;j<each;j++){State x=s0;x.determinize(p,r);u64 sd=r.next();for(int k=0;k<alive;k++){State y=x;y.apply(last[k].m);Rng q(sd);double z=roll(y,p,q);last[k].sum+=z;last[k].sq+=z*z;last[k].n++;}}
   std::sort(last.begin(),last.begin()+alive,[](const Cand&a,const Cand&b){return a.sum/a.n>b.sum/b.n;});alive=(alive+1)/2;}
  return last[0].m;}};
