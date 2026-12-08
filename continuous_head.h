#ifndef CONTINUOUS_HEAD_H
#define CONTINUOUS_HEAD_H
/* Continuous rotation filter. Keep the error bounded without a speed-based
   raw/filtered switch. Work in SO(3) rather than independently filtering
   Euler angles. Translation is untouched. The filtered matrix is the render
   pose, not an estimate of the physical pose. */
typedef struct {float m[3][4];int ready;} ContinuousHead;
static int continuous_head_update(ContinuousHead *s,float m[3][4],float dt,unsigned tau,unsigned limit_tenths,int reset){
 if(!s->ready||reset||!tau||!limit_tenths||dt<0||dt>100)goto raw;
 float d2=0;for(int i=0;i<3;i++)for(int j=0;j<3;j++){float d=m[i][j]-s->m[i][j];d2+=d*d;}
 /* Frobenius chord / sqrt(2) = 2*sin(theta/2). Use a smooth limit
    on the retained error, avoiding a hard transition at reversals. */
 float chord=root(d2*.5f),limit=2*sine((float)limit_tenths*.05f);
 float retain=1-head_alpha(dt,(float)tau);
 float q=retain*chord/limit;
 retain/=root(1+q*q);
 float x[3],y[3],z[3];for(int i=0;i<3;i++){x[i]=m[i][0]+retain*(s->m[i][0]-m[i][0]);y[i]=m[i][1]+retain*(s->m[i][1]-m[i][1]);}
 if(!micro_normalize(x))goto raw;
 float dot=x[0]*y[0]+x[1]*y[1]+x[2]*y[2];for(int i=0;i<3;i++)y[i]-=dot*x[i];
 if(!micro_normalize(y))goto raw;
 z[0]=x[1]*y[2]-x[2]*y[1];z[1]=x[2]*y[0]-x[0]*y[2];z[2]=x[0]*y[1]-x[1]*y[0];
 for(int i=0;i<3;i++){m[i][0]=x[i];m[i][1]=y[i];m[i][2]=z[i];}
 /* The chord limiter is approximate after re-orthonormalization. */
 micro_copy(s->m,m);return 1;
 raw:micro_copy(s->m,m);s->ready=1;return 0;
}
#endif
