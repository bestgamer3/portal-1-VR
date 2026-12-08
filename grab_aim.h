#ifndef GRAB_AIM_H
#define GRAB_AIM_H
/* 0: stock ray; 1: live controller ray; 2: fresh press snapshot.
   Allow a short released press to survive native input command buffering. */
static int grab_aim_select(int held,int edge,int saved,unsigned press_age,unsigned live_age){
 if(live_age>=250)return 0;
 if(edge&&saved&&press_age<250)return 2;
 return held?1:0;
}
/* Source AngleVectors uses forward, RIGHT, up, while camera_basis uses left. */
static void grab_aim_vectors(const float b[3][3],float *f,float *r,float *u){
 for(int i=0;i<3;i++){if(f)f[i]=b[i][0];if(r)r[i]=-b[i][1];if(u)u[i]=b[i][2];}
}
#endif
