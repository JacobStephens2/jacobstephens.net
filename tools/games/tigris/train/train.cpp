// Self-play training of net.hpp by temporal differences. Usage: train out.f32 seconds threads seed [start.f32] [lr] [lambda]
#include "../bots.hpp"
#include "../search.hpp"
#include <thread>
#include <mutex>
#include <atomic>
#include <array>
#include <memory>
using namespace std;using namespace tnet;
struct Sample{State s;u8 h[4];u8 p;float y,mg;};
struct PSample{State s;vector<float> q;};
struct Seq{vector<Sample> x;vector<float> v;vector<char> mx;vector<pair<int,float>> cut;}; // cut: a random move was played here, earlier positions learn from the value before it; mx: the value was the best of many, so it leans high and is not taught from
static double now(){return chrono::duration<double>(chrono::steady_clock::now().time_since_epoch()).count();}
static double evalCal[2][10],evalN[10],evalLL,evalCnt;static mutex mtx;

static void play(const Net*n,u64 seed,double lam,double eps,int per,vector<Sample>&out,vector<PSample>&pout,double full,bool boot,bool measure){
 State s;s.init(seed);Rng r(seed*77+5);unique_ptr<Policy> P;static thread_local unique_ptr<Policy> TP;if(!TP||TP->n!=n)TP=make_unique<Policy>(n);Policy&po=*TP;
 GreedyBot gb(seed*3+1,HAND(),.1);Seq q[2];int guard=0;State t;u8 k[4];
 while(s.ph!=OVER&&guard++<3000){int p=s.toMove();Move m;float v=0;
  if(boot)m=gb.pick(s);else{bool fu=s.ph==ACTION&&r.u()<full;int i=po.best(s,fu);if(fu)pout.push_back({s,po.q});if(po.mv.size()>1&&r.u()<eps){float T=r.u()<.2?1.0f:.25f;float mx=po.q[i];double tot=0;for(float x:po.q)tot+=exp((x-mx)/T);double u=r.u()*tot;for(size_t j=0;j<po.q.size();j++){u-=exp((po.q[j]-mx)/T);if(u<=0){i=j;break;}}}m=po.mv[i];v=po.mv.size()>1?sigm(po.q[i]):-1;
   if(s.ph==ACTION&&r.u()<.05){float w=v;fastMoves(s,po.mv);double u=r.u();int ty=u<.5?TILE:u<.85?LEADER:u<.9?CATA:u<.95?SWAP:WITHDRAW;static thread_local vector<Move> tm;tm.clear();for(auto&a:po.mv)if(a.t==ty)tm.push_back(a);if(!tm.empty()){m=tm[r.below(tm.size())];q[p].cut.push_back({(int)q[p].x.size()+(s.left==2),w});q[1-p].cut.push_back({(int)q[1-p].x.size(),sigm(n->logit(s,1-p,s.hand[1-p]))});v=sigm(n->logit((after(s,m,p,t,k),t),p,k));if(t.ph==OVER)v=-1;}}}
  auto add=[&](const State&a,int w,const u8*h,float val){Sample z;z.s=a;memcpy(z.h,h,4);z.p=w;q[w].x.push_back(z);q[w].v.push_back(boot?0:val>=0?val:sigm(n->logit(a,w,h)));q[w].mx.push_back(val>=0);};
  if(s.ph==ACTION&&s.left==2)add(s,p,s.hand[p],-1);
  after(s,m,p,t,k);if(t.ph!=OVER){add(t,p,k,v);add(t,1-p,t.hand[1-p],-1);}s=t;}
 if(s.ph!=OVER)return;int f[2][4];s.finalSorted(0,f[0]);s.finalSorted(1,f[1]);
 for(int w=0;w<2;w++){float z=s.result(w),mg=max(-2.f,min(2.f,(f[w][0]-f[1-w][0])/4.f));float G=z;int T=q[w].x.size();for(int i=T-1;i>=0;i--){while(!q[w].cut.empty()&&q[w].cut.back().first>i){G=q[w].cut.back().second;q[w].cut.pop_back();}q[w].x[i].mg=mg;q[w].x[i].y=G;if(!q[w].mx[i])G=lam*G+(1-lam)*q[w].v[i];}
  if(measure){lock_guard<mutex> g(mtx);for(int i=0;i<T;i++){float v=q[w].v[i];int b=min(9,(int)(v*10));evalN[b]++;evalCal[0][b]+=v;evalCal[1][b]+=z;evalLL-=z*log(v+1e-7)+(1-z)*log(1-v+1e-7);evalCnt++;}}
  for(int i=0;i<per/2&&T;i++)out.push_back(q[w].x[r.below(T)]);}}
// games played with search: its win chances and its ranking of moves are the teaching signal
static void playX(const Net*n,u64 seed,int N,vector<Sample>&out,vector<PSample>&pout){
 State s;s.init(seed);Rng r(seed*91+7);static thread_local unique_ptr<Player> TP;if(!TP||TP->net!=n){TP=make_unique<Player>();TP->attach(n);TP->quickRoot=true;TP->sized=false;TP->K=6;TP->depth=2;TP->wide=32;TP->first=2;TP->dice=6;}Player&P=*TP;Seq q[2];int guard=0;State t;u8 k[4];vector<Move> fm;
 while(s.ph!=OVER&&guard++<3000){int p=s.toMove();fastMoves(s,fm);Move m=fm[0];float v=-1;
  if(fm.size()>1){P.think(s,N,r.next());int i=0;if(r.u()<.12){double tot=0;for(auto&c:P.c)tot+=exp((c.S-P.c[0].S)/.3);double u=r.u()*tot;for(size_t j=0;j<P.c.size();j++){u-=exp((P.c[j].S-P.c[0].S)/.3);if(u<=0){i=j;break;}}}
   auto&c=P.c[i];m=c.m;auto val=[&](const Player::C&c){return (float)((c.sum+8*sigm(c.q))/(c.n+8));};v=val(c);
   if(s.ph==ACTION){PSample z{s,vector<float>(fm.size(),-40)};for(auto&c:P.c)for(size_t j=0;j<fm.size();j++)if(fm[j]==c.m){z.q[j]=c.S;break;}pout.push_back(z);
    Sample y;y.s=s;memcpy(y.h,s.hand[p],4);y.p=p;q[p].x.push_back(y);q[p].v.push_back(val(P.c[0]));}}
  after(s,m,p,t,k);if(t.ph!=OVER){Sample z;z.s=t;memcpy(z.h,k,4);z.p=p;q[p].x.push_back(z);q[p].v.push_back(v);memcpy(z.h,t.hand[1-p],4);z.p=1-p;q[1-p].x.push_back(z);q[1-p].v.push_back(-1);}s=t;}
 if(s.ph!=OVER)return;int f[2][4];s.finalSorted(0,f[0]);s.finalSorted(1,f[1]);
 for(int w=0;w<2;w++){float G=s.result(w),mg=max(-2.f,min(2.f,(f[w][0]-f[1-w][0])/4.f));for(int i=(int)q[w].x.size()-1;i>=0;i--){auto&a=q[w].x[i];float v=q[w].v[i];a.mg=mg;a.y=v<0?G:.5f*(G+v);if(v>=0)G=.93f*G+.07f*v;out.push_back(a);}}}
struct Trainer{unique_ptr<Net> n,m,v,avg;vector<unique_ptr<Net>> g;int nt;long step=0;
 Trainer(int nt_):nt(nt_){auto z=[&](){auto p=make_unique<Net>();memset(p.get(),0,sizeof(Net));return p;};n=z();m=z();v=z();avg=z();for(int i=0;i<nt;i++)g.push_back(z());
  Rng r(9);auto gs=[&]{return sqrt(-2*log(r.u()+1e-12))*cos(6.2831853*r.u());};for(int i=0;i<NI;i++)for(int j=0;j<H1;j++)n->w1[i][j]=gs()*(i<ND?.08:.005);for(auto&a:n->w2)for(float&x:a)x=gs()*.1;for(auto&a:n->w3)for(float&x:a)x=gs()*.25;for(auto&a:n->w4)for(float&x:a)x=gs()*.1;initP();}
 void initP(){Rng r(19);auto gs=[&]{return sqrt(-2*log(r.u()+1e-12))*cos(6.2831853*r.u());};for(auto&a:n->w5)for(float&x:a)x=gs()*.1;for(int i=0;i<HP;i++)n->b5[i]=0;for(auto&a:n->pr)for(float&x:a)x=gs()*.02;for(float&x:n->pb)x=0;for(auto&a:n->er)for(float&x:a)x=gs()*.1;for(auto&a:n->ea)for(float&x:a)x=gs()*.05;for(int j=0;j<HE;j++){n->eb[j]=.1;n->eu[j]=gs()*.2;}}
 double work(const Sample&s,Net&G){Feat f;features(s.s,s.p,s.h,f);Net::Tape t;n->forward(f,t);float p=sigm(t.out[0]);float e[2]={p-s.y,.3f*(t.out[1]-s.mg)};
  float d3[H3]={},d2[H2]={};alignas(64) float d1[H1];
  for(int k=0;k<NO;k++){G.b4[k]+=e[k];for(int i=0;i<H3;i++){G.w4[i][k]+=e[k]*t.a3[i];d3[i]+=e[k]*n->w4[i][k];}}
  for(int i=0;i<H3;i++){if(t.a3[i]<=0)d3[i]=0;G.b3[i]+=d3[i];}
  for(int i=0;i<H2;i++){float x=0;for(int j=0;j<H3;j++){G.w3[i][j]+=t.a2[i]*d3[j];x+=n->w3[i][j]*d3[j];}d2[i]=t.a2[i]>0?x:0;G.b2[i]+=d2[i];}
  for(int i=0;i<H1;i++){float a=t.a1[i];if(a<=0){d1[i]=0;continue;}float x=0;for(int j=0;j<H2;j++){G.w2[i][j]+=a*d2[j];x+=n->w2[i][j]*d2[j];}d1[i]=x;}
  Net::axpy(G.b1,d1,1);for(int i=0;i<f.n;i++)Net::axpy(G.w1[f.idx[i]],d1,f.val[i]);
  return -(s.y*log(p+1e-7)+(1-s.y)*log(1-p+1e-7));}
 // move chooser: cross-entropy against the evaluation's own ranking of all moves
 double workP(const PSample&s,Net&G,double&hit){int p=s.s.toMove();static thread_local vector<Move> mv;fastMoves(s.s,mv);if(mv.size()!=s.q.size())return 0;Feat f;features(s.s,p,s.s.hand[p],f);alignas(64) float a[H1],h[HP],dh[HP]={},d1[H1];n->first(f,a);Net::relu(a,H1);n->chooser(a,h);
  MoveFacts mf(s.s,p);static thread_local vector<Rows> rs;static thread_local vector<float> l,y,ex;float eb0[HE],deb[HE]={};n->ebase(h,eb0);size_t M=mv.size();rs.resize(M);l.resize(M);y.resize(M);ex.resize(M*HE);float loc[NROW-LT],gl[NROW-LT]={};for(int i=LT;i<NROW;i++)loc[i-LT]=n->row(h,i);
  float ml=-1e9,mq=-1e9;size_t bq=0;for(size_t i=0;i<M;i++){mf.rows(mv[i],rs[i]);float x=n->joint(rs[i],eb0,&ex[i*HE]);for(int j=0;j<rs[i].n;j++){int r=rs[i].r[j];x+=r>=LT?loc[r-LT]:n->row(h,r);}l[i]=x;ml=max(ml,x);if(s.q[i]>mq){mq=s.q[i];bq=i;}}
  double sl=0,sq=0;for(size_t i=0;i<M;i++){y[i]=exp((s.q[i]-mq)/.12f);sq+=y[i];sl+=exp(l[i]-ml);}double L=0;int above=0;
  auto rowg=[&](int r,float e){G.pb[r]+=e;for(int j=0;j<HP;j++){G.pr[r][j]+=e*h[j];dh[j]+=e*n->pr[r][j];}};
  for(size_t i=0;i<M;i++){above+=l[i]>l[bq];float yy=y[i]/sq,pp=exp(l[i]-ml)/sl;if(yy>1e-6)L-=yy*(log(pp+1e-12)-log(yy));float e=.5f*(pp-yy);if(fabsf(e)<1e-6f)continue;float de[HE];const float*xx=&ex[i*HE];for(int j=0;j<HE;j++){G.eu[j]+=e*xx[j];de[j]=xx[j]>0?e*n->eu[j]:0;deb[j]+=de[j];}for(int j=0;j<rs[i].n;j++){float*w=G.er[rs[i].r[j]];for(int a=0;a<HE;a++)w[a]+=de[a];}
   for(int j=0;j<rs[i].n;j++){int r=rs[i].r[j];if(r>=LT)gl[r-LT]+=e;else rowg(r,e);}}
  for(int i=LT;i<NROW;i++)if(gl[i-LT]!=0)rowg(i,gl[i-LT]);hit+=above<12;for(int j=0;j<HE;j++)G.eb[j]+=deb[j];for(int i=0;i<HP;i++)for(int j=0;j<HE;j++){G.ea[i][j]+=h[i]*deb[j];dh[i]+=n->ea[i][j]*deb[j];}
  for(int j=0;j<HP;j++){if(h[j]<=0)dh[j]=0;G.b5[j]+=dh[j];}for(int i=0;i<H1;i++){if(a[i]<=0){d1[i]=0;continue;}float x=0;for(int j=0;j<HP;j++){G.w5[i][j]+=a[i]*dh[j];x+=n->w5[i][j]*dh[j];}d1[i]=x*.5f;}
  Net::axpy(G.b1,d1,1);for(int i=0;i<f.n;i++)Net::axpy(G.w1[f.idx[i]],d1,f.val[i]);return L;}
 double pl=0,ph=0;
 template<class F>void par(F f){vector<thread> th;for(int i=0;i<nt;i++)th.emplace_back(f,i);for(auto&t:th)t.join();}
 double train(const vector<Sample>&B,const vector<PSample>&PB,const vector<Sample>&BX,const vector<PSample>&PX,double fx,long steps,int bs,double lr,u64 seed){vector<double> L(nt,0),Lp(nt,0),Hp(nt,0);size_t P=Net::count();
  // threads run in lock step with a spin barrier
  atomic<int> c{0};atomic<long> ep{0};auto wait=[&]{long e=ep;if(++c==nt){c=0;ep++;}else {int z=0;while(ep==e){if(++z>4000)this_thread::yield();else __builtin_ia32_pause();}}};
  par([&](int id){Rng r(seed*31+id);Net&G=*g[id];for(long k=0;k<steps;k++){for(int i=0;i<bs/nt;i++){bool x=BX.size()>20000&&r.u()<fx;L[id]+=work(x?BX[r.below(BX.size())]:B[r.below(B.size())],G);}if(PB.size()>1000)for(int i=0;i<bs/nt/8;i++){bool x=PX.size()>8000&&r.u()<.85;Lp[id]+=workP(x?PX[r.below(PX.size())]:PB[r.below(PB.size())],G,Hp[id]);}wait();
    size_t a=P*id/nt/16*16,b=id==nt-1?P:P*(id+1)/nt/16*16;long st=step+k+1;float c1=1/(1-pow(.9,st)),c2=1/(1-pow(.999,st)),lrk=lr,inv=1.f/bs;const size_t bA=(size_t)ND*H1,bB=(size_t)NI*H1;float*W=n->raw(),*M=m->raw(),*V=v->raw(),*A=avg->raw();float*Gs[16];for(int j=0;j<nt;j++)Gs[j]=g[j]->raw();
    float ad=st<2000?.99f:.9995f;for(size_t j=a;j<b;j++){float gr=0;for(int q=0;q<nt;q++){gr+=Gs[q][j];Gs[q][j]=0;}gr*=inv;M[j]=.9f*M[j]+.1f*gr;V[j]=.999f*V[j]+.001f*gr*gr;W[j]-=lrk*(j>=bA&&j<bB?.15f:1.f)*(M[j]*c1/(sqrtf(V[j]*c2)+1e-7f)+1e-3f*W[j]);A[j]=ad*A[j]+(1-ad)*W[j];}wait();}});
  step+=steps;pl=ph=0;for(int i=0;i<nt;i++){pl+=Lp[i]/(steps*(bs/nt/8)*nt);ph+=Hp[i]/(steps*(bs/nt/8)*nt);}double s=0;for(double x:L)s+=x;return s/(steps*(bs/nt*nt));}
};
// searched games are appended to a file so a stopped run can go on with them
static void dump(const string&f,const vector<Sample>&a,const vector<PSample>&b){FILE*o=fopen(f.c_str(),"ab");if(!o)return;uint32_t h[3]={0x58444154u,(uint32_t)a.size(),(uint32_t)b.size()};fwrite(h,12,1,o);fwrite(a.data(),sizeof(Sample),a.size(),o);for(auto&s:b){fwrite(&s.s,sizeof(State),1,o);uint16_t n=s.q.size(),k=0;for(float x:s.q)k+=x>-39;fwrite(&n,2,1,o);fwrite(&k,2,1,o);for(uint16_t i=0;i<n;i++)if(s.q[i]>-39){fwrite(&i,2,1,o);fwrite(&s.q[i],4,1,o);}}fclose(o);}
static void undump(const string&f,vector<Sample>&a,vector<PSample>&b){FILE*o=fopen(f.c_str(),"rb");if(!o)return;uint32_t h[3];while(fread(h,12,1,o)==1&&h[0]==0x58444154u){size_t z=a.size();a.resize(z+h[1]);if(fread(a.data()+z,sizeof(Sample),h[1],o)!=h[1]){a.resize(z);break;}bool ok=true;for(uint32_t i=0;ok&&i<h[2];i++){PSample s;uint16_t n,k;ok=fread(&s.s,sizeof(State),1,o)==1&&fread(&n,2,1,o)==1&&fread(&k,2,1,o)==1;if(!ok)break;s.q.assign(n,-40);while(k--){uint16_t j;float x;if(fread(&j,2,1,o)!=1||fread(&x,4,1,o)!=1||j>=n){ok=false;break;}s.q[j]=x;}if(ok)b.push_back(s);}if(!ok)break;}fclose(o);}
static void save(const Net&n,const string&f){FILE*o=fopen((f+".tmp").c_str(),"wb");fwrite(&n,sizeof n,1,o);fclose(o);rename((f+".tmp").c_str(),f.c_str());}
const int BS=3072;
int main(int ac,char**av){string out=av[1];double secs=atof(av[2]);int nt=atoi(av[3]);u64 seed=atoll(av[4]);string st=ac>5?av[5]:"-";double lr0=ac>6?atof(av[6]):1e-3,lam=ac>7?atof(av[7]):.95;int G=ac>8?atoi(av[8]):3000,GX=ac>9?atoi(av[9]):0,NX=ac>10?atoi(av[10]):60;double fx=ac>11?atof(av[11]):.3;string xf=ac>12?av[12]:"";vector<Sample> BX;vector<PSample> PX;long gamesX=0;if(!xf.empty()){undump(xf,BX,PX);printf("%zu searched positions, %zu searched choices loaded\n",BX.size(),PX.size());fflush(stdout);}
 bool polOld=false;int polReady=0;Trainer T(nt);bool boot=st=="-";if(!boot){FILE*f=fopen(st.c_str(),"rb");if(!f)return 1;size_t got=fread(T.n.get(),1,sizeof(Net),f);fclose(f);polOld=got<sizeof(Net);if(polOld)T.initP();*T.avg=*T.n;}
 vector<Sample> B;vector<PSample> PB;size_t cap=5000000,pos=0,ppos=0;double t0=now();long games=0;u64 gs=seed*100000000ull;
 for(int it=0;now()-t0<secs;it++){bool bt=boot&&it==0;int g=bt?6000:G;double fr=(now()-t0)/secs;double lr=bt?1e-3:lr0*(fr<.5?1:pow(.05,(fr-.5)*2));vector<vector<Sample>> o(nt);vector<vector<PSample>> po(nt);double full=polOld&&polReady<2?1.01:.12;if(it)g=max(g,G);else if(GX&&!bt)g=G*3;if(polOld&&polReady<2)g=G/5;polReady++;atomic<int> nx{0};evalLL=evalCnt=0;memset(evalCal,0,sizeof evalCal);memset(evalN,0,sizeof evalN);double a=now();
  T.par([&](int id){int i;while((i=nx++)<g)play(T.avg.get(),gs+i,bt?1:lam,.08,bt?200:160,o[id],po[id],full,bt,!bt);});gs+=g;games+=g;if(GX&&!bt){vector<vector<Sample>> ox(nt);vector<vector<PSample>> px(nt);nx=0;T.par([&](int id){int i;while((i=nx++)<GX)playX(T.avg.get(),gs+i,NX,ox[id],px[id]);});gs+=GX;gamesX+=GX;if(!xf.empty())for(int i=0;i<nt;i++)dump(xf,ox[i],px[i]);for(auto&v:ox)BX.insert(BX.end(),v.begin(),v.end());for(auto&v:px)PX.insert(PX.end(),v.begin(),v.end());if(BX.size()>3000000)BX.erase(BX.begin(),BX.begin()+500000);if(PX.size()>700000)PX.erase(PX.begin(),PX.begin()+100000);}double b=now();size_t add=0;for(auto&v:o)for(auto&s:v){add++;if(B.size()<cap)B.push_back(s);else{B[pos]=s;pos=(pos+1)%cap;}}
  for(auto&v:po)for(auto&s:v){if(PB.size()<600000)PB.push_back(s);else{PB[ppos]=s;ppos=(ppos+1)%600000;}}
  if(boot&&it==4){/* drop the greedy games */B.erase(B.begin(),B.begin()+min(B.size()/2,(size_t)1000000));pos=0;}
  double L=T.train(B,PB,BX,PX,fx,polOld&&it<2?800:(bt?1:GX?3:2)*add/BS,BS,lr,seed+it);save(*T.avg,out);
  printf("it %d t %.0f games %ld+%ld gen %.1fs train %.1fs lr %.5f trainloss %.4f pol %.3f top12 %.3f fresh ll %.4f cal",it,now()-t0,games,gamesX,b-a,now()-b,lr,L,T.pl,T.ph,evalCnt?evalLL/evalCnt:0);for(int i=0;i<10;i++)if(evalN[i])printf(" %.0f/%.0f",100*evalCal[0][i]/evalN[i],100*evalCal[1][i]/evalN[i]);puts("");fflush(stdout);
  if(it%20==19)save(*T.avg,out+"."+to_string(it+1));}
}
