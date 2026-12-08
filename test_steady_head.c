#include <assert.h>
#include <math.h>
#include <stdio.h>
static float cosine(float d){return cosf(d*.0174532925199433f);}
#include "steady_head.h"
static void yaw(float d,float x,float m[3][4]){float c=cosine(d),s=sinf(d*.0174532925199433f);m[0][0]=c;m[0][1]=0;m[0][2]=s;m[0][3]=x;m[1][0]=0;m[1][1]=1;m[1][2]=0;m[1][3]=0;m[2][0]=-s;m[2][1]=0;m[2][2]=c;m[2][3]=0;}
int main(void){SteadyHead st={0};float m[3][4];unsigned t=0;
 yaw(0,0,m);assert(steady_accept(&st,m,t,0));
 /* Repeated fast left/right reversals pass without artificial lag. */
 for(int k=0;k<100;k++){t+=11;yaw(30*sinf(k*.32f),.02f*sinf(k*.32f),m);assert(steady_accept(&st,m,t,0));assert(st.accepted[0][2]==m[0][2]);}
 t+=11;yaw(179,0,m);assert(steady_accept(&st,m,t,1));t+=11;yaw(-179,0,m);assert(steady_accept(&st,m,t,0));
 t+=11;yaw(0,0,m);assert(!steady_accept(&st,m,t,0));assert(st.accepted[0][0]<-.99f);
 t+=11;yaw(-175,.01f,m);assert(steady_accept(&st,m,t,0));
 t+=11;yaw(-175,.8f,m);assert(!steady_accept(&st,m,t,0));
 t+=11;yaw(-175,.02f,m);assert(steady_accept(&st,m,t,0));
 t+=11;yaw(20,0,m);assert(!steady_accept(&st,m,t,0));assert(!steady_accept(&st,m,t+1,0));assert(steady_accept(&st,m,t+11,0));
 t+=130;yaw(-120,0,m);assert(steady_accept(&st,m,t,0));
 yaw(40,0,m);assert(steady_accept(&st,m,t,1));
 st.stamp=0xfffffffau;yaw(45,0,m);assert(steady_accept(&st,m,5,0));
 puts("PASS: rapid yaw reversals, wraparound, isolated spikes, confirmed reacquisition, recenter and timer rollover");}
