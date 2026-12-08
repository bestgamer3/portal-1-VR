#ifndef POLE_TRACKING_H
#define POLE_TRACKING_H
/* Track an equivalent Euler branch through the vertical singularity. The
   physical orientation is unchanged; only its representation is selected.
   Keep roll in the state even when the optional visual horizon lock is on. */
typedef struct {float yaw,pitch,roll;int ready,alternate;} PoleTracking;
static float pole_abs(float x){return x<0?-x:x;}
static float pole_cost(float y,float p,float r,const PoleTracking *s){
 float dy=wrap(y-s->yaw),dp=wrap(p-s->pitch),dr=wrap(r-s->roll);
 return dy*dy+dp*dp+dr*dr;
}
static void pole_head_angles(PoleTracking *s,const float m[3][4],float center_yaw,int reset,int lock_roll,float out[3]){
 float x=m[0][2],z=m[2][2],h=root(x*x+z*z);
 float p=angle(m[1][2],h),y,r;
 int have=s->ready&&!reset,alt=0;
 if(h>0.00001f){
  y=wrap(angle(x,z)-center_yaw);r=angle(-m[1][0],m[1][1]);
  if(have&&(pole_abs(p)>70.0f||pole_abs(s->pitch)>70.0f)){
   float ay=wrap(y+180.0f),ap=p>=0?180.0f-p:-180.0f-p,ar=wrap(r+180.0f);
   if(pole_cost(ay,ap,ar,s)<pole_cost(y,p,r,s)){y=ay;p=ap;r=ar;alt=1;}
  }
 }else{
  /* At vertical, yaw and roll are coupled. Retain previous yaw and recover
     the equivalent roll from the horizontal projection of the right axis. */
  float right_yaw=wrap(angle(-m[2][0],m[0][0])-center_yaw);
  y=have?s->yaw:right_yaw;
  r=wrap(p>=0?y-right_yaw:right_yaw-y);
  alt=have?s->alternate:0;
 }
 s->yaw=y;s->pitch=p;s->roll=r;s->ready=1;s->alternate=alt;
 out[0]=p;out[1]=y;out[2]=r;
 /* A locked horizon cannot represent an over-the-top physical orientation
    exactly. Keep it just short of vertical instead of flipping 180 degrees.
    Default unlocked physical roll retains the full orientation. */
 if(lock_roll){if(out[0]>89.5f)out[0]=89.5f;if(out[0]<-89.5f)out[0]=-89.5f;out[2]=0;}
}
#endif
