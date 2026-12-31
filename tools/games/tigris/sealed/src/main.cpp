#include "common.hpp"
std::string SEALED;static fx::Wt W0;fx::Wt fxw(){return W0;}
int main(int ac,char**av){setvbuf(stdout,0,_IOLBF,0);if(ac<4)return 2;SEALED=av[1];std::string repo=av[2],c=av[3],name;{std::ifstream f(SEALED+"/fixed/weights_frozen.txt");for(double&x:W0.w)f>>x;}
 if(!prog_init(repo,name)){printf("program did not load\n");return 3;}
 if(c=="name"){printf("program: %s\n",name.c_str());return 0;}
 if(c=="rules")return run_rules();if(c=="leak")return run_leak();if(c=="calib")return run_calib();if(c=="tactics")return run_tac();if(c=="labels")return run_labels();if(c=="match")return run_match();
 if(c=="gen-leak")return gen_leak();if(c=="gen-leakend")return gen_leakend();if(c=="gen-calib")return gen_calib();if(c=="gen-tactics")return gen_tac();return 2;}
