// Plays games on engine.hpp and prints every decision for compare.py, which replays them on oracle.py.
//   g++ -O2 -std=c++20 -o /tmp/diff diff.cpp && /tmp/diff PLAYERS FIRST_SEED GAMES STYLE | python3 compare.py
// STYLE: random (a random kind of move, then a random one of that kind)
//        greedy (the best next position by a simple score, with one random move in ten)
//        dense  (wild, from a made-up crowded middle game with a short bag, so rare cases come up often)
//        wild   (random, but it seeks wars, monuments and treasures: joins, squares, conflicts, no catastrophes at first)
#include "../engine.hpp"
#include <iostream>
#include <sstream>
using namespace std;
static const char*L="rbgk";

template<class S> constexpr int players(){return sizeof(S::hand)/4;}
template<class S> string js(const Move&m,const S&s){ostringstream o;auto c=[&](int i){return string("\"")+L[i]+"\"";};int a=m.a,b=m.b;
 switch(m.t){case TILE:o<<"[\"tile\","<<c(a)<<","<<b<<"]";break;case LEADER:o<<"[\"leader\","<<c(a)<<","<<b<<"]";break;
  case WITHDRAW:o<<"[\"withdraw\","<<c(a)<<"]";break;case CATA:o<<"[\"cat\","<<a<<"]";break;
  case SWAP:o<<"[\"swap\","<<a<<","<<b<<","<<(int)m.c<<","<<(int)m.d<<"]";break;case COMMIT:o<<"[\"support\","<<a<<"]";break;
  case WARCOL:o<<"[\"war\","<<c(a)<<"]";break;case MONUMENT:o<<"[\"monument\","<<a<<","<<c(PAIR[b][0])<<","<<c(PAIR[b][1])<<"]";break;
  case NOMON:o<<(s.ph==ACTION?"[\"pass\"]":"[\"nomonument\"]");break;default:o<<"[\"keep\","<<a<<"]";}return o.str();}

template<class S> void state(ostream&o,const S&s){const int P=players<S>();static const char*PN[]={"action","attack","defend","order","monument","treasure","over"};
 o<<"{\"phase\":\""<<PN[s.ph]<<"\",\"turn\":"<<(int)s.cur<<",\"who\":"<<(s.ph==OVER?-1:s.toMove())<<",\"left\":"<<(int)s.left<<",\"board\":\"";
 for(int c=0;c<N;c++){char k='.';int n=0;for(int i=0;i<4;i++)if(s.tile[i].has(c))k=L[i],n++;if(s.flip.has(c))k='F',n++;if(s.cat.has(c))k='X',n++;if(s.unif.has(c))k=L[s.unifCol],n++;o<<(n>1?'!':k);}
 o<<"\",\"gold\":[";bool f=false;s.tr.each([&](int c){o<<(f?",":"")<<c;f=true;});
 o<<"],\"lead\":{";for(int c=0;c<4;c++){o<<(c?",\"":"\"")<<L[c]<<"\":[";for(int p=0;p<P;p++)o<<(p?",":"")<<(s.on(p,c)?(int)s.lcell[p][c]:-1);o<<"]";}
 auto four=[&](const u8*h){o<<"[";for(int c=0;c<4;c++)o<<(c?",":"")<<(int)h[c];o<<"]";};
 o<<"},\"hand\":[";for(int p=0;p<P;p++){if(p)o<<",";four(s.hand[p]);}o<<"],\"bag\":";four(s.bag);
 o<<",\"cats\":[";for(int p=0;p<P;p++)o<<(p?",":"")<<(int)s.cats[p];
 o<<"],\"pts\":[";for(int p=0;p<P;p++){o<<(p?",[":"[");for(int c=0;c<4;c++)o<<(int)s.vp[p][c]<<",";o<<(int)s.tre[p]<<"]";}
 o<<"],\"mon\":[";for(int i=0;i<s.nmon;i++)o<<(i?",[":"[")<<(int)s.mon[i].cell<<",\""<<L[PAIR[s.mon[i].pair][0]]<<"\",\""<<L[PAIR[s.mon[i].pair][1]]<<"\"]";
 o<<"]";if(s.ph==ATT||s.ph==DEF)o<<",\"war\":"<<(s.isWar?"true":"false")<<",\"color\":\""<<L[s.ccol]<<"\"";
 if(s.ph==OVER){o<<",\"score\":[";for(int p=0;p<P;p++){int q[4];s.finalSorted(p,q);o<<(p?",[":"[")<<q[0]<<","<<q[1]<<","<<q[2]<<","<<q[3]<<"]";}o<<"],\"result\":[";for(int p=0;p<P;p++)o<<(p?",":"")<<s.result(p);o<<"]";}
 o<<"}";}

template<class S> double worth(const S&s,int p){int q[4];s.finalSorted(p,q);double v=4*q[0]+2*q[1]+q[2]+.5*q[3];
 for(int c=0;c<4;c++)if(s.on(p,c))v+=1.5+.2*min(6,(flood(one(s.lcell[p][c]),s.link())&s.tile[c]).count());return v;}
template<class S> Move pick(const S&s,const vector<Move>&v,const string&style,Rng&r){int p=s.toMove();
 if(style=="greedy"&&r.below(10)){double best=-1e9;Move bm=v[0];int step=v.size()>150?3:1;for(size_t i=r.below(step);i<v.size();i+=step){const Move&m=v[i];if(m.t==SWAP&&r.below(10))continue;S t=s;t.rng=Rng(1);t.apply(m);
   for(int g=0;g<12&&t.ph!=ACTION&&t.ph!=OVER;g++){vector<Move> w;t.moves(w);Move k=w[0];if(t.ph==ATT||t.ph==DEF)k=w[r.below(w.size())];if(t.ph==MON)k=w[0];t.apply(k);}
   double x=worth(t,p)+r.u()*.3-(m.t==CATA?1:0);for(int q=0;q<players<S>();q++)if(q!=p)x-=worth(t,q)/players<S>();if(x>best)best=x,bm=m;}return bm;}
 if(style!="random"&&style!="greedy"){vector<Move> join,sq,lead,rest;BB lk=s.link(),ld=s.leaders();
  if(s.ph==MON&&r.below(8))return v[0].t==NOMON?v.back():v[r.below(v.size()-1)];
  for(auto&m:v)if(m.t==TILE){BB ks[4];int n=s.adjKingdoms(m.b,lk,ld,ks);if(n==2)join.push_back(m);int c=m.b,near=(ST.nbc[c]&s.tile[m.a]).count();if(near>=2)sq.push_back(m);else if(n==1)rest.push_back(m);}else if(m.t==LEADER&&!s.on(p,m.a))lead.push_back(m);
  for(auto*l:{&lead,&join,&sq,&rest})if(!l->empty()&&r.below(2))return (*l)[r.below(l->size())];}
 vector<Move> o;bool ty[16]={};int k[16],n=0;for(auto&m:v)if(!ty[m.t]){ty[m.t]=1;k[n++]=m.t;}int t=k[r.below(n)];if(t==CATA&&r.below(4))t=k[r.below(n)];
 for(auto&m:v)if(m.t==t)o.push_back(m);return o[r.below(o.size())];}

// a crowded legal position: random tiles on fitting ground, leaders by temples, some catastrophes and points, a short bag
template<class S> void crowd(S&s,Rng&r){const int P=players<S>();int want=30+r.below(45);
 for(int i=0;i<want*3&&want;i++){int c=r.below(N),k=ST.river.has(c)?B:(const int[]){R,R,G,K}[r.below(4)];if(s.link().has(c)||s.cat.has(c)||!s.bag[k])continue;s.tile[k].set(c);s.bag[k]--;want--;}
 for(int p=0;p<P;p++)while(s.cats[p]&&r.below(3)==0){int c=r.below(N);if(s.link().has(c))continue;s.cat.set(c);s.cats[p]--;}
 for(int i=0;i<P*40;i++){int p=r.below(P),k=r.below(4),c=r.below(N);if(s.on(p,k)||!s.canLeader(p,k,c))continue;s.lcell[p][k]=c;BB reg=flood(one(c),s.link());bool bad=false;
  for(int q=0;q<P;q++)bad|=q!=p&&s.on(q,k)&&reg.has(s.lcell[q][k]);int q;BB o;if(bad||s.treasureNeed(q,o))s.lcell[p][k]=255;}
 for(int p=0;p<P;p++)for(int k=0;k<4;k++)s.vp[p][k]=r.below(12);int out=r.below(s.nbag());while(out--){int k=r.below(4);if(s.bag[k])s.bag[k]--;}
 s.cur=r.below(P);s.left=1+r.below(2);}
template<class S> int run(long first,long games,const string&style){
 for(long g=first;g<first+games;g++){S s;s.init(g);Rng r(g*31+7);if(style=="dense")crowd(s,r);cout<<"{\"game\":"<<g<<",\"np\":"<<players<S>()<<",\"style\":\""<<style<<"\",\"state\":";state(cout,s);cout<<"}\n";
  int guard=0;while(s.ph!=OVER&&guard++<6000){vector<Move> v;s.moves(v);cout<<"{\"moves\":[";for(size_t i=0;i<v.size();i++)cout<<(i?",":"")<<js(v[i],s);cout<<"]";
   if(v.empty()){cout<<"}\n";break;}Move m=pick(s,v,style,r);cout<<",\"move\":"<<js(m,s);s.apply(m);cout<<",\"state\":";state(cout,s);cout<<"}\n";}
  if(guard>=6000)cerr<<"game "<<g<<" did not end\n";}return 0;}

int main(int ac,char**av){if(ac<5){cerr<<"usage: diff PLAYERS FIRST_SEED GAMES STYLE\n";return 2;}int np=atoi(av[1]);long a=atol(av[2]),n=atol(av[3]);string st=av[4];
#ifdef TIGRIS_PLAYERS_TEMPLATE
 if(np==3)return run<StateT<3>>(a,n,st);if(np==4)return run<StateT<4>>(a,n,st);
#endif
 if(np!=2){cerr<<"this engine plays 2 only\n";return 2;}return run<State>(a,n,st);}
