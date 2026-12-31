#include "common.hpp"
using namespace std;
// Exhaustive proof: can the side to move force a won finished game before its turn is over, whatever the hidden tiles are?
// Opponent replies: every supporter count their hidden hand could hold, and every treasure choice.
static const State noTiles(State s,int c,int k){s.hand[s.cur][c]-=k;return s;}
static State withHand(const State&s,int o,int col,int n){State t=s;int pool[4];int tot=s.hc(o);for(int c=0;c<4;c++)pool[c]=s.hand[o][c]+s.bag[c]+s.disc[o][c];int h[4]={};h[col]=n;int left=tot-n;for(int c=0;c<4&&left>0;c++)if(c!=col){int k=min(left,pool[c]);h[c]=k;left-=k;}
 int nd=0;for(int c=0;c<4;c++)nd+=s.disc[o][c];for(int c=0;c<4;c++){t.hand[o][c]=h[c];int k=min(nd,pool[c]-h[c]);nd-=k;t.disc[o][c]=k;t.bag[c]=pool[c]-h[c]-k;}return t;} // every hidden tile stays in play, so a second conflict in the same turn sees all of them
static bool PEEK=false; // planted fault: trust the opponent's real hand
static bool force(const State&s,int me,bool&war);
static bool afterMove(const State&s,const Move&m,int me,bool&war){State t=s;t.apply(m);return force(t,me,war);}
static bool force(const State&s,int me,bool&war){if(s.ph==OVER)return s.result(me)==1;if(s.ph==ACTION&&s.toMove()!=me)return false;int p=s.toMove();
 if(p!=me){if(s.ph==DEF){int c=s.isWar?s.ccol:R,o=p;int mx=min(s.hc(o),(int)s.hand[o][c]+s.bag[c]+s.disc[o][c]);if(PEEK)mx=s.hand[o][c];for(int n=0;n<=mx;n++){State t=PEEK?s:withHand(s,o,c,n);if(!afterMove(t,{COMMIT,(u8)n},me,war))return false;}return true;}
  vector<Move> v;s.moves(v);for(auto&m:v)if(!afterMove(s,m,me,war))return false;return true;}
 vector<Move> v;s.moves(v,true);bool size[8]={};if(s.ph==ATT||s.ph==DEF)war=true;
 // last action, more than two treasures out and a full bag: only a placement can bring treasures to a trader, so nothing else can end the game
 bool only=s.ph==ACTION&&s.left==1&&s.tr.count()>2&&s.nbag()>=14;BB lk;if(only)lk=s.link();
 for(auto&m:v){if(m.t==SWAP&&s.left==1){int k=m.a+m.b+m.c+m.d;if(size[k])continue;size[k]=true;} // on the last action only the number exchanged matters
  if(only){if(m.t!=TILE&&m.t!=LEADER)continue;if(m.t==LEADER&&m.a!=G&&!s.on(me,m.a)&&0)continue;BB r=flood(one(m.b),lk|one(m.b));if((r&s.tr).count()<s.tr.count()-1)continue;}if(m.t==SWAP&&s.left>=2){int k=m.a+m.b+m.c+m.d;if(s.nbag()>=k){if(s.nbag()-k<6&&s.result(me)==1)return true;State t=s;const u8 e[4]={m.a,m.b,m.c,m.d};for(int c=0;c<4;c++)t=noTiles(t,c,e[c]);t.left--;if(force(t,me,war))return true;continue;}}
  if(afterMove(s,m,me,war))return true;}
 return false;}
static bool wins(const State&s,const Move&m,bool&w){int me=s.toMove();if(m.t==SWAP&&s.left>=2&&s.nbag()>=m.a+m.b+m.c+m.d){if(s.nbag()-(m.a+m.b+m.c+m.d)<6&&s.result(me)==1)return true;State t=s;t.hand[me][0]-=m.a;t.hand[me][1]-=m.b;t.hand[me][2]-=m.c;t.hand[me][3]-=m.d;t.left--;return force(t,me,w);}return afterMove(s,m,me,w);} // tiles drawn by an exchange are unknown, so they are not used
// all first moves that force the win; all = number of moves offered; war = some winning first move starts a conflict
static vector<Move> winners(const State&s,int&all,bool&war){vector<Move> v,o;s.moves(v,false);all=v.size();war=false;for(auto&m:v){bool w=false;if(wins(s,m,w))o.push_back(m);}
 for(auto&m:o){State t=s;t.apply(m);if(t.ph==ATT||t.ph==WARCHOOSE)war=true;}return o;}
// positions near the end of real games; the points on the board are then set so that the finish is close (points are the only thing altered)
int gen_tac(){int want=envi("COUNT",40);double lim=envi("GEN_SECONDS",600),t0=now();int n=lines(SEALED+"/data/tactics.txt").size();ofstream o(SEALED+"/data/tactics.txt",ios::app);Rng r(0x7AC71C5ull+n*7);int one=0,two=0,wars=0,rej=0,tried=0;vector<Move> v,v2;
 for(int g=0;n<want&&now()-t0<lim;g++){State s;s.init(r.next());fx::GreedyBot a(r.next(),fxw(),0.04);int gd=0;bool took=false;int kept=0,lastT=-9;while(s.ph!=OVER&&gd++<3000){took=false;
    if(s.ph==ACTION&&s.tr.count()<=5&&s.turns>8&&kept<2&&s.turns>lastT+1&&n<want&&(s.left==2||one<want*3/10)){State q=s;int me=q.toMove();
     // ways to finish the game this turn, with quick replies
     vector<State> ends;q.moves(v,false);for(auto&m:v){if(m.t==SWAP)continue;State t=q;t.apply(m);fx::settle(t,me);if(t.ph==OVER){ends.push_back(t);continue;}if(q.left==1||t.cur!=me)continue;if(t.tr.count()>3)continue;
       t.moves(v2,false);bool two_=t.tr.count()<=2;int c=0;for(auto&m2:v2){if(m2.t==SWAP||m2.t==CATA||m2.t==WITHDRAW)continue;if(two_&&r.below(12))continue;if(c++>400)break;State u=t;u.apply(m2);fx::settle(u,me);if(u.ph==OVER)ends.push_back(u);}}
     for(int trial=0;trial<16&&!ends.empty()&&!took;trial++){tried++;const State&e=ends[r.below(ends.size())];int M[4];e.finalSorted(me,M);State z=q;int weak=r.below(4),o_=1-me;for(int c=0;c<4;c++){int gain=e.vp[o_][c]-q.vp[o_][c];z.vp[o_][c]=max(0,c==weak?M[0]-1+(r.below(4)==0)-gain-e.tre[o_]:M[0]+2+r.below(5));}
      int all;bool war;auto w=winners(z,all,war);if(w.empty()||(int)w.size()>max(1,all/20))continue;if(!war&&n-wars>=want*6/10)continue;
      auto b=fxsearch(r.next(),200);b.pick(z);double best=0;int cnt=0;for(auto&c:b.last){bool in=false;for(auto&m:w)in|=m==c.m;if(in)continue;if(cnt++>=2)break;double y=0;int G_=20;for(int k=0;k<G_;k++){Rng rr(k*77+1);State t=reshuffle(z,me,rr);t.apply(c.m);auto f=fxsearch(rr.next(),40);int gg=0;while(t.ph!=OVER&&gg++<3000)t.apply(f.pick(t));y+=t.ph==OVER?t.result(me):0;}best=max(best,y/G_);if(best>.8)break;}
      if(cnt&&best<=0.80){o<<pack(z)<<"\n";o.flush();n++;(z.left==1?one:two)++;wars+=war;took=true;kept++;lastT=s.turns;}else{rej++;if(best>.95)break;}}}
    s.apply(a.pick(s));}}
 printf("tactics: %d in all, added (%d one action left, %d two actions left, %d through a conflict), %d tried, %d rejected, %.0f s\n",n,one,two,wars,tried,rej,now()-t0);return 0;}
int run_tac(){auto L=lines(SEALED+"/data/tactics.txt");int b=envi("TAC_BUDGET",600),n=0,p1=0,void_=0,wn=0,wp=0,wg=0;double g=0,rnd=0,hg=0;int hn=0,hp=0;set<int> held;for(auto&l:lines(SEALED+"/data/tactics_held.txt"))held.insert(atoi(l.c_str()));ofstream pr(SEALED+"/private/tac_"+(getenv("TAG")?getenv("TAG"):"x")+"_b"+to_string(b)+".txt");
 for(size_t i=0;i<L.size();i++){State s=unpack(L[i]);int all;bool war;auto w=winners(s,all,war);if(w.empty()){void_++;continue;}auto in=[&](const Move&m){bool q=false;return wins(s,m,q)?1:0;};n++;int a=in(prog_think(s,b,i*37+5)[0].m);p1+=a;double gg=0;for(int k=0;k<5;k++){fx::GreedyBot gb(i*11+k,fx::HAND());gg+=in(gb.pick(s))/5.0;}g+=gg;if(held.count(i)){hn++;hp+=a;hg+=gg;}rnd+=double(w.size())/all;if(war){wn++;wp+=a;wg+=gg>.5;}pr<<i<<' '<<a<<' '<<gg<<' '<<w.size()<<'/'<<all<<' '<<war<<"\n";}
 if(!n){puts("CLEAR BEST MOVE: no positions");return 0;}
 printf("CLEAR BEST MOVE: solved %d of %d = %.0f%% at budget %d; greedy %.1f of %d = %.0f%%; a random move %.0f%%\n  of these won through a conflict: solved %d of %d, greedy %d\n",p1,n,100.0*p1/n,b,g,n,100*g/n,100*rnd/n,wp,wn,wg);if(hn)printf("  on the %d whose label held when checked (31 Dec 2026): solved %d, greedy %.1f\n",hn,hp,hg);if(void_)printf("  %d positions no longer have a proven win under the current engine\n",void_);return 0;}

static double wilson(double p,double n){double z=1.96;return (p+z*z/(2*n)+z*sqrt(p*(1-p)/n+z*z/(4*n*n)))/(1+z*z/n);}
static double wilsonLow(double p,double n){return 1-wilson(1-p,n);}
// checks the answers themselves; the rule is in private/LABEL_TEST.md. Writes private rows, prints totals only. Resumable.
// how often the program really finishes the win: its own first move and its own follow-up this turn
static void finishRates(const vector<string>&L){int b=envi("TAC_BUDGET",1600),T=envi("FINISH_TRIES",10);ofstream o(SEALED+"/private/finish_"+(getenv("TAG")?getenv("TAG"):"x")+".txt");double all=0;for(int i=0;i<(int)L.size();i++){State s=unpack(L[i]);int me=s.toMove();Rng r(i*577+1);int z=0;for(int k=0;k<T;k++){State t=reshuffle(s,me,r);int g=0;while(t.ph!=OVER&&g++<60&&!(t.ph==ACTION&&t.cur!=me)){if(t.toMove()==me)t.apply(prog_think(t,b,r.next())[0].m);else{vector<Move> v;t.moves(v);t.apply(v[r.below(v.size())]);}}z+=t.ph==OVER&&t.result(me)==1;}o<<i<<' '<<z<<endl;all+=double(z)/T;}
 printf("FINISH: the won finish was carried through in %.1f of %d\n",all,(int)L.size());}
int run_labels(){if(getenv("FINISH_TRIES")){finishRates(lines(SEALED+"/data/tactics.txt"));return 0;}if(getenv("WSETS")){auto L=lines(SEALED+"/data/tactics.txt");ofstream o(SEALED+"/private/wsets.txt");for(int i=0;i<(int)L.size();i++){int all;bool war;auto w=winners(unpack(L[i]),all,war);o<<i<<' '<<w.size()<<endl;}return 0;}
auto L=lines(SEALED+"/data/tactics.txt");string f=SEALED+"/private/labels.txt";set<int> done;for(auto&l:lines(f))done.insert(atoi(l.c_str()));ofstream o(f,ios::app);double lim=envi("LABEL_SECONDS",3000),t0=now();
 for(int i=0;i<(int)L.size()&&now()-t0<lim;i++){if(done.count(i))continue;State s=unpack(L[i]);int me=s.toMove(),all;bool war;auto w=winners(s,all,war);bool q;Rng r(i*7001+3);
  int pw=0,pn=0;for(int k=0;k<210&&!w.empty();k++){const Move&m=w[(k%3)*w.size()/3%w.size()];State t=reshuffle(s,me,r,k%5==0?(k/5)%8:-1);t.apply(m);int g=0;while(t.ph!=OVER&&g++<60){if(t.toMove()==me){vector<Move> v;t.moves(v,false);bool ok=false;for(auto&x:v)if(wins(t,x,q)){t.apply(x);ok=true;break;}if(!ok)break;}
     else{vector<Move> v;t.moves(v);t.apply(k&1?v[r.below(v.size())]:prog_think(t,0,r.next())[0].m);}}pn++;pw+=t.ph==OVER&&t.result(me)==1;}
  auto th=prog_think(s,1600,i*37+5);vector<Move> c;auto isw=[&](const Move&m){return wins(s,m,q);};auto addc=[&](const Move&m){if(isw(m))return;for(auto&x:c)if(x==m)return;c.push_back(m);};bool seen=false;for(auto&l:th)seen|=isw(l.m);
  for(auto&l:th)if(c.size()<5)addc(l.m);auto sb=fxsearch(i*37+5,600);Move sm=sb.pick(s);fx::GreedyBot gb(i*11,fx::HAND());Move gm=gb.pick(s);addc(sm);addc(gm);
  auto play=[&](const Move&m,int n,int b){double z=0;for(int k=0;k<n;k++){State t=reshuffle(s,me,r);t.apply(m);int g=0;while(t.ph!=OVER&&g++<3000)t.apply(prog_think(t,b,r.next())[0].m);z+=t.ph==OVER?t.result(me):0.5;}return z/n;};
  double b1=-1;int bi=-1;for(size_t k=0;k<c.size();k++){double z=play(c[k],300,0);if(z>b1){b1=z;bi=k;}}double b2=bi>=0?play(c[bi],120,60):0,own=-1;if(!isw(th[0].m))own=c[bi]==th[0].m?b2:play(th[0].m,120,60);double lab=play(w[0],120,60);
  // kinds: actions left, conflict, how the winning first move works, treasures out, what the player chose
  int types[10]={};for(auto&m:w)types[m.t]++;o<<i<<' '<<pw<<' '<<pn<<' '<<b1<<' '<<b2<<' '<<own<<' '<<lab<<' '<<isw(th[0].m)<<' '<<isw(sm)<<' '<<isw(gm)<<' '<<seen<<' '<<(int)s.left<<' '<<war<<' '<<s.tr.count()<<' '<<w.size()<<' '<<all<<' '<<th[0].win<<' '<<(int)th[0].m.t;for(int k=0;k<10;k++)o<<' '<<types[k];o<<endl;}
 int n=0,A=0,H=0,S=0;for(auto&l:lines(f)){istringstream x(l);int i,pw,pn;double b1,b2;x>>i>>pw>>pn>>b1>>b2;n++;A+=pw==pn&&pn>0;H+=pw==pn&&pn>0&&wilson(b2,120)<0.95;S+=pw==pn&&pn>0&&b2<=0.8;}
 printf("LABELS: %d checked; proof held in play %d; clearly best by the rule %d; other moves at or below 80%%: %d\n",n,A,H,S);return 0;}

bool finishMove(const State&s,Move&m,bool peek){PEEK=peek;vector<Move> v;s.moves(v,false);bool q,ok=false;if(s.cur==s.toMove()&&s.tr.count()<=6)for(auto&x:v)if(wins(s,x,q)){m=x;ok=true;break;}PEEK=false;return ok;}
// late positions for the leak test: the 40 finishes, the decisions that follow them, and positions where the hidden hand decides whether the turn can be won
int gen_leakend(){ofstream o(SEALED+"/data/leak_end.txt");Rng r(0xE4D1EA4ull);int a=0,b=0,c=0,d=0;double t0=now();for(auto&l:lines(SEALED+"/data/tactics.txt")){State s=unpack(l);o<<l<<"\n";a++;Move m;if(finishMove(s,m,false)){s.apply(m);vector<Move> v;if(s.ph!=OVER){s.moves(v);if(v.size()>1&&s.cur==s.toMove()){o<<pack(s)<<"\n";b++;}}}}
 int want=envi("COUNT",60);for(int g=0;c+d<want&&now()-t0<envi("GEN_SECONDS",240);g++){State s;s.init(r.next());fx::GreedyBot bot(r.next(),fxw(),0.05);int gd=0,took=0;while(s.ph!=OVER&&gd++<3000){if(s.turns>8&&s.tr.count()<=4&&s.cur==s.toMove()&&(s.ph==ACTION||s.ph==ATT)&&took<3){int me=s.toMove();
   for(int e=0;e<4&&took<3;e++){State z=s;if(e){int q[4];s.finalSorted(me,q);for(int k=0;k<4;k++)z.vp[1-me][k]=max(0,q[0]-1+(int)r.below(4));}Rng q(7);Move m;int hit=0;for(int k=0;k<8;k++)hit+=finishMove(reshuffle(z,me,q,k),m,true);if(hit>0&&hit<8){o<<pack(z)<<"\n";(z.ph==ACTION?c:d)++;took++;break;}}}
  s.apply(bot.pick(s));}}printf("late leak positions: %d finishes, %d follow-ups, %d+%d where the hidden hand matters\n",a,b,c,d);return 0;}
