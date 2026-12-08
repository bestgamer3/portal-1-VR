#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "head_smoothing.h"
#include "head_gain.h"
static void near(float a,float b){assert(fabsf(a-b)<0.001f);}
int main(void){HeadGain g={0};float y,p;
 head_gain_apply(&g,0,0,90,1,&y,&p);near(y,0);near(p,0);
 head_gain_apply(&g,90,40,90,0,&y,&p);near(y,81);near(p,36);
 head_gain_apply(&g,179,0,90,0,&y,&p);near(y,161.1f);
 head_gain_apply(&g,-179,0,90,0,&y,&p);near(y,162.9f);
 head_gain_apply(&g,-170,0,90,0,&y,&p);near(y,171);
 head_gain_apply(&g,179,0,90,0,&y,&p);near(y,161.1f);
 head_gain_apply(&g,0,-20,90,1,&y,&p);near(y,0);near(p,-18);
 head_gain_apply(&g,-179,10,100,0,&y,&p);near(y,-179);near(p,10);
 head_gain_apply(&g,179,-10,100,0,&y,&p);near(y,179);near(p,-10);
 g.ready=0;head_gain_apply(&g,20,10,70,0,&y,&p);near(y,14);near(p,7);
 assert(head_gain_percent(0)==100&&head_gain_percent(101)==100&&head_gain_percent(70)==70);
 puts("PASS: head gain, wrap continuity, reversal, reset, unity and config bounds");return 0;
}
