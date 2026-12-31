#include "common.hpp"
using namespace std;
// Private: rules questions with answers. Each runs in its own process, so a crash counts as a wrong answer.
#define C(x,y) ((u8)cell(x,y))
namespace{
struct Bad{};
struct Case{bool sure;const char*src;const char*cert;function<bool()> f;};
vector<Case> cs_;
bool sane(const State&s){if((s.tile[B].minus(ST.river)).any()||((s.tile[R]|s.tile[G]|s.tile[K])&ST.river).any())return false;int n=0;BB t;for(int c=0;c<4;c++){n+=s.tile[c].count();t=t|s.tile[c];}if(t.count()!=n||s.leaders().count()!=0&&((s.leaders()&(t|s.flip|ST.river)).any()))return false;for(int p=0;p<2;p++)for(int c=0;c<4;c++)if(s.on(p,c)&&!s.temples(s.lcell[p][c]))return false;return s.tr.minus(s.tile[R]|s.flip).any()==false;}
bool legal(const State&s,Move m){if(!sane(s)){FILE*f=fopen((SEALED+"/private/insane.txt").c_str(),"a");fprintf(f,"%s\n",str(m,&s).c_str());fclose(f);}vector<Move> v;s.moves(v);for(auto&x:v)if(x==m)return true;return false;}
int kind(const State&s,int t){vector<Move> v;s.moves(v);int n=0;for(auto&m:v)n+=m.t==t;return n;}
void go(State&s,Move m){if(!legal(s,m))throw Bad{};s.apply(m);}
void com(State&s,int a,int d){if(s.ph!=ATT)throw Bad{};go(s,{COMMIT,(u8)a});if(s.ph!=DEF)throw Bad{};go(s,{COMMIT,(u8)d});}
int sum(const State&s,int p){return s.vp[p][0]+s.vp[p][1]+s.vp[p][2]+s.vp[p][3];}
// empty middle, three treasures parked far away, plain hands, full bag
struct Q{State s;Q(){s.init(99);for(int c=0;c<4;c++)s.tile[c]=BB();s.tr=BB();for(int x:{12,14,8})tr(x,x==8?0:10);// parked (8,0) is river: replaced below
  s.tile[R]=BB();s.tr=BB();tr(12,10);tr(14,10);tr(15,8);hand(0,2,1,1,1);hand(1,2,1,1,1);for(int c=0;c<4;c++)s.bag[c]=20;}
 Q&t(int k,int x,int y){s.tile[k].set(C(x,y));return*this;}Q&tr(int x,int y){s.tile[R].set(C(x,y));s.tr.set(C(x,y));return*this;}
 Q&l(int p,int k,int x,int y){s.lcell[p][k]=C(x,y);return*this;}Q&hand(int p,int r,int b,int g,int k){u8 h[4]={(u8)r,(u8)b,(u8)g,(u8)k};memcpy(s.hand[p],h,4);return*this;}
 Q&flip(int x,int y,int pair){for(int dx=0;dx<2;dx++)for(int dy=0;dy<2;dy++)s.flip.set(C(x+dx,y+dy));s.mon[s.nmon++]={C(x,y),(u8)pair};s.monUsed|=1<<pair;return*this;}
 Q&bag(int r,int b,int g,int k){u8 h[4]={(u8)r,(u8)b,(u8)g,(u8)k};memcpy(s.bag,h,4);return*this;}};
// two kingdoms facing each other across the gap (7,4): owner 0 on the left, 1 on the right
Q face(int col,int nl,int nr){Q q;q.t(R,3,5).l(0,col,3,4);for(int i=0;i<3;i++)q.t(i<nl?col:(col==K?G:K),4+i,4);q.t(R,11,3).l(1,col,11,4);for(int i=0;i<3;i++)q.t(i<nr?col:(col==K?G:K),10-i,4);return q;}
void add(bool sure,const char*cert,const char*src,function<bool()> f){cs_.push_back({sure,src,cert,f});}
void build(){
 const char*RB="rulebook (2nd ed. text as quoted by rulespal.com / ultraboardgames.com / FFG kn25 pdf)";const char*BGA="Board Game Arena game page summary";const char*GR="gamerules.com";const char*DE="German rulebook pdf (spiele4us) and spielen.de rules question";const char*OWN="own reading of the rules";const char*GC="gcbgb.ca rules summary";const char*BGG="BoardGameGeek posts (search summary)";
 // set-up
 add(1,"high",RB,[]{State s;s.init(5);return s.tr.count()==10&&s.tile[R].count()==10&&s.tr==s.tile[R];});
 add(1,"high",RB,[]{State s;s.init(6);return s.hc(0)==6&&s.hc(1)==6&&s.cats[0]==2&&s.cats[1]==2&&s.leaders().count()==0;});
 add(1,"high",RB,[]{State s;s.init(8);int want[4]={57,36,30,30};for(int c=0;c<4;c++)if(s.tile[c].count()+s.hand[0][c]+s.hand[1][c]+s.bag[c]!=want[c])return false;return true;});
 // tiles
 add(1,"high",RB,[]{Q q;return legal(q.s,{TILE,B,C(7,8)})&&!legal(q.s,{TILE,B,C(7,4)});});
 add(1,"high",RB,[]{Q q;return !legal(q.s,{TILE,R,C(7,8)})&&legal(q.s,{TILE,R,C(7,4)});});
 add(1,"high",RB,[]{Q q;return !legal(q.s,{TILE,G,C(5,7)})&&!legal(q.s,{TILE,K,C(5,7)})&&legal(q.s,{TILE,G,C(5,5)})&&legal(q.s,{TILE,K,C(5,5)});});
 add(1,"high",RB,[]{Q q;q.t(G,7,4);return !legal(q.s,{TILE,R,C(7,4)})&&!legal(q.s,{TILE,G,C(7,4)});});
 add(1,"high",RB,[]{Q q;go(q.s,{TILE,R,C(7,4)});return sum(q.s,0)+sum(q.s,1)==0&&q.s.tile[R].has(C(7,4));});
 add(1,"high",GR,[]{Q q;q.t(R,7,4).t(G,8,4);go(q.s,{TILE,G,C(9,4)});return sum(q.s,0)+sum(q.s,1)==0;});
 add(1,"high",RB,[]{Q q;q.t(R,7,4).l(1,G,7,3);go(q.s,{TILE,G,C(8,4)});return q.s.vp[1][G]==1&&sum(q.s,0)==0;});
 add(1,"high",RB,[]{Q q;q.t(R,7,4).l(1,K,7,3);go(q.s,{TILE,G,C(8,4)});return q.s.vp[1][G]==1&&q.s.vp[1][K]==0&&sum(q.s,0)==0;});
 add(1,"high",RB,[]{Q q;q.t(R,7,4).l(1,K,7,3).l(0,R,8,4);go(q.s,{TILE,R,C(7,5)});return q.s.vp[0][R]==1&&sum(q.s,1)==0;});
 add(1,"high",RB,[]{Q q;q.t(R,7,4).l(0,K,7,3);go(q.s,{TILE,K,C(8,4)});return q.s.vp[0][K]==1&&sum(q.s,0)==1;});
 add(1,"high",RB,[]{Q q;q.t(R,7,4).l(0,G,7,3);go(q.s,{TILE,R,C(8,4)});return sum(q.s,0)+sum(q.s,1)==0;}); // no king, no priest
 add(1,"high",RB,[]{Q q;q.t(R,5,4).l(0,G,5,3).t(R,7,4).l(1,K,7,3);go(q.s,{TILE,G,C(6,4)});return sum(q.s,0)+sum(q.s,1)==0&&q.s.ph==ACTION&&q.s.left==1&&q.s.tile[G].has(C(6,4));}); // joins, no conflict, no point
 add(1,"high",RB,[]{Q q;q.t(R,5,4).l(0,G,5,3).t(K,7,4).t(K,8,4);go(q.s,{TILE,G,C(6,4)});return q.s.vp[0][G]==1;}); // kingdom + region scores
 add(1,"high",RB,[]{Q q;q.t(R,6,4).l(0,K,5,4).t(R,8,4).l(0,G,9,4).t(R,7,3).l(1,R,7,2);return !legal(q.s,{TILE,G,C(7,4)})&&legal(q.s,{TILE,G,C(7,5)});});
 add(1,"medium",OWN,[]{Q q;q.t(R,6,4).l(0,K,5,4).t(R,8,4).l(1,G,9,4).t(R,7,3);return legal(q.s,{TILE,G,C(7,4)});}); // third area has no leader
 add(1,"high",RB,[]{Q q;q.t(R,7,4).l(0,G,7,3);go(q.s,{TILE,G,C(8,5)});return sum(q.s,0)==0;}); // corners do not touch
 add(1,"high",RB,[]{Q q;q.t(R,6,9).l(0,B,5,9);go(q.s,{TILE,B,C(6,8)});return q.s.vp[0][B]==1;}); // river and land squares touch
 add(1,"high",RB,[]{Q q;go(q.s,{TILE,R,C(7,4)});if(q.s.left!=1||q.s.toMove()!=0||q.s.hc(0)!=4)return false;go(q.s,{TILE,R,C(8,4)});return q.s.toMove()==1&&q.s.left==2&&q.s.hc(0)==6&&q.s.hc(1)==6;});
 // leaders
 add(1,"high",RB,[]{Q q;q.t(R,7,4);return legal(q.s,{LEADER,K,C(7,3)})&&!legal(q.s,{LEADER,K,C(8,3)})&&!legal(q.s,{LEADER,K,C(5,4)});});
 add(1,"high",RB,[]{Q q;q.t(R,6,9);return !legal(q.s,{LEADER,B,C(6,8)})&&legal(q.s,{LEADER,B,C(5,9)});});
 add(1,"high",RB,[]{Q q;q.t(R,6,4).l(1,K,5,4).t(R,8,4).l(1,G,9,4);return !legal(q.s,{LEADER,R,C(7,4)})&&legal(q.s,{LEADER,R,C(6,3)});});
 add(1,"medium",OWN,[]{Q q;q.t(R,6,4).l(1,K,5,4).t(R,8,4);return legal(q.s,{LEADER,R,C(7,4)});});
 add(1,"high",RB,[]{Q q;q.t(G,7,4).t(K,8,4);return !legal(q.s,{LEADER,G,C(7,3)})&&!legal(q.s,{LEADER,K,C(8,3)});});
 add(1,"high",RB,[]{Q q;q.flip(7,4,0);return !legal(q.s,{LEADER,R,C(7,3)})&&!legal(q.s,{LEADER,B,C(6,4)});});
 add(1,"high",GR,[]{Q q;q.t(R,7,4);go(q.s,{LEADER,R,C(7,3)});return sum(q.s,0)==0&&q.s.left==1&&q.s.on(0,R);});
 add(1,"high",RB,[]{Q q;q.t(R,7,4).t(R,3,4).l(0,R,7,3);go(q.s,{LEADER,R,C(3,5)});return q.s.lcell[0][R]==C(3,5)&&q.s.left==1&&!q.s.leaders().has(C(7,3));});
 add(1,"high",RB,[]{Q q;q.t(R,7,4).l(0,R,7,3);go(q.s,{WITHDRAW,R});return !q.s.on(0,R)&&q.s.left==1&&!legal(q.s,{WITHDRAW,R});});
 add(1,"high",RB,[]{Q q;q.t(R,7,4).l(1,K,7,3).t(R,8,4);return !legal(q.s,{LEADER,G,C(7,3)})&&!legal(q.s,{LEADER,G,C(8,4)});});
 add(1,"high",RB,[]{Q q;q.t(R,7,4).l(0,K,7,3);go(q.s,{LEADER,G,C(7,5)});return q.s.ph==ACTION&&q.s.on(0,K)&&q.s.on(0,G);});
 add(1,"high",RB,[]{Q q;q.t(R,7,4).l(1,K,7,3);go(q.s,{LEADER,G,C(7,5)});return q.s.ph==ACTION&&q.s.on(1,K)&&q.s.on(0,G);}); // different colours share a kingdom
 add(1,"medium",OWN,[]{Q q;q.t(R,7,4).l(0,R,7,3);go(q.s,{LEADER,R,C(8,4)});return q.s.ph==ACTION&&q.s.lcell[0][R]==C(8,4);}); // moving inside its own kingdom: no conflict with itself
 add(0,"medium",OWN,[]{Q q;q.t(R,6,4).l(0,K,6,3).t(R,8,4).l(1,G,8,3);return legal(q.s,{LEADER,K,C(7,4)});}); // lifted first, so only one kingdom is touched
 // revolts
 add(1,"high",BGA,[]{Q q;q.t(R,7,4).l(1,K,7,3);go(q.s,{LEADER,K,C(7,5)});com(q.s,0,0);return !q.s.on(0,K)&&q.s.on(1,K)&&q.s.vp[1][R]==1&&q.s.vp[1][K]==0;});
 add(1,"high",BGA,[]{Q q;q.t(R,7,4).l(1,K,7,3);go(q.s,{LEADER,K,C(7,5)});com(q.s,1,1);return !q.s.on(0,K)&&q.s.on(1,K);});
 add(1,"high",RB,[]{Q q;q.t(R,7,4).l(1,G,7,3);go(q.s,{LEADER,G,C(7,5)});com(q.s,2,1);return q.s.on(0,G)&&!q.s.on(1,G)&&q.s.vp[0][R]==1&&q.s.vp[0][G]==0;});
 add(1,"high",RB,[]{Q q;q.t(R,7,4).t(R,8,3).l(1,K,8,4);go(q.s,{LEADER,K,C(7,3)});if(q.s.base(0)!=2||q.s.base(1)!=2)return false;com(q.s,0,0);return !q.s.on(0,K);}); // both temples count for both
 add(1,"high",RB,[]{Q q;q.hand(0,3,1,1,1).t(R,7,4).l(1,G,7,3);go(q.s,{LEADER,G,C(7,5)});return q.s.ph==ATT&&q.s.toMove()==0&&kind(q.s,COMMIT)==4;}); // red only, 0 to 3
 add(1,"high",RB,[]{Q q;q.hand(0,2,1,1,1).hand(1,1,1,1,1).t(R,7,4).l(1,G,7,3);go(q.s,{LEADER,G,C(7,5)});go(q.s,{COMMIT,1});return q.s.toMove()==1&&kind(q.s,COMMIT)==2&&!legal(q.s,{COMMIT,2});});
 add(1,"high",RB,[]{Q q;q.t(R,7,4).l(1,G,7,3);go(q.s,{LEADER,G,C(7,5)});com(q.s,2,1);return q.s.hand[0][R]==0&&q.s.hand[1][R]==1;}); // both sides' supporters are gone
 add(1,"high",RB,[]{Q q;q.t(R,7,4).t(G,8,4).t(R,6,4).l(1,G,7,3);auto a=q.s;go(a,{LEADER,G,C(7,5)});com(a,2,0);for(int c=0;c<4;c++)if(!(a.tile[c]==q.s.tile[c]))return false;return true;});
 add(1,"high",RB,[]{Q q;q.t(R,7,4).l(1,K,7,3);go(q.s,{LEADER,K,C(7,5)});com(q.s,0,0);return q.s.left==1&&q.s.toMove()==0&&legal(q.s,{LEADER,K,C(7,5)});}); // beaten leader may be used again
 add(1,"high",RB,[]{Q q;q.t(R,7,4).l(1,K,7,3).t(R,3,4).l(0,K,3,5);go(q.s,{LEADER,K,C(7,5)});if(q.s.ph!=ATT)return false;com(q.s,0,1);return !q.s.on(0,K)&&!q.s.leaders().has(C(3,5));}); // moved into a revolt and lost
 add(1,"high",RB,[]{Q q;q.t(R,7,4).t(R,8,4).t(R,9,4).l(1,G,9,3);q.t(R,6,3);go(q.s,{LEADER,G,C(7,3)});return q.s.base(0)==2&&q.s.base(1)==1;}); // adjacent temples only, not all in the kingdom
 add(0,"medium","rulebook 'any number' v BGA summary: only if it brings the total above the opponent's",[]{Q q;q.hand(1,1,1,2,2).t(R,7,4).l(1,G,7,3);go(q.s,{LEADER,G,C(7,5)});go(q.s,{COMMIT,2});return legal(q.s,{COMMIT,1});}); // defender who cannot reach may still spend tiles
 // wars
 add(1,"high",RB,[]{Q q=face(G,2,1);go(q.s,{TILE,K,C(7,4)});if(q.s.ph!=ATT||!q.s.isWar||q.s.base(0)!=2||q.s.base(1)!=1)return false;com(q.s,0,0);return q.s.on(0,G)&&!q.s.on(1,G)&&q.s.vp[0][G]==2;});
 add(1,"high",RB,[]{Q q=face(K,2,2);go(q.s,{TILE,G,C(7,4)});com(q.s,0,0);return !q.s.on(0,K)&&q.s.on(1,K)&&q.s.vp[1][K]==3;});
 add(1,"high",RB,[]{Q q=face(G,2,2);go(q.s,{TILE,G,C(7,4)});if(q.s.base(0)!=2||q.s.base(1)!=2)return false;com(q.s,0,0);return !q.s.on(0,G)&&q.s.vp[1][G]==3&&q.s.tile[G].has(C(7,4));}); // joining tile helps nobody and stays
 add(1,"high",RB,[]{Q q=face(G,1,3);q.hand(0,1,0,3,1);go(q.s,{TILE,K,C(7,4)});if(kind(q.s,COMMIT)!=4)return false;com(q.s,3,0);return q.s.vp[0][G]==4&&q.s.hand[0][G]==0;}); // 1+3 beats 3; points 1 + 3 tiles, none for hand tiles
 add(1,"high",RB,[]{Q q=face(G,2,1);q.hand(1,2,1,2,1);go(q.s,{TILE,K,C(7,4)});com(q.s,0,2);return q.s.vp[1][G]==3&&!q.s.on(0,G)&&q.s.tile[G].count()==1;});
 add(1,"high",RB,[]{Q q=face(G,1,0);go(q.s,{TILE,K,C(7,4)});com(q.s,0,0);return q.s.vp[0][G]==1&&sum(q.s,0)==1;}); // beaten leader without followers: one point
 add(1,"high",RB,[]{Q q=face(G,3,1);int k0=q.s.tile[K].count(),r0=q.s.tile[R].count();go(q.s,{TILE,K,C(7,4)});com(q.s,0,0);return q.s.tile[K].count()==k0+1&&q.s.tile[R].count()==r0&&q.s.tile[G].count()==3;});
 add(1,"high",RB,[]{Q q=face(G,1,1);q.s.lcell[0][K]=C(2,5);q.s.lcell[1][R]=C(11,2);go(q.s,{TILE,K,C(7,4)});if(q.s.ph!=ATT||q.s.ccol!=G)return false;com(q.s,1,0);return q.s.ph==ACTION&&q.s.on(0,K)&&q.s.on(1,R);}); // only like colours fight
 add(1,"high",GC,[]{Q q=face(G,2,2);q.s.tile[R].set(C(3,5));q.s.lcell[0][K]=C(2,5);q.s.lcell[1][K]=C(11,2);go(q.s,{TILE,R,C(7,4)});return q.s.ph==WARCHOOSE&&q.s.toMove()==0&&kind(q.s,WARCOL)==2&&legal(q.s,{WARCOL,G})&&legal(q.s,{WARCOL,K});});
 add(1,"high",GC,[]{Q q=face(G,3,1);q.s.lcell[0][K]=C(2,5);q.s.lcell[1][K]=C(11,2);go(q.s,{TILE,R,C(7,4)});go(q.s,{WARCOL,G});com(q.s,0,0);if(q.s.ph!=ACTION)return true==false;return false;}); // placeholder, replaced below
 cs_.pop_back();
 add(1,"high",GC,[]{Q q;q.t(R,3,5).l(0,G,3,4).l(0,K,2,5).t(G,4,4).t(G,5,4).t(G,6,4).t(R,11,3).l(1,G,11,4).l(1,K,11,2).t(G,8,4).t(G,9,4).t(K,10,4);go(q.s,{TILE,R,C(7,4)});go(q.s,{WARCOL,G});com(q.s,0,0);return q.s.ph==ACTION&&q.s.on(0,K)&&q.s.on(1,K)&&q.s.vp[0][G]==3&&q.s.left==1;}); // first war cuts the link
 add(1,"high",GC,[]{Q q;q.t(R,3,5).l(0,G,3,4).l(0,K,2,5).t(G,4,4).t(G,5,4).t(K,6,4).t(R,11,3).l(1,G,11,4).l(1,K,11,2).t(K,8,4).t(K,9,4).t(G,10,4);go(q.s,{TILE,R,C(7,4)});go(q.s,{WARCOL,G});com(q.s,0,0);return !q.s.on(1,G)&&q.s.on(1,K)&&q.s.ph==ACTION;}); // removed tile next to beaten leader also cuts
 add(1,"high",GC,[]{Q q;q.t(R,3,5).l(0,G,3,4).l(0,K,2,5).t(G,4,4).t(G,5,4).t(K,6,4).t(R,11,3).l(1,G,11,4).l(1,K,11,2).t(K,8,4).t(K,9,4).t(K,10,4).t(K,11,5).t(G,12,3).t(K,10,3);go(q.s,{TILE,R,C(7,4)});go(q.s,{WARCOL,G});com(q.s,0,0);if(q.s.ph!=ATT||q.s.ccol!=K)return false;com(q.s,0,0);return !q.s.on(0,K)&&q.s.vp[1][K]==2&&q.s.vp[0][G]==2;}); // still joined: second war is fought
 add(1,"high",DE,[]{Q q;q.t(R,4,4).t(R,5,4).t(R,6,4).t(R,3,4).l(0,R,3,5).tr(8,4).t(R,9,4).t(R,10,4).l(1,R,10,5);go(q.s,{TILE,K,C(7,4)});com(q.s,0,0);return q.s.tile[R].has(C(8,4))&&q.s.tr.has(C(8,4))&&!q.s.tile[R].has(C(9,4))&&!q.s.tile[R].has(C(10,4))&&q.s.vp[0][R]==3;});
 add(1,"high",DE,[]{Q q;q.t(R,4,4).t(R,5,4).t(R,6,4).t(R,3,4).l(0,R,3,5).t(R,8,4).t(R,9,4).t(R,10,4).l(1,R,10,5).l(1,G,8,3);go(q.s,{TILE,K,C(7,4)});com(q.s,0,0);return q.s.tile[R].has(C(8,4))&&q.s.on(1,G)&&!q.s.tile[R].has(C(9,4))&&!q.s.tile[R].has(C(10,4))&&q.s.vp[0][R]==3;});
 add(1,"medium",DE,[]{Q q;q.t(R,4,4).t(R,5,4).t(R,3,4).l(0,R,3,5).t(K,6,4).t(K,8,4).t(R,9,4).l(1,R,9,5);go(q.s,{TILE,K,C(7,4)});com(q.s,0,0);return !q.s.tile[R].has(C(9,4))&&q.s.vp[0][R]==2;}); // the beaten priest does not protect his own temple
 add(1,"medium",DE,[]{Q q;q.t(R,4,4).t(R,5,4).t(R,3,4).t(R,2,4).l(0,R,3,5).t(K,6,4).t(K,8,4).t(R,9,4).l(1,R,9,5).l(0,G,9,3);q.s.lcell[0][G]=C(9,3);go(q.s,{TILE,K,C(7,4)});com(q.s,0,0);return q.s.tile[R].has(C(9,4))&&q.s.on(0,G)&&q.s.vp[0][R]==1;}); // winner's own leader there protects it too
 add(1,"high",RB,[]{Q q=face(K,3,1);q.s.tile[G].clr(C(9,4));q.s.tile[G].clr(C(8,4));q.s.tile[R].set(C(9,4));q.s.tile[R].set(C(8,4));int r0=q.s.tile[R].count();go(q.s,{TILE,G,C(7,4)});com(q.s,0,0);return q.s.tile[R].count()==r0&&q.s.vp[0][K]==2;}); // temples are safe in a king's war
 add(1,"high",RB,[]{Q q=face(G,1,1);q.hand(0,3,1,2,1);go(q.s,{TILE,K,C(7,4)});return kind(q.s,COMMIT)==3;}); // green only
 add(1,"high",RB,[]{Q q=face(G,1,1);go(q.s,{TILE,G,C(7,4)});com(q.s,0,0);return q.s.tile[G].has(C(7,4))&&q.s.ph==ACTION&&q.s.left==1&&q.s.toMove()==0;});
 add(1,"high",RB,[]{Q q;q.t(R,5,4).l(0,G,5,3).l(0,K,4,4).t(R,7,4).l(0,G,5,3).l(1,B,7,3);go(q.s,{TILE,K,C(6,4)});return sum(q.s,0)==0&&q.s.ph==ACTION;});
 // monuments
 add(1,"high",RB,[]{Q q;q.t(G,7,4).t(G,8,4).t(G,7,5);go(q.s,{TILE,G,C(8,5)});if(q.s.ph!=MON||q.s.toMove()!=0)return false;for(int m=0;m<6;m++)if(legal(q.s,{MONUMENT,C(7,4),(u8)m})!=(PAIR[m][0]==G||PAIR[m][1]==G))return false;return true;});
 add(1,"high",RB,[]{Q q;q.t(G,7,4).t(G,8,4).t(G,7,5);go(q.s,{TILE,G,C(8,5)});go(q.s,{NOMON});if(q.s.ph!=ACTION||q.s.left!=1)return false;go(q.s,{TILE,R,C(3,4)});return q.s.nmon==0&&q.s.ph==ACTION&&q.s.toMove()==1;}); // no late building
 add(1,"high",RB,[]{Q q;q.t(G,7,4).t(G,8,4).t(K,7,5);go(q.s,{TILE,G,C(8,5)});return q.s.ph==ACTION;});
 add(1,"high",RB,[]{Q q;q.t(R,6,4).l(0,G,5,4).t(G,7,4).t(G,8,4).t(G,7,5);go(q.s,{TILE,G,C(8,5)});if(q.s.vp[0][G]!=1)return false;go(q.s,{MONUMENT,C(7,4),3});return q.s.vp[0][G]==1&&q.s.nmon==1&&q.s.tile[G].count()==0;});
 add(1,"high",RB,[]{Q q;q.t(R,6,4).l(0,G,5,4).flip(7,4,3);q.s.left=1;go(q.s,{TILE,R,C(2,5)});return q.s.vp[0][G]==1&&sum(q.s,0)==1&&sum(q.s,1)==0;});
 add(1,"high",RB,[]{Q q;q.t(R,6,4).l(0,G,5,4).l(0,K,6,3).flip(7,4,5);q.s.left=1;go(q.s,{TILE,R,C(2,5)});return q.s.vp[0][G]==1&&q.s.vp[0][K]==1;});
 add(1,"high",RB,[]{Q q;q.t(R,6,4).l(0,K,5,4).flip(7,4,3);q.s.left=1;go(q.s,{TILE,R,C(2,5)});return sum(q.s,0)==0;}); // the king does not stand in at monuments
 add(1,"high",RB,[]{Q q;q.t(R,6,4).l(1,G,5,4).flip(7,4,3);q.s.left=1;go(q.s,{TILE,R,C(2,5)});return sum(q.s,1)==0;}); // only the player whose turn ends
 add(1,"high",RB,[]{Q q;q.t(R,6,4).l(0,G,5,4).flip(7,4,3);go(q.s,{TILE,R,C(2,5)});return sum(q.s,0)==0;}); // not after the first action
 add(1,"high",RB,[]{Q q;q.t(R,6,4).l(0,R,5,4).flip(7,4,0).flip(9,4,1);q.s.left=1;go(q.s,{TILE,G,C(2,5)});return q.s.vp[0][R]==2;});
 add(1,"high",RB,[]{Q q;q.t(R,7,4).t(R,8,4).t(R,7,5).l(1,K,7,3).l(1,G,9,4).t(R,9,3);go(q.s,{TILE,R,C(8,5)});go(q.s,{MONUMENT,C(7,4),0});return !q.s.on(1,K)&&q.s.on(1,G);});
 add(1,"high",RB,[]{Q q=face(G,1,3);q.s.tile[G].clr(C(9,4));q.s.tile[G].clr(C(8,4));q.flip(8,4,3);go(q.s,{TILE,K,C(7,4)});return q.s.ph==ATT&&q.s.base(0)==1&&q.s.base(1)==1;}); // turned tiles still join but give no strength
 add(1,"high",RB,[]{Q q;q.flip(7,4,0);return !legal(q.s,{CATA,C(7,4)})&&!legal(q.s,{CATA,C(8,5)})&&!legal(q.s,{TILE,R,C(8,5)});});
 add(1,"high",RB,[]{Q q;q.tr(7,4).t(R,8,4).t(R,7,5).l(0,R,6,4);go(q.s,{TILE,R,C(8,5)});go(q.s,{MONUMENT,C(7,4),0});return q.s.tr.has(C(7,4))&&q.s.tre[0]+q.s.tre[1]==0;});
 add(1,"medium",OWN,[]{Q q;q.flip(7,4,0);q.s.tr.set(C(7,4));q.t(R,10,4).l(0,G,11,4).tr(12,4);go(q.s,{TILE,G,C(9,4)});return q.s.tre[0]==1||q.s.ph==TREAS;}); // a treasure on a monument still counts
 add(1,"high",RB,[]{Q q;q.flip(3,4,1).t(R,7,4).t(R,8,4).t(R,7,5);go(q.s,{TILE,R,C(8,5)});return !legal(q.s,{MONUMENT,C(7,4),1})&&legal(q.s,{MONUMENT,C(7,4),0})&&legal(q.s,{MONUMENT,C(7,4),2});}); // each monument exists once
 add(1,"high",RB,[]{Q q;q.t(K,6,4).t(K,8,4).t(K,6,5).t(K,8,5).t(K,7,5);go(q.s,{TILE,K,C(7,4)});return legal(q.s,{MONUMENT,C(6,4),2})&&legal(q.s,{MONUMENT,C(7,4),2});});
 add(1,"high","rulebook quoted in search: a square that survives the conflict may be built",[]{Q q;q.t(R,3,5).l(0,K,3,4).t(K,4,4).t(G,5,4).t(G,6,4).t(G,6,5).t(G,7,5).t(R,9,3).l(1,K,9,4).t(R,8,4);go(q.s,{TILE,G,C(7,4)});if(q.s.ph!=ATT)return false;com(q.s,0,0);return q.s.ph==MON&&legal(q.s,{MONUMENT,C(6,4),1});});
 add(1,"high","rulebook quoted in search: a square that survives the conflict may be built",[]{Q q;q.t(R,3,5).l(0,G,3,4).t(K,4,4).t(G,5,4).t(G,6,4).t(G,5,5).t(R,9,3).l(1,G,9,4).t(G,8,4).t(G,8,5).t(G,7,5);q.t(G,9,5);go(q.s,{TILE,G,C(7,4)});if(q.s.ph!=ATT||q.s.base(1)!=4)return false;com(q.s,0,0);return q.s.ph==MON&&legal(q.s,{MONUMENT,C(7,4),1})&&q.s.on(1,G);});
 // catastrophes
 add(1,"high",RB,[]{Q q;return legal(q.s,{CATA,C(7,4)})&&legal(q.s,{CATA,C(7,8)});});
 add(1,"high",RB,[]{Q q;q.t(G,7,4);go(q.s,{CATA,C(7,4)});return !q.s.tile[G].has(C(7,4))&&q.s.cats[0]==1&&q.s.left==1&&!legal(q.s,{TILE,R,C(7,4)})&&!legal(q.s,{CATA,C(7,4)});});
 add(1,"high",RB,[]{Q q;q.tr(7,4).l(1,K,7,3);return !legal(q.s,{CATA,C(7,4)})&&!legal(q.s,{CATA,C(7,3)});});
 add(1,"high",RB,[]{Q q;q.t(R,7,4).l(1,K,7,3).l(0,G,8,4);go(q.s,{CATA,C(7,4)});return !q.s.on(1,K)&&!q.s.on(0,G)&&sum(q.s,0)==0;});
 add(1,"high",RB,[]{Q q;q.t(R,7,4);q.s.cat.set(C(7,3));return !legal(q.s,{LEADER,K,C(7,3)})&&legal(q.s,{LEADER,K,C(7,5)});});
 add(1,"high",RB,[]{Q q;q.t(R,5,4).l(0,K,5,3).t(G,6,4).t(R,7,4).l(1,G,7,3);go(q.s,{CATA,C(6,4)});go(q.s,{TILE,G,C(4,4)});return q.s.vp[0][G]==1&&q.s.vp[1][G]==0;}); // kingdom cut in two
 add(1,"high",RB,[]{Q q;go(q.s,{CATA,C(7,4)});go(q.s,{CATA,C(8,4)});q.s.cur=0;q.s.left=2;q.s.ph=ACTION;return q.s.cats[0]==0&&kind(q.s,CATA)==0;});
 add(1,"high",OWN,[]{Q q;q.s.tile[R].set(C(8,6));return legal(q.s,{CATA,C(8,6)});}); // a start temple whose treasure is gone
 // treasures
 add(1,"high",RB,[]{Q q;q.tr(5,4).tr(7,4).l(0,G,7,3);go(q.s,{TILE,K,C(6,4)});if(q.s.ph==TREAS)go(q.s,{KEEPTR,C(5,4)});return q.s.tre[0]==1&&(q.s.tr.has(C(5,4))!=q.s.tr.has(C(7,4)))&&q.s.tile[R].has(C(5,4))&&q.s.tile[R].has(C(7,4));});
 add(1,"high",RB,[]{Q q;q.tr(1,1).tr(3,1).l(0,G,3,0);go(q.s,{TILE,K,C(2,1)});return q.s.tre[0]==1&&!q.s.tr.has(C(1,1))&&q.s.tr.has(C(3,1));});
 add(1,"high",RB,[]{Q q;q.tr(5,4).tr(7,4).l(0,K,7,3).l(1,R,5,3);q.s.lcell[1][R]=255;go(q.s,{TILE,K,C(6,4)});return q.s.tre[0]+q.s.tre[1]==0&&q.s.ph==ACTION;}); // no trader
 add(1,"high",RB,[]{Q q;q.tr(5,4).tr(7,4).t(K,6,4);go(q.s,{LEADER,G,C(7,3)});if(q.s.ph==TREAS)go(q.s,{KEEPTR,C(5,4)});return q.s.tre[0]==1;});
 add(1,"high",RB,[]{Q q;q.tr(5,4).tr(7,4).l(1,G,7,3);go(q.s,{TILE,K,C(6,4)});if(q.s.ph==TREAS){vector<Move> v;q.s.moves(v);q.s.apply(v[0]);}return q.s.tre[1]==1&&q.s.tre[0]==0&&q.s.toMove()==0&&q.s.left==1;});
 add(0,"medium",OWN,[]{Q q;q.tr(5,4).tr(7,4).l(1,G,7,3);go(q.s,{TILE,K,C(6,4)});return q.s.ph==TREAS&&q.s.toMove()==1&&kind(q.s,KEEPTR)==2;}); // who picks
 add(1,"high",RB,[]{Q q;q.tr(5,4).l(0,G,5,3);go(q.s,{TILE,K,C(6,4)});return q.s.tre[0]==0&&q.s.tr.has(C(5,4));});
 add(1,"high",RB,[]{Q q;q.tr(4,4).tr(6,4).tr(8,4).l(0,G,8,3).t(K,5,4);go(q.s,{TILE,K,C(7,4)});if(q.s.ph==TREAS)go(q.s,{KEEPTR,C(4,4)});return q.s.tre[0]==2;});
 add(1,"medium",OWN,[]{Q q;q.tr(4,4).l(0,G,4,3).t(G,5,4).t(G,6,4).tr(8,4).l(1,G,8,3);go(q.s,{TILE,K,C(7,4)});if(q.s.ph!=ATT||q.s.tre[0]+q.s.tre[1])return false;com(q.s,0,0);if(q.s.ph==TREAS)go(q.s,{KEEPTR,C(4,4)});return q.s.tre[0]==1&&q.s.tre[1]==0;}); // taken after the war, by the winner
 add(0,"low",BGG,[]{Q q;q.t(R,7,4).t(R,8,4).t(R,7,5).tr(9,5).tr(6,4).l(0,G,7,3);q.s.tile[R].clr(C(6,4));q.s.tile[R].set(C(6,4));q.s.lcell[0][G]=C(7,3);go(q.s,{TILE,R,C(8,5)});go(q.s,{MONUMENT,C(7,4),1});return !q.s.on(0,G)&&q.s.tre[0]==0;}); // monument first, trader leaves before taking
 // end of the game and scoring
 add(1,"high","rulebook; boardgamesbot.com how-to-play",[]{Q q;q.s.tr.clr(C(12,10));go(q.s,{TILE,R,C(7,4)});if(q.s.ph!=ACTION||q.s.toMove()!=0)return false;go(q.s,{TILE,R,C(8,4)});return q.s.ph==OVER;});
 add(1,"high",RB,[]{Q q;go(q.s,{TILE,R,C(7,4)});go(q.s,{TILE,R,C(8,4)});return q.s.ph==ACTION&&q.s.toMove()==1;}); // three left: play on
 add(1,"high",RB,[]{Q q;q.bag(0,0,0,0);go(q.s,{TILE,R,C(7,4)});if(q.s.ph!=ACTION)return false;go(q.s,{TILE,R,C(8,4)});return q.s.ph==OVER;});
 add(1,"medium",OWN,[]{Q q;q.hand(1,3,1,1,1);q.hand(0,2,2,1,1);q.bag(1,1,0,0);go(q.s,{TILE,R,C(7,4)});go(q.s,{TILE,R,C(8,4)});return q.s.ph!=OVER&&q.s.nbag()==0;}); // last tiles just suffice
 add(0,"medium","rulebook 'immediately'; boardgamesbot.com says the turn is finished",[]{Q q;q.bag(1,0,0,0);q.hand(0,2,2,1,1);go(q.s,{SWAP,2,0,0,0});return q.s.ph==OVER;});
 add(1,"high",OWN,[]{Q q;q.s.tr.clr(C(12,10));q.t(R,6,4).l(0,G,5,4).flip(7,4,3);q.s.left=1;go(q.s,{TILE,R,C(2,5)});return q.s.ph==OVER&&q.s.vp[0][G]==1;}); // monument points still count on the last turn
 add(1,"high",BGA,[]{Q q;u8 a[4]={9,9,9,2},b[4]={3,3,3,3};memcpy(q.s.vp[0],a,4);memcpy(q.s.vp[1],b,4);return q.s.result(1)==1&&q.s.result(0)==0;});
 add(1,"high",RB,[]{Q q;u8 a[4]={3,8,4,3},b[4]={5,3,3,9};memcpy(q.s.vp[0],a,4);memcpy(q.s.vp[1],b,4);return q.s.result(0)==0&&q.s.result(1)==1;}); // 3,3,4,8 v 3,3,5,9
 add(1,"high",RB,[]{Q q;u8 a[4]={2,7,4,7},b[4]={4,4,4,4};memcpy(q.s.vp[0],a,4);memcpy(q.s.vp[1],b,4);q.s.tre[0]=2;return q.s.result(0)==1;}); // 4,4,7,7 v 4,4,4,4
 add(1,"high",RB,[]{Q q;u8 a[4]={1,2,6,6},b[4]={3,3,3,6};memcpy(q.s.vp[0],a,4);memcpy(q.s.vp[1],b,4);q.s.tre[0]=3;return q.s.result(0)==0;}); // 3,3,6,6 beats 3,3,3,6 -> corrected below
 cs_.pop_back();
 add(1,"high",RB,[]{Q q;u8 a[4]={1,2,6,6},b[4]={3,3,3,6};memcpy(q.s.vp[0],a,4);memcpy(q.s.vp[1],b,4);q.s.tre[0]=3;return q.s.result(0)==1;});
 add(1,"high",RB,[]{Q q;u8 a[4]={5,6,7,8},b[4]={8,7,6,5};memcpy(q.s.vp[0],a,4);memcpy(q.s.vp[1],b,4);return q.s.result(0)==0.5&&q.s.result(1)==0.5;});
 // exchanging
 add(1,"high",RB,[]{Q q;q.hand(0,1,2,1,2);go(q.s,{SWAP,1,2,1,2});return q.s.hc(0)==6&&q.s.left==1&&q.s.nbag()==74;});
 add(1,"high",RB,[]{Q q;q.hand(0,2,2,1,1);return kind(q.s,SWAP)==3*3*2*2-1&&legal(q.s,{SWAP,0,1,0,0});});
 add(0,"medium","ultraboardgames/gamerules: hands filled at the end of the turn",[]{Q q;q.t(R,7,4).l(1,G,7,3);go(q.s,{LEADER,G,C(7,5)});com(q.s,2,2);if(q.s.hc(1)!=3)return false;go(q.s,{TILE,K,C(3,4)});return q.s.hc(1)==6&&q.s.hc(0)==6;});
}}
int run_rules(){build();int ok[2]={},n[2]={};ofstream priv(SEALED+"/private/rules_failed.txt"),src(SEALED+"/private/rules_sources.txt");
 for(size_t i=0;i<cs_.size();i++){fflush(stdout);pid_t c=fork();if(!c){alarm(20);bool r=false;try{r=cs_[i].f();}catch(...){r=false;}_exit(r?0:1);}int st=0;waitpid(c,&st,0);bool g=WIFEXITED(st)&&WEXITSTATUS(st)==0;ok[cs_[i].sure]+=g;n[cs_[i].sure]++;if(!g)priv<<i+1<<(cs_[i].sure?" certain":" disputed")<<"\n";src<<i+1<<"\t"<<(cs_[i].sure?"certain":"disputed")<<"\t"<<cs_[i].cert<<"\t"<<cs_[i].src<<"\n";}
 printf("RULES: certain %d of %d right; disputed %d of %d as we read them\n",ok[1],n[1],ok[0],n[0]);return 0;}
