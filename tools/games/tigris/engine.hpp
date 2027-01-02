// Tigris & Euphrates, full rules, 2 to 4 players: StateT<players>, and State for two. The rules are written out in rules/RULES.md and
// checked against a second engine by rules/diff.cpp and rules/compare.py. Map geometry is the printed standard board.
#pragma once
#include <cstdint>
#include <cstring>
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
typedef uint64_t u64; typedef uint8_t u8; typedef int8_t i8;
enum {R=0,B=1,G=2,K=3}; // red temple/priest, blue farm/farmer, green market/trader, black settlement/king
struct Rng{u64 s; Rng(u64 x=1):s(x*0x9E3779B97F4A7C15ull+0x1234567){} u64 next(){s+=0x9E3779B97F4A7C15ull;u64 z=s;z=(z^(z>>30))*0xBF58476D1CE4E5B9ull;z=(z^(z>>27))*0x94D049BB133111EBull;return z^(z>>31);} int below(int n){return (int)((next()>>32)*(u64)n>>32);} double u(){return (next()>>11)*(1.0/9007199254740992.0);} };
struct BB{u64 w[3]={0,0,0};
 BB operator|(const BB&o)const{BB r;for(int i=0;i<3;i++)r.w[i]=w[i]|o.w[i];return r;}
 BB operator&(const BB&o)const{BB r;for(int i=0;i<3;i++)r.w[i]=w[i]&o.w[i];return r;}
 BB minus(const BB&o)const{BB r;for(int i=0;i<3;i++)r.w[i]=w[i]&~o.w[i];return r;}
 bool operator==(const BB&o)const{return w[0]==o.w[0]&&w[1]==o.w[1]&&w[2]==o.w[2];}
 bool any()const{return w[0]|w[1]|w[2];} int count()const{return __builtin_popcountll(w[0])+__builtin_popcountll(w[1])+__builtin_popcountll(w[2]);}
 bool has(int c)const{return w[c>>6]>>(c&63)&1;} void set(int c){w[c>>6]|=1ull<<(c&63);} void clr(int c){w[c>>6]&=~(1ull<<(c&63));}
 template<class F>void each(F f)const{for(int i=0;i<3;i++){u64 x=w[i];while(x){int b=__builtin_ctzll(x);x&=x-1;f(i*64+b);}}}
};
const int W=16,H=11,N=176;
const u64 COL0=0x0001000100010001ull,COL15=0x8000800080008000ull;
inline BB nb(const BB&b){BB r;r.w[0]=((b.w[0]&~COL15)<<1)|((b.w[0]&~COL0)>>1)|(b.w[0]<<16)|(b.w[0]>>16)|(b.w[1]<<48);
 r.w[1]=((b.w[1]&~COL15)<<1)|((b.w[1]&~COL0)>>1)|(b.w[1]<<16)|(b.w[1]>>16)|(b.w[0]>>48)|(b.w[2]<<48);
 r.w[2]=((b.w[2]&~COL15)<<1)|((b.w[2]&~COL0)>>1)|(b.w[2]<<16)|(b.w[2]>>16)|(b.w[1]>>48);r.w[2]&=0x0000FFFFFFFFFFFFull;return r;}
inline BB one(int c){BB b;b.set(c);return b;}
inline BB flood(BB s,const BB&m){s=s&m;while(true){BB t=(s|nb(s))&m;if(t==s)return s;s=t;}}
inline int cell(int x,int y){return y*W+x;}
// rows top to bottom; ~ river, T starting temple+treasure, C same with bordered (corner) treasure
static const char*MAP[H]={
"....~~~~~.T.~...",
".C..~.......~..C",
"...~~T......~~..",
"~~~~.........~~~",
".............T~~",
"..............~.",
"~~~~....T...~~~.",
".C.~~~~.....~...",
"......~~~~~~~.C.",
".....T..........",
"..........T....."};
struct Stat{BB river,start,corner,all,land; BB nbc[N]; Stat(){for(int y=0;y<H;y++)for(int x=0;x<W;x++){int c=cell(x,y);char k=MAP[y][x];all.set(c);if(k=='~')river.set(c);if(k=='T'||k=='C')start.set(c);if(k=='C')corner.set(c);}land=all.minus(river);for(int c=0;c<N;c++)nbc[c]=nb(one(c));}};
inline const Stat ST;
static const int PAIR[6][2]={{R,B},{R,G},{R,K},{B,G},{B,K},{G,K}};
enum MT:u8{TILE,LEADER,WITHDRAW,CATA,SWAP,COMMIT,WARCOL,MONUMENT,NOMON,KEEPTR};
struct Move{u8 t=0,a=0,b=0,c=0,d=0; bool operator==(const Move&o)const{return t==o.t&&a==o.a&&b==o.b&&c==o.c&&d==o.d;}};
enum PH:u8{ACTION,ATT,DEF,WARCHOOSE,MON,TREAS,OVER};
#define TIGRIS_PLAYERS_TEMPLATE 1
// who fights: with two players it is always the one to move against the other, so nothing is stored
template<int NP> struct Sides{u8 atk=0,dfn=0;};
template<> struct Sides<2>{};
template<int NP> struct StateT:Sides<NP>{
 static constexpr int P=NP;
 BB tile[4],flip,cat,tr; i8 lp[NP][4]; u8 lpad; // lp is unused
 u8 lcell[NP][4]; // 255 = off board
 BB unif; u8 unifCell=255,unifCol=0;
 u8 hand[NP][4],bag[4],cats[NP],vp[NP][4],tre[NP],disc[NP][4];
 struct Mo{u8 cell,pair;} mon[6]; u8 nmon=0,monUsed=0;
 u8 cur=0,left=2,ph=ACTION; bool isWar=false; u8 ccol=0,commitA=0; u8 lastTile=255; u8 pad=0; int turns=0; Rng rng;
 bool on(int p,int c)const{return lcell[p][c]!=255;}
 BB leaders()const{BB b;for(int p=0;p<NP;p++)for(int c=0;c<4;c++)if(on(p,c))b.set(lcell[p][c]);return b;}
 BB link()const{return tile[0]|tile[1]|tile[2]|tile[3]|flip|unif|leaders();}
 int attacker()const{if constexpr(NP==2)return cur;else return this->atk;}
 int defender()const{if constexpr(NP==2)return 1-cur;else return this->dfn;}
 int toMove()const{if constexpr(NP==2)return ph==DEF?1-cur: ph==TREAS?pad:cur;else return ph==ATT?this->atk: ph==DEF?this->dfn: ph==TREAS?pad:cur;}
 int hc(int p)const{return hand[p][0]+hand[p][1]+hand[p][2]+hand[p][3];}
 int nbag()const{return bag[0]+bag[1]+bag[2]+bag[3];}
 bool draw(int p,int upto=6){while(hc(p)<upto){int n=nbag();if(!n)return false;int r=rng.below(n);for(int c=0;c<4;c++){if(r<bag[c]){bag[c]--;hand[p][c]++;break;}r-=bag[c];}}return true;}
 void init(u64 seed){*this=StateT();rng=Rng(seed);memset(lcell,255,sizeof lcell);memset(lp,0,sizeof lp);lpad=0;memset(hand,0,sizeof hand);memset(vp,0,sizeof vp);memset(tre,0,sizeof tre);memset(disc,0,sizeof disc);
  tile[R]=ST.start;tr=ST.start;bag[R]=57-10;bag[B]=36;bag[G]=30;bag[K]=30;for(int p=0;p<NP;p++){cats[p]=2;draw(p);}}
 int temples(int cellp)const{return (ST.nbc[cellp]&tile[R]).count();}
 // regions adjacent to cell c that contain a leader. returns count, fills merged region mask and leader owner per colour
 int adjKingdoms(int c,const BB&lk,const BB&ld,BB*ks)const{int n=0;BB a=ST.nbc[c]&lk;while(a.any()){int f=a.w[0]?__builtin_ctzll(a.w[0]):a.w[1]?64+__builtin_ctzll(a.w[1]):128+__builtin_ctzll(a.w[2]);BB r=flood(one(f),lk);a=a.minus(r);if((r&ld).any()){if(n<4)ks[n]=r;n++;}}return n;}
 int owner(const BB&reg,int col)const{for(int p=0;p<NP;p++)if(on(p,col)&&reg.has(lcell[p][col]))return p;return -1;}
 void kickLeaders(){for(int p=0;p<NP;p++)for(int c=0;c<4;c++)if(on(p,c)&&!temples(lcell[p][c]))lcell[p][c]=255;}
 // ---- move generation
 bool canLeader(int p,int col,int c)const{if(!ST.land.has(c)||cat.has(c)||!temples(c))return false;BB ld=leaders();if(ld.has(c))return false;BB lk=link();if(on(p,col)){ld.clr(lcell[p][col]);lk.clr(lcell[p][col]);}if(lk.has(c))return false;BB ks[4];return adjKingdoms(c,lk,ld,ks)<=1;}
 bool canTile(int col,int c)const{BB lk=link();if(lk.has(c)||cat.has(c)||ST.river.has(c)!=(col==B))return false;BB ks[4];return adjKingdoms(c,lk,leaders(),ks)<=2;}
 void squares(std::vector<Move>&v)const{int c=lastTile,x=c%W,y=c/W,col=-1;for(int k=0;k<4;k++)if(tile[k].has(c))col=k;if(col<0)return;
  for(int dx=-1;dx<=0;dx++)for(int dy=-1;dy<=0;dy++){int X=x+dx,Y=y+dy;if(X<0||Y<0||X+1>=W||Y+1>=H)continue;int a=cell(X,Y);if(tile[col].has(a)&&tile[col].has(a+1)&&tile[col].has(a+W)&&tile[col].has(a+W+1))
   for(int m=0;m<6;m++)if(!(monUsed>>m&1)&&(PAIR[m][0]==col||PAIR[m][1]==col))v.push_back({MONUMENT,(u8)a,(u8)m});}}
 int warCols(int*out)const{int n=0;BB lk=link();BB full=flood(unif,lk);for(int c=0;c<4;c++){int k=0;for(int p=0;p<NP;p++)k+=on(p,c)&&full.has(lcell[p][c]);if(k>=2)out[n++]=c;}return n;}
 // war of colour ccol: the first owner of a leader in it, going round from the active player, attacks
 void sides(){if constexpr(NP>2){BB full=flood(unif,link());int k=0;for(int i=0;i<NP;i++){int p=(cur+i)%NP;if(on(p,ccol)&&full.has(lcell[p][ccol]))(k++?this->dfn:this->atk)=p;}}}
 bool treasureNeed(int&p,BB&opts)const{BB lk=link();for(p=0;p<NP;p++)if(on(p,G)){BB r=flood(one(lcell[p][G]),lk)&tr;if(r.count()>=2){BB nc=r.minus(ST.corner);opts=nc.any()?nc:r;return true;}}return false;}
 void moves(std::vector<Move>&v,bool allSwaps=true)const{v.clear();int p=toMove();
  if(ph==ACTION){BB lk=link(),ld=leaders();BB empty=ST.all.minus(lk|cat);
   // precompute kingdoms adjacency counts
   BB kn[4*NP];int nk=0;for(int q=0;q<NP;q++)for(int c=0;c<4;c++)if(on(q,c)){bool f=false;for(int i=0;i<nk;i++)if(kn[i].has(lcell[q][c])){f=true;break;}if(!f)kn[nk++]=flood(one(lcell[q][c]),lk);}
   BB c1,c2,c3;for(int i=0;i<nk;i++){BB a=nb(kn[i]);c3=c3|(c2&a);c2=c2|(c1&a);c1=c1|a;}
   BB okT=empty.minus(c3);
   for(int c=0;c<4;c++)if(hand[p][c])(okT&(c==B?ST.river:ST.land)).each([&](int x){v.push_back({TILE,(u8)c,(u8)x});});
   BB nt=nb(tile[R])&ST.land;
   for(int c=0;c<4;c++){if(!on(p,c))(nt&empty).minus(c2).each([&](int x){v.push_back({LEADER,(u8)c,(u8)x});});
    else{(nt&empty).each([&](int x){if(canLeader(p,c,x))v.push_back({LEADER,(u8)c,(u8)x});});v.push_back({WITHDRAW,(u8)c});}}
   if(cats[p])((empty|tile[0]|tile[1]|tile[2]|tile[3]).minus(tr)).each([&](int x){v.push_back({CATA,(u8)x});});
   const u8*h=hand[p];
   if(allSwaps){for(int a=0;a<=h[0];a++)for(int b=0;b<=h[1];b++)for(int c=0;c<=h[2];c++)for(int d=0;d<=h[3];d++)if(a+b+c+d)v.push_back({SWAP,(u8)a,(u8)b,(u8)c,(u8)d});}
   else{u8 e[4];auto add=[&](){if(e[0]+e[1]+e[2]+e[3])v.push_back({SWAP,e[0],e[1],e[2],e[3]});};
    for(int c=0;c<4;c++)e[c]=h[c]>1?h[c]-1:0;add();for(int c=0;c<4;c++)e[c]=c?h[c]:0;add();for(int c=0;c<4;c++)e[c]=h[c];add();}
   if(v.empty())v.push_back({NOMON}); // nothing else is legal: pass
  }else if(ph==ATT||ph==DEF){int c=isWar?ccol:R;for(int n=0;n<=hand[p][c];n++)v.push_back({COMMIT,(u8)n});}
  else if(ph==WARCHOOSE){int o[4],n=warCols(o);for(int i=0;i<n;i++)v.push_back({WARCOL,(u8)o[i]});}
  else if(ph==MON){squares(v);v.push_back({NOMON});}
  else if(ph==TREAS){int q;BB o;treasureNeed(q,o);o.each([&](int x){v.push_back({KEEPTR,(u8)x});});}
 }
 // ---- application
 int base(int p)const{int c=lcell[p][ccol];if(!isWar)return temples(c);BB lk=link().minus(unif);return (flood(one(c),lk)&tile[ccol]).count();}
 void afterTile(){std::vector<Move> v;squares(v);if(!v.empty()){ph=MON;return;}afterAction();}
 void afterAction(){while(true){int p;BB o;if(!treasureNeed(p,o))break;if(o.count()>1){ph=TREAS;pad=p;return;}keep(p,o);}
  ph=ACTION;if(--left==0)endTurn();}
 void keep(int p,const BB&k){BB r=flood(one(lcell[p][G]),link())&tr;BB take=r.minus(k);tre[p]+=take.count();tr=tr.minus(take);}
 void endTurn(){turns++;BB lk=link();for(int i=0;i<nmon;i++){BB r=flood(one(mon[i].cell),lk);for(int j=0;j<2;j++){int c=PAIR[mon[i].pair][j];if(on(cur,c)&&r.has(lcell[cur][c]))vp[cur][c]++;}}
  if(tr.count()<=2){ph=OVER;return;}
  for(int i=0;i<NP;i++)if(!draw((cur+i)%NP)){ph=OVER;return;}
  cur=(cur+1)%NP;left=2;ph=ACTION;}
 void warNext(){int o[4],n=warCols(o);if(n==0){tile[unifCol].set(unifCell);unif=BB();lastTile=unifCell;unifCell=255;isWar=false;afterTile();return;}
  if(n==1){ccol=o[0];sides();ph=ATT;}else ph=WARCHOOSE;}
 void apply(const Move&m){int p=toMove();
  switch(m.t){
  case TILE:{int col=m.a,c=m.b;BB ks[4];int n=adjKingdoms(c,link(),leaders(),ks);hand[p][col]--;
   if(n==2){unif=one(c);unifCell=c;unifCol=col;isWar=true;warNext();return;}
   if(n==1){int o=owner(ks[0],col);if(o<0)o=owner(ks[0],K);if(o>=0)vp[o][col]++;}
   tile[col].set(c);lastTile=c;afterTile();return;}
  case LEADER:{int col=m.a,c=m.b;lcell[p][col]=255;BB ks[4];int n=adjKingdoms(c,link(),leaders(),ks);lcell[p][col]=c;
   if(n==1)for(int q=0;q<NP;q++)if(q!=p&&on(q,col)&&ks[0].has(lcell[q][col])){isWar=false;ccol=col;if constexpr(NP>2){this->atk=p;this->dfn=q;}ph=ATT;return;}afterAction();return;}
  case WITHDRAW:lcell[p][m.a]=255;afterAction();return;
  case CATA:{int c=m.a;cats[p]--;for(int k=0;k<4;k++)tile[k].clr(c);cat.set(c);kickLeaders();afterAction();return;}
  case SWAP:{u8 e[4]={m.a,m.b,m.c,m.d};int had=hc(p);for(int c=0;c<4;c++){hand[p][c]-=e[c];disc[p][c]+=e[c];}/* draw as many as given up, not up to six */if(!draw(p,had)){ph=OVER;return;}afterAction();return;}
  case COMMIT:{int hcol=isWar?ccol:R;hand[p][hcol]-=m.a;if(ph==ATT){commitA=m.a;ph=DEF;return;}
   int a=attacker(),d=defender();bool aw=base(a)+commitA>base(d)+m.a;int w=aw?a:d,l=aw?d:a;
   if(!isWar){lcell[l][ccol]=255;vp[w][R]++;afterAction();return;}
   int lc=lcell[l][ccol];BB reg=flood(one(lc),link().minus(unif));lcell[l][ccol]=255;BB rem=reg&tile[ccol];
   if(ccol==R)rem=rem.minus(tr|nb(leaders()));
   tile[ccol]=tile[ccol].minus(rem);vp[w][ccol]+=1+rem.count();warNext();return;}
  case WARCOL:ccol=m.a;sides();ph=ATT;return;
  case MONUMENT:{int a=m.a;int cs[4]={a,a+1,a+W,a+W+1};for(int c:cs){for(int k=0;k<4;k++)tile[k].clr(c);flip.set(c);}mon[nmon++]={m.a,m.b};monUsed|=1<<m.b;kickLeaders();afterAction();return;}
  case NOMON:afterAction();return;
  case KEEPTR:keep(p,one(m.a));afterAction();return;}
 }
 void finalSorted(int p,int*s)const{for(int c=0;c<4;c++)s[c]=vp[p][c];std::sort(s,s+4);for(int t=tre[p];t>0;t--){s[0]++;for(int i=0;i<3&&s[i]>s[i+1];i++)std::swap(s[i],s[i+1]);}}
 // 1 for a win, 0 for a loss, an equal share for a tie at the top
 double result(int p)const{int a[4],b[4],tied=1;finalSorted(p,a);for(int q=0;q<NP;q++)if(q!=p){finalSorted(q,b);int i=0;while(i<4&&a[i]==b[i])i++;if(i<4&&a[i]<b[i])return 0;tied+=i==4;}return 1.0/tied;}
 // resample what player p cannot see: the others' hands and face-down discards, and the bag
 void determinize(int p,Rng&r){int pool[4];int n=0;for(int c=0;c<4;c++){pool[c]=bag[c];for(int o=0;o<NP;o++)if(o!=p)pool[c]+=hand[o][c]+disc[o][c];n+=pool[c];}
  auto take=[&](u8*dst){int k=dst[0]+dst[1]+dst[2]+dst[3];memset(dst,0,4);while(k--){int x=r.below(n);for(int c=0;c<4;c++){if(x<pool[c]){pool[c]--;n--;dst[c]++;break;}x-=pool[c];}}};
  for(int o=0;o<NP;o++)if(o!=p){take(hand[o]);take(disc[o]);}for(int c=0;c<4;c++)bag[c]=pool[c];rng=Rng(r.next());}
};
using State=StateT<2>;
inline std::string cs(int c){return std::string(1,'A'+c/W)+std::to_string(c%W+1);} // row letter + column number
static const char*CN[4]={"red","blue","green","black"};static const char*TN[4]={"temple","farm","market","settlement"};static const char*LN[4]={"priest","farmer","trader","king"};
template<int NP> inline std::string strT(const Move&m,const StateT<NP>*s){using std::string;auto t=[](int i){return std::to_string(i);};switch(m.t){case TILE:return string("place ")+TN[m.a]+" at "+cs(m.b);case LEADER:return string(s&&s->on(s->toMove(),m.a)?"move ":"place ")+LN[m.a]+" at "+cs(m.b);case WITHDRAW:return string("withdraw ")+LN[m.a];case CATA:return "catastrophe at "+cs(m.a);case SWAP:return "swap "+t(m.a)+" red, "+t(m.b)+" blue, "+t(m.c)+" green, "+t(m.d)+" black";case COMMIT:return "commit "+t(m.a)+" supporters";case WARCOL:return string("resolve ")+CN[m.a]+" war first";case MONUMENT:return string("build ")+CN[PAIR[m.b][0]]+"-"+CN[PAIR[m.b][1]]+" monument at "+cs(m.a);case NOMON:return s&&s->ph==ACTION?"pass":"decline monument";default:return "leave treasure at "+cs(m.a);}}
inline std::string str(const Move&m,const State*s=nullptr){return strT<2>(m,s);}
template<int NP> inline std::string str(const Move&m,const StateT<NP>*s){return strT<NP>(m,s);}
