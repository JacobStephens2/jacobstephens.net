#pragma once
#include "engine.hpp"
#include <chrono>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include <cstdlib>
#include <unistd.h>
#include <sys/wait.h>
// the fixed opponents: a copy of bots.hpp made on day one, so later edits in the repo do not move the yardstick
namespace fx{
#include "../fixed/bots_frozen.hpp"
}
struct PLine{Move m;double win=0,se=0;int visits=0;};
// the program under test (prog.cpp)
bool prog_init(const std::string&repo,std::string&name);
std::vector<PLine> prog_think(const State&s,int budget,u64 seed);
double prog_win(const State&s,int p);
extern std::string SEALED;
fx::Wt fxw();
inline fx::SearchBot fxsearch(u64 sd,int N){return N>=300?fx::SearchBot(sd,fxw(),12,N,3,20):fx::SearchBot(sd,fxw(),10,N,2,20);}
inline double now(){return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();}
inline int envi(const char*k,int d){const char*v=getenv(k);return v&&*v?atoi(v):d;}
// own resampler (does not use State::determinize): opponent hand, opponent discards, bag, and the tile-draw generator
// want=-1 random; 0..3 = as many of that colour in the hidden hand as possible; 4..7 = as few as possible
inline State reshuffle(const State&s0,int p,Rng&r,int want=-1){State s=s0;int o=1-p,pool[4],n=0;for(int c=0;c<4;c++){pool[c]=s.hand[o][c]+s.disc[o][c]+s.bag[c];n+=pool[c];}
 int nh=s.hc(o),nd=0;for(int c=0;c<4;c++)nd+=s.disc[o][c];u8 h[4]={},d[4]={};
 auto rnd=[&](u8*dst,int k,int avoid){while(k>0){int m=n-(avoid>=0?pool[avoid]:0);if(m<=0){avoid=-1;m=n;}int x=r.below(m);for(int c=0;c<4;c++){if(c==avoid)continue;if(x<pool[c]){pool[c]--;n--;dst[c]++;break;}x-=pool[c];}k--;}};
 if(want>=0&&want<4){int k=std::min(nh,pool[want]);h[want]=k;pool[want]-=k;n-=k;rnd(h,nh-k,-1);}else rnd(h,nh,want>=4?want-4:-1);
 rnd(d,nd,-1);for(int c=0;c<4;c++){s.hand[o][c]=h[c];s.disc[o][c]=d[c];s.bag[c]=pool[c];}s.rng=Rng(r.next());return s;}
// portable text form of a position (field by field, so struct changes do not spoil the files)
inline std::string pack(const State&s){std::ostringstream o;auto bb=[&](const BB&b){o<<b.count();b.each([&](int c){o<<' '<<c;});o<<' ';};
 for(int k=0;k<4;k++)bb(s.tile[k]);bb(s.flip);bb(s.cat);bb(s.tr);bb(s.unif);
 auto n=[&](int x){o<<x<<' ';};for(int p=0;p<2;p++)for(int c=0;c<4;c++){n(s.lcell[p][c]);n(s.hand[p][c]);n(s.vp[p][c]);n(s.disc[p][c]);}for(int c=0;c<4;c++)n(s.bag[c]);for(int p=0;p<2;p++){n(s.cats[p]);n(s.tre[p]);}
 n(s.nmon);for(int i=0;i<s.nmon;i++){n(s.mon[i].cell);n(s.mon[i].pair);}n(s.monUsed);n(s.unifCell);n(s.unifCol);n(s.cur);n(s.left);n(s.ph);n(s.isWar);n(s.ccol);n(s.commitA);n(s.lastTile);n(s.pad);n(s.turns);return o.str();}
inline State unpack(const std::string&l){std::istringstream i(l);State s;s.init(1);auto n=[&]{int x=0;i>>x;return x;};auto bb=[&](BB&b){b=BB();int k=n();while(k--)b.set(n());};
 for(int k=0;k<4;k++)bb(s.tile[k]);bb(s.flip);bb(s.cat);bb(s.tr);bb(s.unif);
 for(int p=0;p<2;p++)for(int c=0;c<4;c++){s.lcell[p][c]=n();s.hand[p][c]=n();s.vp[p][c]=n();s.disc[p][c]=n();}for(int c=0;c<4;c++)s.bag[c]=n();for(int p=0;p<2;p++){s.cats[p]=n();s.tre[p]=n();}
 s.nmon=n();for(int k=0;k<s.nmon;k++){s.mon[k].cell=n();s.mon[k].pair=n();}s.monUsed=n();s.unifCell=n();s.unifCol=n();s.cur=n();s.left=n();s.ph=(PH)n();s.isWar=n();s.ccol=n();s.commitA=n();s.lastTile=n();s.pad=n();s.turns=n();s.rng=Rng(12345);return s;}
inline std::vector<std::string> lines(const std::string&f){std::vector<std::string> v;std::ifstream i(f);std::string l;while(std::getline(i,l))if(!l.empty())v.push_back(l);return v;}
int run_rules();int gen_leak();int run_leak();int gen_calib();int run_calib();int gen_tac();int run_tac();int run_labels();int gen_leakend();int run_match();
