// hidden information test: shuffling what the mover cannot see must not change think(), win() or the net's pick
#include "../search.hpp"
#include <fstream>
#include <iterator>
int main(int ac,char**av){std::ifstream i(av[1],std::ios::binary);std::vector<uint8_t> d((std::istreambuf_iterator<char>(i)),{});Player P;if(!P.load(d.data(),d.size()))return 1;Rng r(3);int n=0,bad=0;
 for(int g=0;g<12;g++){State s;s.init(g+800);while(s.ph!=OVER){int p=s.toMove();if(r.below(6)==0){State t=s;t.determinize(p,r);auto a=P.think(s,60,n+1),b=P.think(t,60,n+1);bool ok=a.size()==b.size()&&P.win(s,p)==P.win(t,p);for(size_t k=0;ok&&k<a.size();k++)ok=a[k].m==b[k].m&&a[k].win==b[k].win&&a[k].visits==b[k].visits;n++;bad+=!ok;}
   State u=s;u.determinize(p,r);Move m=P.pol->pick(s),m2=P.pol->pick(u);if(!(m==m2))bad++;s.apply(m);}}
 printf("%d positions, %d differ after shuffling hidden tiles\n",n,bad);return bad>0;}
