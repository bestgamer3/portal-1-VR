#include <assert.h>
#include <math.h>
#include <stdio.h>
static float root(float x){return sqrtf(x);}
static float angle(float y,float x){return atan2f(y,x)*57.29577951308232f;}
static float wrap(float x){while(x>180)x-=360;while(x< -180)x+=360;return x;}
static float sine(float x){return sinf(x*0.0174532925199433f);}
static float cosine(float x){return cosf(x*0.0174532925199433f);}
#include "pole_tracking.h"
static void pose(float yaw,float pitch,float roll,float m[3][4]){
 float c=cosine(yaw),s=sine(yaw),p=cosine(pitch),q=sine(pitch),r=cosine(roll),t=sine(roll);
 m[0][0]=c*r+s*q*t;m[0][1]=c*t-s*q*r;m[0][2]=s*p;
 m[1][0]=-p*t;m[1][1]=p*r;m[1][2]=q;
 m[2][0]=-s*r+c*q*t;m[2][1]=-s*t-c*q*r;m[2][2]=c*p;
}
static void eq(float a,float b){assert(fabsf(wrap(a-b))<.1f);}
static void matrixeq(float a[3][4],float b[3][4]){for(int i=0;i<3;i++)for(int j=0;j<3;j++)assert(fabsf(a[i][j]-b[i][j])<.0001f);}
int main(void){float m[3][4]={{0}},out[3],back[3][4]={{0}};
 for(int side=-1;side<=1;side+=2){for(int lock=0;lock<=1;lock++){
  PoleTracking s={0};
  for(int step=0;step<=220;step++){
   float u=step<=110?step:220-step,p=-u,y=side*u*.35f+30,r=side*u*.25f;
   pose(y,p,r,m);pole_head_angles(&s,m,30,step==0,lock,out);
   eq(out[0],lock&&p< -89.5f?-89.5f:p);if(u==90){assert(fabsf(wrap(out[1]-(y-30)))<1);assert(fabsf(wrap(out[2]-(lock?0:r)))<1);}else{eq(out[1],y-30);eq(out[2],lock?0:r);}
   if(!lock){pose(out[1]+30,out[0],out[2],back);matrixeq(m,back);}
  }
 }}
 for(int sign=-1;sign<=1;sign+=2){PoleTracking s={0};for(int i=0;i<=110;i++){
  pose(170+i*.4f,sign*i,20,m);pole_head_angles(&s,m,170,i==0,0,out);eq(out[0],sign*i);if(i==90){assert(fabsf(wrap(out[1]-i*.4f))<1);assert(fabsf(wrap(out[2]-20))<1);}else{eq(out[1],i*.4f);eq(out[2],20);}pose(out[1]+170,out[0],out[2],back);matrixeq(m,back);
 }}
 PoleTracking s={0};pose(179,-30,25,m);pole_head_angles(&s,m,0,1,0,out);eq(out[1],179);pose(-179,-32,26,m);pole_head_angles(&s,m,0,0,0,out);eq(out[1],-179);eq(out[0],-32);
 puts("PASS: diagonal tilt both sides, vertical crossing and return, optional horizon lock, exact orientation reconstruction, yaw wrap");
}
