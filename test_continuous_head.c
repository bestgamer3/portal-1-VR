#include <assert.h>
#include <math.h>
#include <stdio.h>
static float root(float a){return sqrtf(a);}static float sine(float a){return sinf(a*.0174532925199433f);}static float cosine(float a){return cosf(a*.0174532925199433f);}
#include "head_smoothing.h"
#include "micro_jitter.h"
#include "continuous_head.h"
#include "frame_pacing.h"
static void yaw(float a,float m[3][4]){float c=cosine(a),s=sine(a);m[0][0]=c;m[0][1]=0;m[0][2]=s;m[0][3]=.03f;m[1][0]=0;m[1][1]=1;m[1][2]=0;m[1][3]=0;m[2][0]=-s;m[2][1]=0;m[2][2]=c;m[2][3]=0;}
static float getyaw(float m[3][4]){return atan2f(m[0][2],m[2][2])*57.2957795f;}
int main(void){ContinuousHead s={0};float m[3][4];yaw(0,m);assert(!continuous_head_update(&s,m,0,12,15,1));float previous=0,prevraw=0,prevv=0,prevrawv=0,jerk=0,rawjerk=0;for(int i=1;i<=900;i++){float t=i/90.f;float raw=32*sinf(t*6.2831853f*1.1f)+.12f*(i%2?1:-1);yaw(raw,m);assert(continuous_head_update(&s,m,1000.f/90,12,15,0));float out=getyaw(m);assert(fabsf(out-raw)<1.55f);assert(m[0][3]==.03f);assert(fabsf(m[0][0]*m[0][0]+m[0][2]*m[0][2]-1)<1e-5f);float v=out-previous,rv=raw-prevraw; if(i>2){jerk+=fabsf(v-prevv);rawjerk+=fabsf(rv-prevrawv);}prevv=v;prevrawv=rv;previous=out;prevraw=raw;}
 assert(jerk<rawjerk);yaw(179,m);continuous_head_update(&s,m,11,12,15,1);yaw(-179,m);assert(continuous_head_update(&s,m,11,12,15,0));assert(fabsf(head_wrap(getyaw(m)+179))<1.55f);yaw(0,m);assert(!continuous_head_update(&s,m,101,12,15,0));assert(getyaw(m)==0);yaw(10,m);assert(!continuous_head_update(&s,m,11,0,15,0));assert(fabsf(getyaw(m)-10)<.001f);FramePacing p={0};pacing_add(&p,11);pacing_add(&p,16);pacing_add(&p,30);pacing_add(&p,45);pacing_add(&p,-1);assert(p.intervals==4&&p.over15==3&&p.over25==2&&p.over40==1&&p.peak==45&&p.total==102);printf("PASS: repeated yaw reversals, reduced synthetic jitter %.2f vs %.2f, wrap, lag, reset, translation, pacing\n",jerk,rawjerk);return 0;}
