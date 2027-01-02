// compares search settings by how much win chance the chosen move gives up against the best move known, on fixed positions
#include "../search.hpp"
#include <fstream>
#include <iterator>
#include <cstdlib>
#include <sstream>
#include <chrono>
struct D{Move m;double s=0;int n=0;double mean()const{return n?s/n:0;}};struct Pos{State s;std::vector<D> a;double best=0;};
int main(int ac,char**av){setlinebuf(stdout);std::ifstream i(av[1],std::ios::binary);std::vector<uint8_t> d((std::istreambuf_iterator<char>(i)),{});Player P;if(!P.load(d.data(),d.size()))return 1;int want=atoi(av[2]);u64 sd=atoll(av[3]);Rng r(sd);std::vector<Pos> v;
 auto deep=[&](const State&s,D&x,int N,u64 z){Rng q(z);int p=s.toMove();for(int j=0;j<N;j++){State y=s;y.determinize(p,q);y.apply(x.m);x.s+=P.roll(y,p,2);x.n++;}};
 for(int g=0;(int)v.size()<want;g++){State s;s.init(sd*1000+g);while(s.ph!=OVER&&(int)v.size()<want){int p=s.toMove();float w=P.win(s,p);if(s.ph==ACTION&&w>.12&&w<.88&&r.below(14)==0){
   Pos z;z.s=s;std::vector<Move> mv;s.moves(mv,true);for(auto&m:mv)z.a.push_back({m});auto by=[](const D&x,const D&y){return x.mean()>y.mean();};u64 k=r.next();for(auto&x:z.a)deep(s,x,12,k);std::sort(z.a.begin(),z.a.end(),by);k=r.next();for(int j=0;j<24&&j<(int)z.a.size();j++)deep(s,z.a[j],80,k);std::sort(z.a.begin(),z.a.begin()+std::min<size_t>(24,z.a.size()),by);
   k=99;for(size_t j=0;j<z.a.size();j++){z.a[j].s=z.a[j].n=0;if(j<5)deep(s,z.a[j],800,k);}v.push_back(z);}
   auto l=P.think(s,60,r.next());s.apply(l[0].m);}}
 printf("%zu positions ready\n",v.size());
 std::string line;std::ifstream cf(av[4]);while(std::getline(cf,line)){std::istringstream is(line);int N;is>>N>>P.K>>P.depth>>P.wide>>P.first>>P.n0>>P.n1>>P.n0w>>P.n1w;double loss=0,l2=0;int bad=0;auto t0=std::chrono::steady_clock::now();double tm=0;
  for(auto&z:v){t0=std::chrono::steady_clock::now();auto L=P.think(z.s,N,77);tm+=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();int dp=P.depth;P.depth=2;double b=0;D*c=0;for(auto&x:z.a)if(x.m==L[0].m){if(!x.n)deep(z.s,x,800,99);c=&x;}for(auto&x:z.a)if(x.n)b=std::max(b,x.mean());z.best=b;P.depth=dp;double q=b-c->mean();loss+=q;l2+=q*q;bad+=q>.02;}
  int n=v.size();printf("%-40s loss %.4f (se %.4f) >2pts %d/%d  %.1f ms\n",line.c_str(),loss/n,sqrt((l2/n-loss/n*loss/n)/n),bad,n,1000*tm/n);}}
