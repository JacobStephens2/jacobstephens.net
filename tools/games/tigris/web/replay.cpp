// Test helper: replay a game natively and print what each seat may see after every move. stdin: seat lo hi n, then five numbers a move.
#include "tigris.cpp"
#include <iostream>
int main(){int seat,n;unsigned lo,hi;std::cin>>seat>>lo>>hi>>n;newgame(lo,hi);puts(view(0,seat));while(n--){int m[5];for(int&x:m)std::cin>>x;if(!play(m[0],m[1],m[2],m[3],m[4])){puts("illegal");return 1;}puts(view(len(),seat));}}
