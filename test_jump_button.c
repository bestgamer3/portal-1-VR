#include <assert.h>
#include "jump_button.h"
int main(void){
 GrabButton left={0,0,0xffffffffu},right={0,0,0xffffffffu};
 int types[5]={2,3,0,0,0},other[5]={1,3,2,0,0},unknown[5]={-1,-1,-1,-1,-1};
 assert(jump_axis_select(types,-1)==0);assert(jump_axis_select(other,-1)==2);
 assert(jump_axis_select(unknown,-1)==0);assert(jump_axis_select(types,4)==4);
 unsigned long long click=1ULL<<32;
 assert(jump_step(&left,1,1,click,0)==0); /* held at startup */
 assert(jump_step(&left,1,1,0,0)==0);assert(grab_step(&right,1,2,0)==0);
 assert(jump_step(&left,1,1,2,0)==0); /* Y no longer jumps */
 assert(jump_step(&left,1,1,1ULL<<33,0)==0); /* trigger does not jump */
 assert(jump_step(&left,1,1,click,0)==1);
 assert(grab_step(&right,1,2,2)==1); /* B independent */
 assert(jump_step(&left,1,1,click,0)==0);
 assert(jump_step(&left,1,1,0,0)==-1);
 assert(jump_step(&left,1,1,click,0)==1);
 assert(jump_step(&left,0,1,click,0)==-1); /* input loss */
 assert(jump_step(&left,1,1,click,0)==0);
 assert(jump_step(&left,1,1,0,0)==0);
 assert(jump_step(&left,1,1,click,0)==1);
 assert(jump_step(&left,1,3,1ULL<<34,2)==-1); /* device replacement */
 assert(jump_step(&left,1,3,0,2)==0);
 assert(jump_step(&left,1,3,click,2)==0);
 assert(jump_step(&left,1,3,1ULL<<34,2)==1);
 assert(jump_step(&left,1,3,0,2)==-1);
 assert(jump_step(&left,1,3,click,-1)==0);
 assert(grab_step(&right,1,2,0)==-1);
 return 0;
}
