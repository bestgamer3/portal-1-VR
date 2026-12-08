#include <assert.h>
#include <math.h>
#include <stdio.h>
static int finitef(float x){return isfinite(x);}
static float absf(float x){return fabsf(x);}
#include "comfort_tracking.h"
static void yaw(float d,float x,float m[3][4]){
 float c=cosf(d*.0174532925199433f),s=sinf(d*.0174532925199433f);
 m[0][0]=c;m[0][1]=0;m[0][2]=s;m[0][3]=x;
 m[1][0]=0;m[1][1]=1;m[1][2]=0;m[1][3]=0;
 m[2][0]=-s;m[2][1]=0;m[2][2]=c;m[2][3]=0;
}
int main(void){float a[3][4],b[3][4];yaw(179,0,a);yaw(-179,.02f,b);
 assert(comfort_matrix_valid(a)&&comfort_matrix_valid(b));assert(comfort_late_near(a,b));
 yaw(150,.2f,b);assert(comfort_late_near(a,b));yaw(100,0,b);assert(!comfort_late_near(a,b));
 yaw(179,.26f,b);assert(!comfort_late_near(a,b));yaw(179,0,b);b[1][1]=0;assert(!comfort_matrix_valid(b));
 yaw(0,0,b);b[1][1]=-1;assert(!comfort_matrix_valid(b));yaw(0,0,b);b[0][3]=NAN;assert(!comfort_matrix_valid(b));
 assert(comfort_recent(4,0xfffffffeu,100));assert(!comfort_recent(101,0,100));
 assert(comfort_tag_ok(1,100,50,2,2));assert(!comfort_tag_ok(1,100,50,2,3));assert(!comfort_tag_ok(1,200,50,2,2));assert(!comfort_tag_ok(0,100,50,2,2));
 puts("PASS: valid rigid poses, yaw wrap, tracking spike rejection, frame tag age and thread guard");
}
