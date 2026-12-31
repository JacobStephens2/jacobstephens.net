#include "bots.hpp"
#include "search.hpp"
#include <map>
#include <array>
#include <memory>
#include <fstream>
using namespace std;
static bool loadW(const char*f,Wt&w){ifstream i(f);if(!i)return false;for(double&x:w.w)i>>x;return true;}
static vector<uint8_t> slurp(const string&f){ifstream i(f,ios::binary);return vector<uint8_t>((istreambuf_iterator<char>(i)),{});}
// net:FILE = best move by evaluation; think:N:K:D:FILE = search with N playouts, K moves, D turns
struct NetBot:Bot{shared_ptr<Player> pl;int n;u64 sd;NetBot(shared_ptr<Player> p,int n_,u64 s):pl(p),n(n_),sd(s){}Move pick(const State&s){if(n<=0)return n?pl->think(s,0,sd)[0].m:pl->pol->pick(s);return pl->think(s,n,sd++*7919)[0].m;}};
static shared_ptr<Player> getP(const string&f,const string&key){static map<string,shared_ptr<Player>> m;auto&p=m[key];if(!p){p=make_shared<Player>();auto d=slurp(f);if(!p->load(d.data(),d.size())){fprintf(stderr,"cannot load %s\n",f.c_str());exit(1);}}return p;}
static unique_ptr<Bot> mk(const string&n,u64 sd){Wt h=HAND(),l=h;loadW("weights.txt",l);
 if(n=="random")return make_unique<RandomBot>(sd);if(n=="greedy")return make_unique<GreedyBot>(sd,h);if(n=="learned")return make_unique<GreedyBot>(sd,l);
 if(n.rfind("net:",0)==0)return make_unique<NetBot>(getP(n.substr(4),n),0,sd);
 if(n.rfind("ship:",0)==0)return make_unique<NetBot>(getP(n.substr(5),n),-1,sd);
 // best:N:FILE = search as shipped; think:N:K:D:n0:n1:FILE = older search without the wide first round
 {int N;char f[300];if(sscanf(n.c_str(),"best:%d:%299s",&N,f)==2)return make_unique<NetBot>(getP(f,n),N,sd);}
 {int N,D;float c;char f[300];if(sscanf(n.c_str(),"tree:%d:%d:%f:%299s",&N,&D,&c,f)==4){auto p=getP(f,n);p->depth=D;p->tree=c;return make_unique<NetBot>(p,N,sd);}}
 {int N,D;float cap;char f[300];if(sscanf(n.c_str(),"bestd:%d:%d:%f:%299s",&N,&D,&cap,f)==4){auto p=getP(f,n);p->depth=D;p->ncap=cap;return make_unique<NetBot>(p,N,sd);}}
 {int W;float a;char f[300];if(sscanf(n.c_str(),"netw:%d:%f:%299s",&W,&a,f)==3){auto p=getP(f,n);p->pol->width=W;p->pol->alpha=a;return make_unique<NetBot>(p,0,sd);}}
 {int N,K,D;float a,b;char f[300];if(sscanf(n.c_str(),"think:%d:%d:%d:%f:%f:%299s",&N,&K,&D,&a,&b,f)==6){auto p=getP(f,n);p->n0=a;p->n1=b;p->search=true;p->sized=false;p->wide=0;p->K=K;p->depth=D;return make_unique<NetBot>(p,N,sd);}}
 int K=10,N=80,d=2,c=20;if(sscanf(n.c_str(),"search:%d:%d:%d:%d",&K,&N,&d,&c)>=0)return make_unique<SearchBot>(sd,l,K,N,d,c);exit(1);}
int main(int ac,char**av){string cmd=av[1];
 if(cmd=="match"){string A=av[2],B_=av[3];int pairs=atoi(av[4]);u64 s0=atoll(av[5]);double pts=0,sumT=0,lowA=0,lowB=0;int w=0,d=0,l=0,n=0;double tA=0;long nA=0;double fp=0;double pairsq=0;
  for(int g=0;g<pairs;g++){double pp=0;for(int sw=0;sw<2;sw++){State s;s.init(s0+g);auto a=mk(A,s0*7+g*2+sw),b=mk(B_,s0*13+g*2+sw+99);int guard=0;while(s.ph!=OVER&&guard++<3000){bool ia=s.toMove()==sw;auto t0=chrono::steady_clock::now();Move m=(ia?a:b)->pick(s);if(ia){tA+=chrono::duration<double>(chrono::steady_clock::now()-t0).count();nA++;}s.apply(m);}
   if(s.ph!=OVER)fprintf(stderr,"guard\n");double r=s.result(sw);pts+=r;pp+=r;if(r>.75)w++;else if(r<.25)l++;else d++;n++;sumT+=s.turns;int q[4];s.finalSorted(sw,q);lowA+=q[0];s.finalSorted(1-sw,q);lowB+=q[0];fp+=sw==0?r:1-r;}pairsq+=pp*pp/4;
   if((g+1)%10==0||g+1==pairs){double m=pts/n,se=sqrt(max(0.0,pairsq/(g+1)-m*m)/(g+1));printf("%s vs %s: %d-%d-%d of %d = %.3f (se %.3f) turns %.1f low %.2f v %.2f firstplayer %.3f ms/dec %.1f\n",A.c_str(),B_.c_str(),w,d,l,n,m,se,sumT/n,lowA/n,lowB/n,fp/n,1000*tA/nA);fflush(stdout);}}
 }else if(cmd=="cal"){ // cal BOT games seed out.csv [BOT2 share] : BOT plays itself; stated chances against real results. BOT2 is asked in a share of positions (default BOT in all)
  auto a=mk(av[2],1);auto*nb=dynamic_cast<NetBot*>(a.get());int games=atoi(av[3]);u64 s0=atoll(av[4]);ofstream o(av[5]);unique_ptr<Bot> b2;NetBot*n2=nb;double share=1;if(ac>7){b2=mk(av[6],2);n2=dynamic_cast<NetBot*>(b2.get());share=atof(av[7]);}Rng rr(s0+5);for(int g=0;g<games;g++){State s;s.init(s0+g);struct Row{int p;float net,opp,th;int turn,tr,bag,left;};vector<Row> rs;while(s.ph!=OVER){int p=s.toMove();vector<Move> mv;s.moves(mv);Move m=mv[0];float th=-1;if(mv.size()>1){auto l=nb->pl->think(s,nb->n,s0*977+g*1000+rs.size());m=l[0].m;if(n2==nb)th=l[0].win;else if(s.ph==ACTION&&rr.u()<share)th=n2->pl->think(s,n2->n,s0*971+g*1000+rs.size())[0].win;}
    if(s.ph==ACTION)rs.push_back({p,nb->pl->win(s,p),nb->pl->win(s,1-p),th,s.turns,s.tr.count(),s.nbag(),s.left});s.apply(m);}
   for(auto&r:rs)o<<g<<','<<r.p<<','<<r.net<<','<<r.opp<<','<<r.th<<','<<s.result(r.p)<<','<<r.turn<<','<<r.tr<<','<<r.bag<<','<<r.left<<'\n';o.flush();}
 }else if(cmd=="pack"){auto n=make_unique<tnet::Net>();auto d=slurp(av[2]);if(!readNet(*n,d.data(),d.size()))return 1;auto v=packNet(*n);ofstream(av[3],ios::binary).write((char*)v.data(),v.size());printf("%zu bytes\n",v.size());
 }else if(cmd=="fit"){ // self-play then logistic regression of result on features (Newton)
  int games=atoi(av[2]);u64 s0=atoll(av[3]);double lam=30;string who=av[4];Wt w=HAND();if(who=="learned")loadW("weights.txt",w);vector<array<double,NW>> X;vector<double> Y;for(int g=0;g<games;g++){State s;s.init(s0+g);GreedyBot b(s0+g*3,w,0.08);vector<int> idx,pl;int guard=0;while(s.ph!=OVER&&guard++<3000){if(s.ph==ACTION){array<double,NW> x;phi(s,s.cur,x.data());idx.push_back(X.size());pl.push_back(s.cur);X.push_back(x);}s.apply(b.pick(s));}for(int p:pl)Y.push_back(s.result(p));}
  Wt b;memset(&b,0,sizeof b);size_t hold=X.size()*9/10;for(int it=0;it<12;it++){vector<vector<double>> H_(NW,vector<double>(NW+1,0));for(size_t i=0;i<hold;i++){double v=0;for(int j=0;j<NW;j++)v+=X[i][j]*b.w[j];double p=sig(v),u=p*(1-p)+1e-6;for(int j=0;j<NW;j++){H_[j][NW]+=(Y[i]-p)*X[i][j];for(int k=0;k<NW;k++)H_[j][k]+=u*X[i][j]*X[i][k];}}for(int j=0;j<NW;j++){H_[j][j]+=lam;H_[j][NW]-=lam*b.w[j];}
   for(int i=0;i<NW;i++){int m=i;for(int k=i;k<NW;k++)if(fabs(H_[k][i])>fabs(H_[m][i]))m=k;swap(H_[i],H_[m]);for(int k=0;k<NW;k++)if(k!=i){double f=H_[k][i]/H_[i][i];for(int j=i;j<=NW;j++)H_[k][j]-=f*H_[i][j];}}for(int i=0;i<NW;i++)b.w[i]+=H_[i][NW]/H_[i][i];}
  double ll=0;int ok=0,cal[10]={},cn[10]={};double cy[10]={};for(size_t i=hold;i<X.size();i++){double v=0;for(int j=0;j<NW;j++)v+=X[i][j]*b.w[j];double p=sig(v);ll-=Y[i]*log(p+1e-9)+(1-Y[i])*log(1-p+1e-9);ok+=(p>.5)==(Y[i]>.5);int k=min(9,(int)(p*10));cn[k]++;cy[k]+=Y[i];(void)cal;}
  size_t nh=X.size()-hold;printf("positions %zu heldout %zu logloss %.4f acc %.3f\ncalibration bin:n:actual ",X.size(),nh,ll/nh,(double)ok/nh);for(int k=0;k<10;k++)printf(" .%d:%d:%.2f",k,cn[k],cn[k]?cy[k]/cn[k]:0);puts("");ofstream o("weights.txt");for(double x:b.w)o<<x<<"\n";for(int i=0;i<NF;i++)printf("f%d %.3f %.3f\n",i,b.w[i],b.w[NF+i]);
 }}
