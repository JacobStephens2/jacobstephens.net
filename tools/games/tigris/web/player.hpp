// The one place that chooses who plays. When ../search.hpp exists its Player is used; until then SearchBot stands behind the same interface.
#pragma once
#include "../bots.hpp"
static const double LEARNED[NW]={
#include "weights.inc"
};
inline Wt learned(){Wt w;for(int i=0;i<NW;i++)w.w[i]=LEARNED[i];return w;}
struct Fallback{
 struct Line{Move m;float win,se;int visits;};
 bool load(const uint8_t*,size_t){return true;}
 std::vector<Line> think(const State&s,int budget,u64 seed){SearchBot b(seed,learned(),10,budget,2,20);b.pick(s);std::vector<Line> v;
  if(b.last.empty()){std::vector<Move> m;s.moves(m,false);v.push_back({m[0],win(s,s.toMove()),0,1});return v;}
  for(auto&c:b.last){double q=c.n?c.sum/c.n:0,va=c.n>1?std::max(0.0,c.sq/c.n-q*q)/(c.n-1):.25;v.push_back({c.m,(float)q,(float)std::sqrt(va),c.n});}return v;}
 float win(const State&s,int p){return s.ph==OVER?(float)s.result(p):(float)sig(val(s,p,learned()));}
};
#ifdef USE_SEARCH
#include "../search.hpp"
using Brain=Player;
// how both sides play on in the review's simulated futures, and how the position reached is judged
inline Move futureMove(Brain&b,const State&s,Rng&){return b.pol->pick(s);}
inline void lookAhead(Brain&b,bool on){b.search=on;}
#else
using Brain=Fallback;
inline void lookAhead(Brain&,bool){}
inline Move futureMove(Brain&,const State&s,Rng&q){static const Wt w=learned();return greedyPick(s,s.toMove(),w,q,20);}
#endif
