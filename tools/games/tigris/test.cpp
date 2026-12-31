#include "bots.hpp"
int fails=0,checks=0;
#define CHECK(x) do{checks++;if(!(x)){fails++;printf("FAIL line %d: %s\n",__LINE__,#x);}}while(0)
static State blank(){State s;s.init(7);s.tile[R]=BB();s.tr=BB();for(int p=0;p<2;p++)for(int c=0;c<4;c++)s.hand[p][c]=0;/* far-off treasures so the game does not end */for(int c:{cell(0,10),cell(2,10),cell(4,10)}){s.tile[R].set(c);s.tr.set(c);}return s;}
template<int NP> static StateT<NP> blankN(){StateT<NP> s;s.init(7);s.tile[R]=BB();s.tr=BB();memset(s.hand,0,sizeof s.hand);for(int c:{cell(0,10),cell(2,10),cell(4,10)}){s.tile[R].set(c);s.tr.set(c);}return s;}
static int cnt(const State&s,int t){std::vector<Move> v;s.moves(v);int n=0;for(auto&m:v)n+=m.t==t;return n;}
static bool legal(const State&s,Move m){std::vector<Move> v;s.moves(v);for(auto&x:v)if(x==m)return true;return false;}
// slow independent region finder
static void slow(const State&s,int c,std::vector<char>&seen){auto linked=[&](int k){for(int i=0;i<4;i++)if(s.tile[i].has(k))return true;if(s.flip.has(k)||s.unif.has(k))return true;for(int p=0;p<2;p++)for(int i=0;i<4;i++)if(s.lcell[p][i]==k)return true;return false;};if(!linked(c)||seen[c])return;seen[c]=1;int x=c%16,y=c/16;if(x>0)slow(s,c-1,seen);if(x<15)slow(s,c+1,seen);if(y>0)slow(s,c-16,seen);if(y<10)slow(s,c+16,seen);}
template<int NP> static void playOut(){for(int g=0;g<60;g++){StateT<NP> s;s.init(g);Rng r(g);int guard=0;std::vector<Move> v;while(s.ph!=OVER&&guard++<5000){s.moves(v);Move m=v[r.below(v.size())];if(m.t==SWAP||m.t==CATA)m=v[r.below(v.size())];s.apply(m);
 if(s.ph!=ACTION)continue;for(int p=0;p<NP;p++)for(int c=0;c<4;c++)if(s.on(p,c)){CHECK(s.temples(s.lcell[p][c])>0);BB f=flood(one(s.lcell[p][c]),s.link());for(int q=0;q<p;q++)CHECK(!(s.on(q,c)&&f.has(s.lcell[q][c])));if(c==G)CHECK((f&s.tr).count()<=1);}}
 CHECK(s.ph==OVER);double z=0;for(int p=0;p<NP;p++)z+=s.result(p);CHECK(z>.999&&z<1.001);}}
int main(){
 playOut<2>();playOut<3>();playOut<4>();
 {State s;s.init(1);CHECK(s.tile[R].count()==10&&s.tr.count()==10);CHECK((s.tr&ST.corner).count()==4);CHECK(s.nbag()==153-10-12);CHECK(ST.river.count()==41);CHECK(s.hc(0)==6&&s.hc(1)==6);CHECK((ST.start&ST.river).count()==0);}
 {// tile terrain, scoring by leader, by king, and none
  State s=blank();int t=cell(8,4);s.tile[R].set(t);s.lcell[1][K]=cell(9,4);s.hand[0][G]=2;s.hand[0][B]=1;s.hand[0][K]=1;
  CHECK(!legal(s,{TILE,B,(u8)cell(8,5)}));CHECK(legal(s,{TILE,B,(u8)cell(7,8)}));CHECK(!legal(s,{TILE,G,(u8)cell(7,8)}));
  State a=s;a.apply({TILE,G,(u8)cell(8,5)});CHECK(a.vp[1][G]==1&&a.left==1); // king collects
  a=s;a.lcell[0][G]=cell(8,3);a.apply({TILE,G,(u8)cell(8,5)});CHECK(a.vp[0][G]==1&&a.vp[1][G]==0); // trader beats king
  a=s;a.apply({TILE,G,(u8)cell(2,1)});CHECK(a.vp[0][G]+a.vp[1][G]==0);}
 {// leader placement: temple needed, no river, no joining kingdoms
  State s=blank();s.tile[R].set(cell(8,4));s.tile[R].set(cell(10,4));s.lcell[1][K]=cell(8,3);s.lcell[1][G]=cell(10,3);
  CHECK(!legal(s,{LEADER,R,(u8)cell(9,4)}));CHECK(legal(s,{LEADER,R,(u8)cell(7,4)}));CHECK(!legal(s,{LEADER,R,(u8)cell(6,4)}));CHECK(!legal(s,{WITHDRAW,R}));CHECK(!legal(s,{LEADER,R,(u8)cell(9,3)}));
  s.tile[R].set(cell(7,7));CHECK(!legal(s,{LEADER,R,(u8)cell(7,8)}));}
 {// revolt: ties to defender; winner gets one red; supporters spent
  State s=blank();s.tile[R].set(cell(8,4));s.tile[R].set(cell(9,5));s.lcell[1][K]=cell(9,4);s.hand[0][R]=3;s.hand[1][R]=1; // king at 9,4 touches both temples
  s.apply({LEADER,K,(u8)cell(8,5)});CHECK(s.ph==ATT&&s.toMove()==0);CHECK(s.base(0)==2&&s.base(1)==2);State t=s;
  t.apply({COMMIT,0});CHECK(t.toMove()==1);t.apply({COMMIT,0});CHECK(!t.on(0,K)&&t.on(1,K)&&t.vp[1][R]==1);
  t=s;t.apply({COMMIT,2});t.apply({COMMIT,1});CHECK(t.on(0,K)&&!t.on(1,K)&&t.vp[0][R]==1&&t.hand[0][R]==1&&t.hand[1][R]==0);}
 {// war: green; loser loses leader and all green tiles on own side; points = 1 + tiles; joining tile scores nothing; hand tiles do not score
  State s=blank();for(int x:{1,2,3})s.tile[G].set(cell(x+4,4));s.tile[R].set(cell(4,4));s.lcell[0][G]=cell(4,5);
  s.tile[G].set(cell(9,4));s.tile[G].set(cell(10,4));s.tile[R].set(cell(11,4));s.lcell[1][G]=cell(11,5);s.lcell[1][K]=cell(11,3);
  s.hand[0][K]=1;s.hand[1][G]=1;s.apply({TILE,K,(u8)cell(8,4)});CHECK(s.ph==ATT&&s.isWar&&s.ccol==G&&s.base(0)==3&&s.base(1)==2);
  State t=s;t.apply({COMMIT,0});t.apply({COMMIT,0});CHECK(t.vp[0][G]==3&&!t.on(1,G)&&t.on(1,K)&&!t.tile[G].has(cell(9,4))&&t.tile[G].has(cell(7,4))&&t.tile[K].has(cell(8,4))&&t.vp[1][K]+t.vp[0][K]==0&&t.left==1);
  t=s;t.apply({COMMIT,0});t.apply({COMMIT,1});CHECK(t.vp[1][G]==4&&t.tile[G].count()==2&&!t.on(0,G));} // 3+0 v 2+1 tie -> defender
 {// red war spares treasure temples and temples next to other leaders
  State s=blank();s.tile[R].set(cell(4,4));s.lcell[0][R]=cell(4,5);for(int x:{5,6,7})s.tile[R].set(cell(x,4));
  for(int x:{9,10,11})s.tile[R].set(cell(x,4));s.lcell[1][R]=cell(12,4);s.lcell[1][G]=cell(11,5);s.tr.set(cell(10,4));s.hand[0][K]=1;
  s.apply({TILE,K,(u8)cell(8,4)});CHECK(s.base(0)==4&&s.base(1)==3);s.apply({COMMIT,0});s.apply({COMMIT,0});CHECK(s.vp[0][R]==2&&!s.tile[R].has(cell(9,4))&&s.tile[R].has(cell(10,4))&&s.tile[R].has(cell(11,4))&&s.on(1,G));}
 {// two wars: active player orders them; first war can cut the kingdom and cancel the second
  State s=blank();s.tile[R].set(cell(4,4));s.tile[G].set(cell(5,4));s.tile[G].set(cell(6,4));s.lcell[0][G]=cell(4,5);s.lcell[0][K]=cell(4,3);
  s.tile[G].set(cell(8,4));s.tile[R].set(cell(9,4));s.lcell[1][G]=cell(9,5);s.lcell[1][K]=cell(9,3);s.hand[0][R]=1;s.apply({TILE,R,(u8)cell(7,4)});
  CHECK(s.ph==WARCHOOSE&&cnt(s,WARCOL)==2);s.apply({WARCOL,G});s.apply({COMMIT,0});s.apply({COMMIT,0});CHECK(s.ph==ACTION&&s.on(0,K)&&s.on(1,K)&&s.vp[0][G]==2);}
 {// a tile may not join three kingdoms
  State s=blank();s.tile[R].set(cell(7,4));s.lcell[0][K]=cell(6,4);s.tile[R].set(cell(9,4));s.lcell[0][G]=cell(10,4);s.tile[R].set(cell(8,3));s.lcell[1][R]=cell(8,2);s.hand[0][K]=1;CHECK(!legal(s,{TILE,K,(u8)cell(8,4)}));CHECK(legal(s,{TILE,K,(u8)cell(8,5)}));}
 {// monument: flip, stranded leader returns, income at own turn end only
  State s=blank();for(int c:{cell(8,4),cell(9,4),cell(8,5)})s.tile[R].set(c);s.lcell[1][G]=cell(10,4);s.tile[R].set(cell(7,4));s.lcell[0][R]=cell(7,3);s.hand[0][R]=1;s.bag[R]=40;
  s.apply({TILE,R,(u8)cell(9,5)});CHECK(s.ph==MON&&cnt(s,MONUMENT)==3&&cnt(s,NOMON)==1);CHECK(s.vp[0][R]==1);State d=s;d.apply({NOMON});CHECK(d.left==1&&d.nmon==0);
  s.apply({MONUMENT,(u8)cell(8,4),1});CHECK(!s.on(1,G)&&s.on(0,R)&&s.flip.count()==4);s.apply({WITHDRAW,R});CHECK(s.cur==1&&s.vp[0][R]==1);
  State q=d;q.nmon=1;q.mon[0]={(u8)cell(8,4),1};q.flip.set(cell(8,4));q.tile[R].clr(cell(8,4));q.hand[0][R]=1;q.left=1;q.apply({SWAP,1,0,0,0});CHECK(q.vp[0][R]==2&&q.vp[1][G]==0);q.left=1;q.apply({SWAP,(u8)q.hand[1][R],(u8)q.hand[1][B],(u8)q.hand[1][G],(u8)q.hand[1][K]});CHECK(q.vp[1][G]==1&&q.vp[0][R]==2);}
 {// treasures: trader takes all but one, corner ones first; catastrophe rules
  State s=blank();int c=cell(1,1);s.tile[R].set(c);s.tr.set(c);s.tile[R].set(cell(3,1));s.tr.set(cell(3,1));s.lcell[1][G]=cell(3,2);s.hand[0][K]=1;s.apply({TILE,K,(u8)cell(2,1)});CHECK(s.tre[1]==1&&!s.tr.has(c)&&s.tr.has(cell(3,1)));
  CHECK(!legal(s,{CATA,(u8)cell(3,1)}));CHECK(legal(s,{CATA,(u8)c}));CHECK(!legal(s,{CATA,(u8)cell(3,2)}));
  State t=blank();t.tile[R].set(cell(8,4));t.lcell[1][K]=cell(8,5);t.apply({CATA,(u8)cell(8,4)});CHECK(!t.on(1,K)&&t.cats[0]==1&&t.cat.has(cell(8,4)));t.hand[0][R]=1;CHECK(!legal(t,{TILE,R,(u8)cell(8,4)}));
  State u=blank();u.tile[R].set(cell(5,4));u.tr.set(cell(5,4));u.tile[R].set(cell(7,4));u.tr.set(cell(7,4));u.lcell[1][G]=cell(7,5);u.hand[0][K]=1;u.apply({TILE,K,(u8)cell(6,4)});CHECK(u.ph==TREAS&&u.toMove()==1&&cnt(u,KEEPTR)==2);u.apply({KEEPTR,(u8)cell(5,4)});CHECK(u.tre[1]==1&&u.tr.has(cell(5,4))&&u.toMove()==0&&u.left==1);}
 {// end of game and scoring
  State s=blank();s.tr.clr(cell(0,10));s.left=1;s.hand[0][R]=1;s.apply({SWAP,1,0,0,0});CHECK(s.ph==OVER);
  State a=blank();u8 x[4]={5,3,9,4},y[4]={4,4,4,4};memcpy(a.vp[0],x,4);memcpy(a.vp[1],y,4);CHECK(a.result(1)==1);a.tre[0]=1;CHECK(a.result(0)==1);a.tre[1]=4;CHECK(a.result(1)==1);
  State b=blank();for(int c=0;c<4;c++)b.bag[c]=0;b.bag[R]=2;b.hand[0][K]=3;b.apply({SWAP,0,0,0,3});CHECK(b.ph==OVER);}
 {// a swap draws exactly as many tiles as were given up, so it cannot run the bag dry by refilling the rest of the hand
  State s=blank();for(int c=0;c<4;c++)s.bag[c]=0;s.bag[B]=2;s.hand[0][K]=3;s.hand[1][K]=6;State t=s;t.apply({SWAP,0,0,0,2});CHECK(t.ph==ACTION&&t.left==1&&t.hc(0)==3&&t.hand[0][B]==2&&t.nbag()==0);
  // as the second action: monument points come before the refill that ends the game
  s.tile[R].set(cell(8,3));s.lcell[0][R]=cell(9,3);s.flip.set(cell(9,4));s.nmon=1;s.mon[0]={(u8)cell(9,4),0};s.left=1;t=s;t.apply({SWAP,0,0,0,2});CHECK(t.ph==OVER&&t.vp[0][R]==1);
  t=s;t.apply({SWAP,0,0,0,3});CHECK(t.ph==OVER&&t.vp[0][R]==0);} // too few for the swap itself: over at once (RULES.md, dispute D1)
 {// nothing legal: pass, and only then
  State s=blank();CHECK(cnt(s,NOMON)==0);for(int c=0;c<N;c++)if(!s.tile[R].has(c))s.cat.set(c);s.cats[0]=0;std::vector<Move> v;s.moves(v);CHECK(v.size()==1&&v[0].t==NOMON);s.apply(v[0]);CHECK(s.ph==ACTION&&s.left==1&&s.cur==0);}
 {// three treasures meet: the trader keeps one, and never a bordered one while another is there
  State s=blank();for(int c:{cell(1,1),cell(3,1),cell(5,1)}){s.tile[R].set(c);s.tr.set(c);}s.tile[R].set(cell(2,1));s.lcell[0][G]=cell(5,2);s.lcell[0][K]=cell(1,2);s.hand[0][R]=1;s.tile[R].set(cell(3,2));s.tr.clr(cell(3,1));s.tr.set(cell(3,2));
  s.tr.set(cell(2,1));s.apply({TILE,R,(u8)cell(4,1)});CHECK(s.ph==TREAS&&cnt(s,KEEPTR)==3&&!legal(s,{KEEPTR,(u8)cell(1,1)}));s.apply({KEEPTR,(u8)cell(5,1)});CHECK(s.tre[0]==3&&s.tr.has(cell(5,1)));}
 {// four players: hands, bag, turn order
  StateT<4> s;s.init(3);CHECK(s.nbag()==143-24);for(int p=0;p<4;p++)CHECK(s.hc(p)==6&&s.cats[p]==2);for(int p=0;p<5;p++){CHECK(s.cur==p%4);for(int k=0;k<2;k++){Move m{SWAP};m.a=s.hand[s.cur][0];m.b=s.hand[s.cur][1];m.c=s.hand[s.cur][2];m.d=s.hand[s.cur][3];s.apply(m);}}}
 for(int cur=0;cur<4;cur++){// a war between players 1 and 3: the first of them round from the active player attacks; ties go to the defender
  auto s=blankN<4>();s.tile[R].set(cell(6,4));s.tile[K].set(cell(7,4));s.lcell[1][K]=cell(6,3);s.lcell[0][G]=cell(6,5);s.tile[R].set(cell(10,4));s.tile[K].set(cell(9,4));s.lcell[3][K]=cell(10,3);s.lcell[2][G]=cell(10,5);
  s.cur=cur;s.hand[cur][R]=1;s.hand[1][K]=s.hand[3][K]=2;s.apply({TILE,R,(u8)cell(8,4)});CHECK(s.ph==WARCHOOSE&&s.toMove()==cur);s.apply({WARCOL,K});int a=cur==2||cur==3?3:1,d=4-a;
  CHECK(s.ph==ATT&&s.toMove()==a);s.apply({COMMIT,1});CHECK(s.ph==DEF&&s.toMove()==d);auto t=s;s.apply({COMMIT,1});CHECK(s.on(d,K)&&!s.on(a,K)&&s.vp[d][K]==2&&s.vp[a][K]==0);
  int g=cur==1||cur==2?2:0;CHECK(s.ph==ACTION||s.toMove()==g); // removing the settlement cut the kingdoms, so the traders do not fight
  CHECK(s.ph==ACTION&&s.on(0,G)&&s.on(2,G)&&s.cur==cur&&s.left==1);t.apply({COMMIT,0});CHECK(t.on(a,K)&&t.vp[a][K]==2);}
 {// three players: a revolt against either of the others; points go to whoever owns the leader; a tie at the top is shared
  auto s=blankN<3>();s.tile[R].set(cell(8,4));s.lcell[2][K]=cell(9,4);s.hand[0][R]=1;s.apply({LEADER,K,(u8)cell(7,4)});CHECK(s.ph==ATT&&s.toMove()==0);s.apply({COMMIT,0});CHECK(s.toMove()==2);s.apply({COMMIT,0});CHECK(s.vp[2][R]==1&&!s.on(0,K));
  s.apply({TILE,R,(u8)cell(8,5)});CHECK(s.vp[2][R]==2&&s.cur==1&&s.hc(0)==6&&s.hc(1)==6&&s.hc(2)==6);
  memset(s.vp,0,sizeof s.vp);CHECK(s.result(0)>.33&&s.result(0)<.34);for(int p:{0,2})for(int c=0;c<4;c++)s.vp[p][c]=2;CHECK(s.result(0)==.5&&s.result(1)==0);s.vp[2][G]=3;CHECK(s.result(2)==1&&s.result(0)==0);
  Rng r(1);auto t=s;t.determinize(1,r);CHECK(t.hc(0)==6&&!memcmp(t.hand[1],s.hand[1],4)&&t.nbag()==s.nbag());}
 // random-play invariants
 long steps=0;for(int g=0;g<400;g++){State s;s.init(g);RandomBot r(g);int guard=0;while(s.ph!=OVER&&guard++<5000){Move m=r.pick(s);int tb=s.tre[0]+s.tre[1]+s.tr.count();s.apply(m);steps++;
   if(s.ph!=ACTION)continue;CHECK(tb==10&&s.tre[0]+s.tre[1]+s.tr.count()==10);CHECK(s.tr.minus(s.tile[R]|s.flip).any()==false);BB ld=s.leaders();int nl=0;for(int p=0;p<2;p++)for(int c=0;c<4;c++)if(s.on(p,c)){nl++;CHECK(s.temples(s.lcell[p][c])>0);CHECK(!ST.river.has(s.lcell[p][c]));}CHECK(ld.count()==nl);
   CHECK((s.tile[B].minus(ST.river)).any()==false);CHECK(((s.tile[R]|s.tile[G]|s.tile[K])&ST.river).any()==false);int tot=0;for(int c=0;c<4;c++)tot+=s.tile[c].count()+s.hand[0][c]+s.hand[1][c]+s.bag[c]+s.disc[0][c]+s.disc[1][c];CHECK(tot+s.flip.count()<=153);
   BB lk=s.link();for(int p=0;p<2;p++)for(int c=0;c<4;c++)if(s.on(p,c)){BB f=flood(one(s.lcell[p][c]),lk);std::vector<char> seen(176,0);slow(s,s.lcell[p][c],seen);bool ok=true;for(int k=0;k<176;k++)ok&=(bool)seen[k]==f.has(k);CHECK(ok);if(p==0&&s.on(1,c))CHECK(!f.has(s.lcell[1][c]));if(c==G)CHECK((f&s.tr).count()<=1);}}
   CHECK(s.ph==OVER);}
 printf("%d checks, %d failed, %ld random steps in 400 games\n",checks,fails,steps);return fails>0;}
