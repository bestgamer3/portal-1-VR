#include <assert.h>
#include <math.h>
#include <stdio.h>
static float root(float x){return sqrtf(x);}static float cosine(float x){return cosf(x*.0174532925199433f);}
#include "head_smoothing.h"
#include "micro_jitter.h"
static void yaw(float a,float x,float m[3][4]){float c=cosine(a),s=sinf(a*.0174532925199433f);m[0][0]=c;m[0][1]=0;m[0][2]=s;m[0][3]=x;m[1][0]=0;m[1][1]=1;m[1][2]=0;m[1][3]=0;m[2][0]=-s;m[2][1]=0;m[2][2]=c;m[2][3]=0;}
int main(void){MicroJitter st={0};float m[3][4];yaw(0,0,m);assert(!micro_update(&st,m,11,8,0));yaw(.2f,.03f,m);float raw=m[0][2];assert(micro_update(&st,m,11,8,0));assert(m[0][2]>0&&m[0][2]<raw&&m[0][3]==.03f);assert(fabsf(m[0][0]*m[0][0]+m[0][2]*m[0][2]-1)<1e-5f);
 for(int i=0;i<120;i++){yaw(i%2?30:-30,.02f,m);raw=m[0][2];assert(!micro_update(&st,m,11,8,0)&&m[0][2]==raw);}
 yaw(179,0,m);assert(!micro_update(&st,m,11,8,1));yaw(-179,0,m);assert(!micro_update(&st,m,11,8,0));yaw(-179.1f,0,m);assert(!micro_update(&st,m,50,8,0));yaw(0,0,m);assert(!micro_update(&st,m,11,0,0));puts("PASS: micro jitter, rigid basis, unmodified rapid reversals, translation, reset and slow frame bypass");}
