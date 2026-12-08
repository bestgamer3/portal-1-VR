#ifndef MICRO_JITTER_H
#define MICRO_JITTER_H
/* Rotation-only micro-jitter attenuation. Do not slow deliberate head turns,
   alter physical translation, extrapolate, or interpolate through tracking loss.
   Re-orthonormalize the blended basis so it is safe to submit as render pose. */
typedef struct {float r[3][4];int ready;} MicroJitter;
static void micro_copy(float d[3][4],const float s[3][4]){for(int i=0;i<3;i++)for(int j=0;j<4;j++)d[i][j]=s[i][j];}
static int micro_normalize(float v[3]){float n=root(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);if(n<.5f)return 0;for(int i=0;i<3;i++)v[i]/=n;return 1;}
static int micro_update(MicroJitter *s,float m[3][4],float dt,unsigned tau,int reset){
 if(!s->ready||reset||!tau||dt<=0||dt>35)goto raw;
 float trace=0;for(int i=0;i<3;i++)for(int j=0;j<3;j++)trace+=s->r[i][j]*m[i][j];
 /* squared chord distance, ~theta^2 in radians. Bypass above 1 degree
    or 90 deg/s, whichever is smaller; fade to full response below that. */
 float maxdeg=dt*.09f;if(maxdeg>1)maxdeg=1;
 float limit=2*(1-cosine(maxdeg)),delta=3-trace;
 if(limit<.000001f||delta>=limit)goto raw;
 if(delta<0)delta=0;
 float a=head_alpha(dt,(float)tau*(1-delta/limit));
 float x[3],y[3],z[3];for(int i=0;i<3;i++){x[i]=s->r[i][0]+a*(m[i][0]-s->r[i][0]);y[i]=s->r[i][1]+a*(m[i][1]-s->r[i][1]);}
 if(!micro_normalize(x))goto raw;
 float dot=x[0]*y[0]+x[1]*y[1]+x[2]*y[2];for(int i=0;i<3;i++)y[i]-=dot*x[i];
 if(!micro_normalize(y))goto raw;
 z[0]=x[1]*y[2]-x[2]*y[1];z[1]=x[2]*y[0]-x[0]*y[2];z[2]=x[0]*y[1]-x[1]*y[0];
 for(int i=0;i<3;i++){m[i][0]=x[i];m[i][1]=y[i];m[i][2]=z[i];}
 micro_copy(s->r,m);return 1;
 raw:micro_copy(s->r,m);s->ready=1;return 0;
}
#endif
