// how often is the best move, by deep look-ahead over ALL legal moves, missing from the list that search tries?
#include "../search.hpp"
#include <fstream>
#include <iterator>
#include <cstdlib>
struct D{Move m;int rk[4]={};double s=0,q=0;int n=0;bool in=false,w40=false;double mean()const{return n?s/n:0;}};
int main(int ac,char**av){setlinebuf(stdout);std::ifstream i(av[1],std::ios::binary);std::vector<uint8_t> d((std::istreambuf_iterator<char>(i)),{});Player P;if(!P.load(d.data(),d.size()))return 1;int want=atoi(av[2]);u64 sd=atoll(av[3]);Rng r(sd);int n=0,out=0,out40=0,big=0,tbig=0;double loss=0,tloss=0;int ty[10]={};
 for(int g=0;n<want;g++){State s;s.init(sd*1000+g);while(s.ph!=OVER&&n<want){int p=s.toMove();float w=P.win(s,p);if(s.ph==ACTION&&w>.12&&w<.88&&r.below(12)==0){
   std::vector<Move> mv;s.moves(mv,true);std::vector<D> a(mv.size());for(size_t k=0;k<mv.size();k++)a[k].m=mv[k];
   P.think(s,0,1);for(auto&c:P.c)for(auto&x:a)if(x.m==c.m)x.in=true;int K=P.K;P.K=40;P.think(s,0,1);P.K=K;for(auto&c:P.c)for(auto&x:a)if(x.m==c.m)x.w40=true;
   {Policy&Q=*P.pol;State u=s;u.determinize(p,r);Q.mv=mv;Q.prior(u,p);Q.score(u,p);auto rank=[&](int z,auto f){std::vector<std::pair<float,int>> o;for(size_t k=0;k<mv.size();k++)o.push_back({-f(k),(int)k});std::sort(o.begin(),o.end());for(size_t k=0;k<o.size();k++)a[o[k].second].rk[z]=k+1;};
    rank(0,[&](size_t k){return Q.q[k];});rank(1,[&](size_t k){return Q.q[k]+.1f*Q.pri[k];});rank(2,[&](size_t k){return Q.q[k]+.3f*Q.pri[k];});rank(3,[&](size_t k){return Q.pri[k];});}
   auto run=[&](size_t m,int N){for(int j=0;j<N;j++){State x=s;x.determinize(p,r);for(size_t k=0;k<m;k++){State y=x;y.apply(a[k].m);a[k].s+=P.roll(y,p,2);a[k].n++;}}};auto by=[](const D&x,const D&y){return x.mean()>y.mean();};
   run(a.size(),16);std::sort(a.begin(),a.end(),by);auto e=std::stable_partition(a.begin()+20,a.end(),[](const D&x){return x.in;});size_t m=e-a.begin();run(m,120);std::sort(a.begin(),a.begin()+m,by);
   // finalists: best 4 overall, best 3 in the list, and think's own choice; judged on fresh playouts
   auto L=P.think(s,1600,7);std::vector<D> f;int no=0,ni=0;for(size_t k=0;k<m;k++){bool t=a[k].m==L[0].m;if(no<4||(a[k].in&&ni<3)||t){f.push_back(a[k]);}no++;ni+=a[k].in;}for(auto&x:f)x.s=x.n=0;a=f;run(a.size(),700);
   double bo=-1,bi=-1,tv=0;D*b=0;for(auto&x:a){if(x.mean()>bo){bo=x.mean();b=&x;}if(x.in)bi=std::max(bi,x.mean());if(x.m==L[0].m)tv=x.mean();}
   n++;printf("R %d %d %d %d %d %.3f %.3f\n",b->rk[0],b->rk[1],b->rk[2],b->rk[3],(int)mv.size(),bo,bi);loss+=bo-bi;tloss+=bo-tv;if(!b->in){out++;out40+=!b->w40;if(bo-bi>.02){big++;ty[b->m.t]++;printf("g%d t%d best %s %.3f, best in list %.3f, w40 %d\n",g,s.turns,str(b->m,&s).c_str(),bo,bi,b->w40);}}tbig+=bo-tv>.02;
   if(bo-tv>.02){double zb=0,zt=0;int N=300;for(int j=0;j<N;j++){State x=s;x.determinize(p,r);State y=x;y.apply(b->m);zb+=P.roll(y,p,999);y=x;y.apply(L[0].m);zt+=P.roll(y,p,999);}static double sb=0,st=0,eb=0,et=0;static int sn=0;sb+=bo;st+=tv;eb+=zb/N;et+=zt/N;sn++;State y=s;y.apply(b->m);
    printf("E t%d in%d ph%d %s: short %.3f to-end %.3f | think %s: short %.3f to-end %.3f || mean of %d: gap short %.3f, to-end %.3f\n",s.turns,b->in,y.ph,str(b->m,&s).c_str(),bo,zb/N,str(L[0].m,&s).c_str(),tv,zt/N,sn,(sb-st)/sn,(eb-et)/sn);}
   if(n%10==0)printf("== %d positions: best move outside list %d (outside first 40 too: %d), costing >2 points %d; mean loss from list %.4f; think 1600 mean loss %.4f, >2 points %d\n",n,out,out40,big,loss/n,tloss/n,tbig);}
   auto l=P.think(s,60,r.next());s.apply(l[0].m);}}
 for(int k=0;k<10;k++)if(ty[k])printf("type %d: %d\n",k,ty[k]);}
