// The program under test. Uses the repo's search.hpp + weights.bin when present, otherwise SearchBot from the repo's bots.hpp.
#include "engine.hpp"
#include <chrono>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
#ifdef HAVE_SEARCH
#include "search.hpp"
#else
#include "bots.hpp"
#endif
struct PLine{Move m;double win=0,se=0;int visits=0;};
#ifdef HAVE_SEARCH
static Player P;
bool prog_init(const std::string&repo,std::string&name){std::ifstream f(repo+"/weights.bin",std::ios::binary);std::vector<char> b((std::istreambuf_iterator<char>(f)),{});name="Player (search.hpp, weights.bin "+std::to_string(b.size())+" bytes)";return P.load((const uint8_t*)b.data(),b.size());}
std::vector<PLine> prog_think(const State&s,int budget,u64 seed){std::vector<PLine> o;for(auto&l:P.think(s,budget,seed))o.push_back({l.m,l.win,l.se,l.visits});return o;}
double prog_win(const State&s,int p){return P.win(s,p);}
#else
static Wt w;
bool prog_init(const std::string&repo,std::string&name){w=HAND();std::ifstream f(repo+"/weights.txt");if(f)for(double&x:w.w)f>>x;name="SearchBot (bots.hpp, weights.txt)";return true;}
std::vector<PLine> prog_think(const State&s,int N,u64 seed){SearchBot b=N>=300?SearchBot(seed,w,12,N,3,20):N>=40?SearchBot(seed,w,10,N,2,20):SearchBot(seed,w,6,N,1,12);Move m=b.pick(s);std::vector<PLine> o;
 if(b.last.empty()){o.push_back({m,sig(val(s,s.toMove(),w)),0.5,0});return o;}
 for(auto&c:b.last){double q=c.sum/std::max(1,c.n),v=std::max(0.0,c.sq/std::max(1,c.n)-q*q);o.push_back({c.m,q,std::sqrt(v/std::max(1,c.n)),c.n});}return o;}
double prog_win(const State&s,int p){return s.ph==OVER?s.result(p):sig(val(s,p,w));}
#endif
