// Position evaluation for two-player Tigris & Euphrates: hand-made features plus a small neural network.
// Everything is seen from one player's side and uses only what that player can know.
#pragma once
#include "engine.hpp"
namespace tnet{
typedef float vf __attribute__((vector_size(64),aligned(4)));
inline BB shE(const BB&b){BB r;for(int i=0;i<3;i++)r.w[i]=(b.w[i]&~COL15)<<1;return r;}
inline BB shW(const BB&b){BB r;for(int i=0;i<3;i++)r.w[i]=(b.w[i]&~COL0)>>1;return r;}
inline BB shS(const BB&b){BB r;r.w[0]=b.w[0]<<16;r.w[1]=(b.w[1]<<16)|(b.w[0]>>48);r.w[2]=((b.w[2]<<16)|(b.w[1]>>48))&0x0000FFFFFFFFFFFFull;return r;}
inline BB shN(const BB&b){BB r;r.w[0]=(b.w[0]>>16)|(b.w[1]<<48);r.w[1]=(b.w[1]>>16)|(b.w[2]<<48);r.w[2]=b.w[2]>>16;return r;}
// g[k] = cells with more than k neighbours in b
inline void degree(const BB&b,BB*g){BB d[4]={shE(b),shW(b),shS(b),shN(b)};BB o1=d[0]|d[1],a1=d[0]&d[1],o2=d[2]|d[3],a2=d[2]&d[3];g[0]=o1|o2;g[1]=a1|a2|(o1&o2);g[2]=(a1&o2)|(a2&o1);g[3]=a1&a2;}
// cells that would complete a 2x2 square whose three other cells are in b
inline BB corners(const BB&b){BB e=shE(b),w=shW(b),s=shS(b),n=shN(b);BB es=shS(e),en=shN(e),ws=shS(w),wn=shN(w);return (e&s&es)|(e&n&en)|(w&s&ws)|(w&n&wn);}
const int LB=40,PB=32,OFFP=8*LB,OFFG=OFFP+4*PB,NG=176,ND=OFFG+NG,NPL=15,NI=ND+NPL*N;
struct Feat{int n=0;uint16_t idx[640];float val[640];void add(int i,float v){if(v!=0){idx[n]=i;val[n++]=v;}}void on(int i){idx[n]=i;val[n++]=1;}};
// chance that a hand of nh tiles drawn from a pool of n with k of one colour holds at least m of that colour
inline double atLeast(int n,int k,int nh,int m){if(m<=0)return 1;if(m>nh||m>k)return 0;double p=1;/* P(0) */if(nh>n-k){p=0;}else for(int i=0;i<nh;i++)p*=(double)(n-k-i)/(n-i);
 if(p==0){double t=0;/* rare: direct sum by log-gamma */for(int j=m;j<=std::min(nh,k);j++)if(nh-j<=n-k){auto lc=[](double a,double b){return std::lgamma(a+1)-std::lgamma(b+1)-std::lgamma(a-b+1);};t+=std::exp(lc(k,j)+lc(n-k,nh-j)-lc(n,nh));}return t;}
 double c=p,t=p;for(int j=1;j<m;j++){c*=(double)(k-j+1)*(nh-j+1)/((double)j*(n-k-nh+j));t+=c;}return std::max(0.0,1-t);}
inline int cl(int x,int a,int b){return x<a?a:x>b?b:x;}
// h = tiles p knows to be in their hand; tiles drawn since then are treated as unknown
inline void features(const State&s,int p,const u8*h,Feat&f){
 f.n=0;int o=1-p;BB lk=s.link();BB empty=ST.all.minus(lk|s.cat),eland=empty&ST.land,eriv=empty&ST.river;
 BB ks[8],n1[8];int nk=0,ki[8];int mem[8]={};int cnt[8][4];
 for(int j=0;j<8;j++){int q=j<4?p:o,c=j&3;ki[j]=-1;if(!s.on(q,c))continue;int x=s.lcell[q][c],i=0;for(;i<nk;i++)if(ks[i].has(x))break;if(i==nk){ks[nk]=flood(one(x),lk);n1[nk]=nb(ks[nk]);for(int k=0;k<4;k++)cnt[nk][k]=(ks[nk]&s.tile[k]).count();nk++;}ki[j]=i;mem[i]|=1<<j;}
 BB a1,a2,a3;for(int i=0;i<nk;i++){a3=a3|(a2&n1[i]);a2=a2|(a1&n1[i]);a1=a1|n1[i];}
 BB td[4];degree(s.tile[R],td);BB cor[4];for(int c=0;c<4;c++)cor[c]=corners(s.tile[c])&(c==B?eriv:eland);
 int minv[2]={99,99};for(int q=0;q<2;q++)for(int c=0;c<4;c++)minv[q]=std::min<int>(minv[q],s.vp[q?o:p][c]);
 BB single=a1.minus(a2);
 for(int j=0;j<8;j++)if(ki[j]>=0){int q=j<4?p:o,c=j&3,k=ki[j],b=j*LB;int x=s.lcell[q][c];const BB&r=ks[k];f.on(b);
  for(int t=1;t<4;t++)if(td[t].has(x))f.on(b+t);
  for(int t=0;t<4;t++)f.add(b+4+t,std::min(cnt[k][t],12)*.25f);
  int own=cnt[k][c];if(own>=1)f.on(b+8);if(own>=2)f.on(b+9);if(own>=4)f.on(b+10);if(own>=6)f.on(b+11);
  int mo=0;for(int i=0;i<s.nmon;i++)if((PAIR[s.mon[i].pair][0]==c||PAIR[s.mon[i].pair][1]==c)&&r.has(s.mon[i].cell))mo++;if(mo>=1)f.on(b+12);if(mo>=2)f.on(b+13);
  f.add(b+14,(r&s.tr).count());for(int i=0;i<8;i++)if(i!=j&&(mem[k]>>i&1))f.on(b+15+i);
  BB fr=n1[k]&single&eland;for(int t=0;t<4;t++){if((fr&td[t]).any())f.on(b+23+t);else break;}
  f.add(b+27,std::min((n1[k]&eland).minus(a3).count(),20)*.1f);f.add(b+28,std::min((n1[k]&eriv).minus(a3).count(),20)*.1f);
  if(c==G){BB r2=nb(n1[k]&(empty|lk));f.add(b+29,std::min((r2&s.tr).count(),3));BB r3=nb(r2);f.add(b+30,std::min((r3&s.tr).count(),3));}
  BB sq=cor[c]&n1[k];if(sq.any()){f.on(b+31);if(j<4&&h[c])f.on(b+32);}
  int need=s.vp[q][c]-minv[j<4?0:1];f.add(b+33,std::min(need,8)*.25f);if(need==0)f.on(b+34);if(need<=1)f.on(b+35);
  if(need<=1&&mo)f.on(b+36);if(need<=1)f.add(b+37,std::min(own,8)*.25f);if((ST.nbc[x]&eland).any())f.on(b+38);
  if((ST.nbc[x]&s.tile[R]).minus(s.tr).any()&&!td[1].has(x))f.on(b+39);}
 // unseen tiles
 int pool[4],np=0;for(int c=0;c<4;c++){pool[c]=s.hand[o][c]+s.disc[o][c]+s.bag[c]+s.hand[p][c]-h[c];np+=pool[c];}
 for(int c=0;c<4;c++){int A=ki[c],D=ki[4+c];if(A<0||D<0||A==D)continue;int b=OFFP+c*PB;BB m=(n1[A]&n1[D]&empty).minus(a3);int d=cnt[A][c]-cnt[D][c];
  if(m.any()){if((m&ST.land).any())f.on(b);if((m&ST.river).any())f.on(b+1);f.on(b+2+cl(d,-5,5)+5);f.on(b+13+cl(d+h[c],-5,5)+5);f.add(b+24,std::min(cnt[A][c],10)*.25f);f.add(b+25,std::min(cnt[D][c],10)*.25f);f.add(b+26,(float)atLeast(np,pool[c],s.hc(o),d+h[c]));f.add(b+27,(float)atLeast(np,pool[c],s.hc(o),1-d));}
  else if((nb(n1[A]&empty)&n1[D]&empty).any()){f.on(b+28);f.add(b+29,cl(d,-6,6)*.25f);f.add(b+30,cl(d+h[c],-6,6)*.25f);}
  f.add(b+31,cl(d,-8,8)*.125f);}
 int g=OFFG;int sm[4],so[4];s.finalSorted(p,sm);s.finalSorted(o,so);
 for(int c=0;c<4;c++){f.add(g+c,s.vp[p][c]*.125f);f.add(g+4+c,s.vp[o][c]*.125f);f.add(g+8+c,sm[c]*.125f);f.add(g+12+c,so[c]*.125f);f.add(g+16+c,cl(sm[c]-so[c],-10,10)*.25f);}g+=20;
 f.on(g+cl(sm[0]-so[0],-6,6)+6);g+=13;f.on(g+cl(sm[1]-so[1],-6,6)+6);g+=13;
 for(int t=0;t<4;t++){if(s.tre[p]>t)f.on(g+t);if(s.tre[o]>t)f.on(g+4+t);}g+=8;
 int nh=0;for(int c=0;c<4;c++){nh+=h[c];for(int t=0;t<5;t++)if(h[c]>t)f.on(g+c*5+t);}g+=20;
 for(int t=0;t<5;t++)if(6-nh>t)f.on(g+t);g+=5;for(int c=0;c<4;c++)f.add(g+c,np?4.f*pool[c]/np-1:0);g+=4;
 for(int t=0;t<2;t++){if(s.cats[p]>t)f.on(g+t);if(s.cats[o]>t)f.on(g+2+t);}g+=4;
 f.on(g+std::min(s.tr.count(),10));g+=11;int bagn=s.nbag();f.add(g,bagn/128.f);if(bagn<48)f.on(g+1);if(bagn<30)f.on(g+2);if(bagn<18)f.on(g+3);if(bagn<8)f.on(g+4);g+=5;
 bool mine=s.toMove()==p;if(s.ph==ACTION)f.on(g+(mine?0:2)+(s.left==2?0:1));else if(s.ph<OVER)f.on(g+4+(s.ph-1)*2+(mine?0:1));if(s.ph!=ACTION&&s.ph<OVER)f.on(g+14+(s.cur==p?0:2)+(s.left==2?0:1));g+=18;
 if(s.ph==ATT||s.ph==DEF){int c=s.isWar?s.ccol:R;bool at=s.cur==p;int bA=s.base(s.cur),bD=s.base(1-s.cur);int k=g+(at?0:26);f.on(k+(s.isWar?1:0));f.on(k+2+s.ccol);
  int d;double pr;if(at){int a=s.ph==ATT?h[c]:s.commitA;d=bA+a-bD;pr=1-atLeast(np,pool[c],s.hc(o),d);}else{int a=s.ph==DEF?s.commitA:0;d=bD+h[c]-bA-a;pr=s.ph==DEF?(d>=0?1:0):1-atLeast(np,pool[c],s.hc(o),d+1);}
  f.on(k+6+cl(d,-6,6)+6);f.add(k+19,(float)pr);f.add(k+20,(float)(pr*pr));
  if(s.isWar){int xa=(flood(one(s.lcell[p][s.ccol]),lk.minus(s.unif))&s.tile[s.ccol]).count(),xb=(flood(one(s.lcell[o][s.ccol]),lk.minus(s.unif))&s.tile[s.ccol]).count();f.add(k+21,std::min(xa,10)*.25f);f.add(k+22,std::min(xb,10)*.25f);f.add(k+23,(float)pr*std::min(xb,10)*.25f);f.add(k+24,(float)(1-pr)*std::min(xa,10)*.25f);}}
 // raw board
 for(int c=0;c<4;c++)s.tile[c].each([&](int x){f.on(ND+c*N+x);});s.flip.each([&](int x){f.on(ND+4*N+x);});s.cat.each([&](int x){f.on(ND+5*N+x);});s.tr.each([&](int x){f.on(ND+6*N+x);});
 for(int c=0;c<4;c++){if(s.on(p,c))f.on(ND+(7+c)*N+s.lcell[p][c]);if(s.on(o,c))f.on(ND+(11+c)*N+s.lcell[o][c]);}
}
const int HP=64,TB=24,LBK=24,RT=0,RL=4*N,RC=8*N,RW=9*N,RS=RW+4,LT=RS+3,LL=LT+4*TB,LC=LL+4*LBK,LX=LC+10,NROW=LX+36,HE=32,NPB=(NROW+15)/16*16;
const int H1=256,H2=32,H3=32,NO=2; // outputs: win logit, expected margin in lowest colour (training aid)
// local facts about each move, as rows of the move chooser
struct Rows{int n=0;uint16_t r[32];void on(int i){r[n++]=i;}};
struct MoveFacts{const State&s;int p,o;BB lk,ks[8],n1[8],ring[8],td[4],cor[4],ld,kall;int nk=0,ki[2][4],mem[8]={};int cnt[8][4];BB trN,a1,a2,thin[2];int war[8][8],wx[8][8];
 MoveFacts(const State&s_,int p_):s(s_),p(p_),o(1-p_){lk=s.link();ld=s.leaders();
  for(int q=0;q<2;q++)for(int c=0;c<4;c++){int w=q?o:p;ki[q][c]=-1;if(!s.on(w,c))continue;int x=s.lcell[w][c],i=0;for(;i<nk;i++)if(ks[i].has(x))break;if(i==nk){ks[nk]=flood(one(x),lk);kall=kall|ks[nk];n1[nk]=nb(ks[nk]);ring[nk]=nb(n1[nk]);for(int k=0;k<4;k++)cnt[nk][k]=(ks[nk]&s.tile[k]).count();nk++;}ki[q][c]=i;mem[i]|=1<<(q*4+c);}
  for(int i=0;i<nk;i++){a2=a2|(a1&n1[i]);a1=a1|n1[i];}
  degree(s.tile[R],td);for(int c=0;c<4;c++)cor[c]=corners(s.tile[c]);trN=nb(flood(s.tr.minus(kall),lk));
  // war[i][j]: 0 no conflict, else 1 good for p, 2 bad, 3 both
  for(int i=0;i<nk;i++)for(int j=0;j<nk;j++){war[i][j]=wx[i][j]=0;if(i!=j)for(int c=0;c<4;c++){int A=ki[0][c],D=ki[1][c];if((A==i&&D==j)||(A==j&&D==i)){bool w=cnt[A][c]+s.hand[p][c]>cnt[D][c]+1;war[i][j]|=w?1:2;wx[i][j]|=1<<(c*2+(w?0:1));if(cnt[w?D:A][c]>=3)wx[i][j]|=w?256:512;}}}
  for(int q=0;q<2;q++)for(int c=0;c<4;c++){int w=q?o:p;if(s.on(w,c)&&!td[1].has(s.lcell[w][c]))thin[q].set(s.lcell[w][c]);}}
 void rows(const Move&m,Rows&f)const{f.n=0;if(m.t==TILE){int c=m.a,x=m.b;f.on(RT+c*N+x);int b=LT+c*TB;f.on(b);int adj[4],na=0;if(a1.has(x))for(int i=0;i<nk&&na<4;i++)if(n1[i].has(x))adj[na++]=i;
   bool mineR=false,opR=false;for(int a=0;a<na;a++){int k=adj[a];int M=mem[k];if(M>>c&1)f.on(b+1);else if(M>>(4+c)&1)f.on(b+3);else if(M>>K&1)f.on(b+2);else if(M>>(4+K)&1)f.on(b+4);mineR|=M&15;opR|=M>>4;}
   if(na>=2){int w=war[adj[0]][adj[1]];f.on(b+5);f.on(w==0||w==3?b+8:w==1?b+6:b+7);int z=wx[adj[0]][adj[1]];for(int i=0;i<10;i++)if(z>>i&1)f.on(LX+i);}
   for(int q=0;q<2;q++)if((ST.nbc[x]&thin[q]).any())f.on(LX+10+q+(c==R?0:2));if(na)f.on(LX+14+std::min<int>(3,(ks[adj[0]]&s.tr).count()));
   if(cor[c].has(x)){f.on(b+9);if(mineR)f.on(b+10);}
   if(trN.has(x)){int g=ki[0][G];if(g>=0&&n1[g].has(x))f.on(b+11);g=ki[1][G];if(g>=0&&n1[g].has(x))f.on(b+12);}
   int dg=(ST.nbc[x]&s.tile[c]).count();if(dg>=1)f.on(b+13);if(dg>=2)f.on(b+14);if(!na)f.on(b+15);if(mineR)f.on(b+16);if(opR)f.on(b+17);if(td[1].has(x))f.on(b+18);if(td[0].has(x))f.on(b+19);
   if(na==1)for(int i=0;i<nk;i++)if(i!=adj[0]&&ring[i].has(x)){f.on(b+20);break;}
   if(s.hand[p][c]==1)f.on(b+21);if(s.hand[p][c]>=3)f.on(b+22);
  }else if(m.t==LEADER){int c=m.a,x=m.b,b=LL+c*LBK;f.on(RL+c*N+x);f.on(b);if(s.on(p,c))f.on(b+1);for(int i=1;i<4;i++)if(td[i].has(x))f.on(b+1+i);int k=-1;if(a1.has(x))for(int i=0;i<nk;i++)if(n1[i].has(x)){k=i;if(i!=ki[0][c])break;}
   if(k<0)f.on(b+5);else{f.on(LX+18+std::min<int>(3,(ks[k]&s.tr).count()));if((mem[k]>>4)&&(mem[k]&15))f.on(LX+22);if(k==ki[0][c])f.on(LX+23);int M=mem[k];if(M>>(4+c)&1){f.on(b+6);int d=s.temples(x)+s.hand[p][R]-s.temples(s.lcell[o][c]);f.on(d<=0?b+9:d==1?b+7:b+8);}if(M&15)f.on(b+10);if(M>>4)f.on(b+11);
    if(cnt[k][c]>=1)f.on(b+12);if(cnt[k][c]>=3)f.on(b+13);if(cnt[k][c]>=5)f.on(b+14);for(int i=0;i<s.nmon;i++)if((PAIR[s.mon[i].pair][0]==c||PAIR[s.mon[i].pair][1]==c)&&ks[k].has(s.mon[i].cell)){f.on(b+15);break;}
    if(k==ki[0][c])f.on(b+16);if(c==G&&(ks[k]&s.tr).any())f.on(b+17);if(M>>(4+K)&1)f.on(b+18);if(M>>K&1)f.on(b+19);}
   if(!td[1].has(x)&&(ST.nbc[x]&s.tile[R]).minus(s.tr).any())f.on(b+20);
  }else if(m.t==WITHDRAW)f.on(RW+m.a);
  else if(m.t==SWAP){int n=m.a+m.b+m.c+m.d;f.on(RS+(n<3?0:n<5?1:2));}
  else if(m.t==CATA){int x=m.a;f.on(RC+x);f.on(LC);for(int c=0;c<4;c++)if(s.tile[c].has(x)){f.on(LC+1+c);if(c==R)for(int q=0;q<2;q++)for(int l=0;l<4;l++){int w=q?o:p;if(s.on(w,l)&&ST.nbc[x].has(s.lcell[w][l])&&!td[1].has(s.lcell[w][l])){f.on(q?LC+5:LC+6);break;}}}
   for(int i=0;i<nk;i++)if(ks[i].has(x)){int dg=(ST.nbc[x]&ks[i]).count();f.on(LX+24+std::min(dg,3));for(int c=0;c<4;c++)if(s.tile[c].has(x)){if(mem[i]>>c&1)f.on(LX+28+c);if(mem[i]>>(4+c)&1)f.on(LX+32+c);}f.on((mem[i]&15)==0?LC+7:(mem[i]>>4)==0?LC+8:LC+9);break;}}}
};
struct alignas(64) Net{ // plain float parameters, contiguous
 float w1[NI][H1],b1[H1],w2[H1][H2],b2[H2],w3[H2][H3],b3[H3],w4[H3][NO],b4[16];
 float w5[H1][HP],b5[HP],pr[NROW][HP],pb[NPB],er[NROW][HE],ea[HP][HE],eb[HE],eu[HE]; // move chooser: one row per move kind and cell, plus rows for local facts
 static constexpr size_t count(){return sizeof(Net)/4;}
 float*raw(){return (float*)w1;}
 struct Tape{alignas(64) float a1[H1],a2[H2],a3[H3],out[NO];};
 static void axpy(float*a,const float*r,float x){for(int j=0;j<H1/16;j+=4){vf*A=(vf*)(a+j*16);const vf*R=(const vf*)(r+j*16);vf q0=A[0]+R[0]*x,q1=A[1]+R[1]*x,q2=A[2]+R[2]*x,q3=A[3]+R[3]*x;A[0]=q0;A[1]=q1;A[2]=q2;A[3]=q3;}}
 static void relu(float*a,int n){for(int i=0;i<n;i++)a[i]=a[i]>0?a[i]:0;}
 void first(const Feat&f,float*a)const{const int V=16,Bk=H1/2/V;for(int h=0;h<2;h++){vf q[Bk];const float*bb=b1+h*H1/2;for(int j=0;j<Bk;j++)q[j]=*(const vf*)(bb+j*V);
   for(int i=0;i<f.n;i++){const float*r=w1[f.idx[i]]+h*H1/2;float x=f.val[i];for(int j=0;j<Bk;j++)q[j]+=*(const vf*)(r+j*V)*x;}
   for(int j=0;j<Bk;j++)*(vf*)(a+h*H1/2+j*V)=q[j];}}
 // t.a1 holds the first layer's sums on entry
 void rest(Tape&t)const{const int V=16;relu(t.a1,H1);vf c[H2/V];for(int j=0;j<H2/V;j++)c[j]=*(const vf*)(b2+j*V);
  for(int i=0;i<H1;i++){float x=t.a1[i];for(int j=0;j<H2/V;j++)c[j]+=*(const vf*)(w2[i]+j*V)*x;}
  memcpy(t.a2,c,sizeof c);relu(t.a2,H2);vf d[H3/V];for(int j=0;j<H3/V;j++)d[j]=*(const vf*)(b3+j*V);
  for(int i=0;i<H2;i++){float x=t.a2[i];for(int j=0;j<H3/V;j++)d[j]+=*(const vf*)(w3[i]+j*V)*x;}
  memcpy(t.a3,d,sizeof d);relu(t.a3,H3);for(int k=0;k<NO;k++)t.out[k]=b4[k];for(int i=0;i<H3;i++)for(int k=0;k<NO;k++)t.out[k]+=w4[i][k]*t.a3[i];}
 void forward(const Feat&f,Tape&t)const{first(f,t.a1);rest(t);}
 // scores for choosing among moves of the side to move; a1 = first layer after relu
 void chooser(const float*a1,float*h)const{const int V=16;vf c[HP/V];for(int j=0;j<HP/V;j++)c[j]=*(const vf*)(b5+j*V);for(int i=0;i<H1;i++){float x=a1[i];for(int j=0;j<HP/V;j++)c[j]+=*(const vf*)(w5[i]+j*V)*x;}for(int j=0;j<HP/V;j++)*(vf*)(h+j*V)=c[j];relu(h,HP);}
 float row(const float*h,int r)const{vf c=*(const vf*)h**(const vf*)pr[r];for(int j=1;j<HP/16;j++)c+=*(const vf*)(h+j*16)**(const vf*)(pr[r]+j*16);float x=pb[r];for(int i=0;i<16;i++)x+=c[i];return x;}
 // second part: a small layer on the summed facts of one move; base = ea*h+eb, x = sum of er rows on entry
 void ebase(const float*h,float*e)const{for(int j=0;j<HE;j++)e[j]=eb[j];for(int i=0;i<HP;i++)for(int j=0;j<HE;j++)e[j]+=h[i]*ea[i][j];}
 float joint(const Rows&r,const float*e,float*x)const{vf a=*(const vf*)e,b=*(const vf*)(e+16);for(int i=0;i<r.n;i++){a+=*(const vf*)er[r.r[i]];b+=*(const vf*)(er[r.r[i]]+16);}*(vf*)x=a;*(vf*)(x+16)=b;relu(x,HE);float y=0;for(int j=0;j<HE;j++)y+=x[j]*eu[j];return y;}
 float logit(const State&s,int p,const u8*h)const{Feat f;features(s,p,h,f);Tape t;forward(f,t);return t.out[0];}
};
// evaluates many similar positions: the first layer is updated from a reference position by the features that differ
struct Batch{const Net*n;bool have=false;Feat ref;alignas(64) float acc[H1];float dense[NI];u8 mark[NI];
 Batch(const Net*n_):n(n_){memset(dense,0,sizeof dense);memset(mark,0,sizeof mark);}
 // use an already evaluated position (features f, first-layer sums a) as the reference
 void base(const Feat&f,const float*a){reset();ref=f;memcpy(acc,a,sizeof acc);for(int i=0;i<f.n;i++)dense[f.idx[i]]=f.val[i];have=true;}
 void reset(){if(have)for(int i=0;i<ref.n;i++)dense[ref.idx[i]]=0;have=false;}
 float logit(const State&s,int p,const u8*h){Feat f;features(s,p,h,f);Net::Tape t;
  if(!have){ref=f;n->first(f,acc);for(int i=0;i<f.n;i++)dense[f.idx[i]]=f.val[i];have=true;memcpy(t.a1,acc,sizeof acc);n->rest(t);return t.out[0];}
  memcpy(t.a1,acc,sizeof acc);for(int i=0;i<f.n;i++){int k=f.idx[i];mark[k]=1;float d=f.val[i]-dense[k];if(d!=0)Net::axpy(t.a1,n->w1[k],d);}
  for(int i=0;i<ref.n;i++){int k=ref.idx[i];if(!mark[k])Net::axpy(t.a1,n->w1[k],-ref.val[i]);}
  for(int i=0;i<f.n;i++)mark[f.idx[i]]=0;n->rest(t);return t.out[0];}
};
inline float sigm(float x){return 1/(1+std::exp(-x));}
inline uint16_t toHalf(float f){uint32_t x;memcpy(&x,&f,4);uint32_t sg=x>>16&0x8000;int e=(int)(x>>23&255)-112;uint32_t m=x&0x7FFFFF;if(e<=0)return e<-10?sg:sg|((m|0x800000)>>(14-e));if(e>=31)return sg|0x7BFF;uint32_t r=(e<<10|m>>13)+(m>>12&1);return sg|std::min<uint32_t>(r,0x7BFF);}
inline float fromHalf(uint16_t h){int e=h>>10&31;float m=e?1+(h&1023)/1024.f:(h&1023)/1024.f;float v=std::ldexp(m,(e?e:1)-15);return h&0x8000?-v:v;}
}
