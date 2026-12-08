#include <assert.h>
#include <math.h>
#include <stdio.h>
static float root(float v){return sqrtf(v);}
#include "pose6.h"
#include "gun_pose_hold.h"
int main(void){
 GunPoseHold s={0};float m[3][4]={{1,0,0,.2f},{0,1,0,-.3f},{0,0,1,-.5f}},ref[3][4]={{0}},off[3];
 assert(gun_pose_select(&s,2,0,0,1)==0);
 assert(gun_pose_select(&s,2,1,m,1)==2);
 for(int i=0;i<1000;i++)assert(gun_pose_select(&s,2,0,0,1)==1);
 assert(s.m[0][3]==.2f&&s.m[1][3]==-.3f&&s.m[2][3]==-.5f);
 assert(gun_pose_select(&s,0xffffffffu,0,0,1)==1);
 assert(gun_pose_select(&s,2,0,0,0)==0);
 pose_translation(ref,s.m,1,0,39,1.5f,off);assert(fabsf(off[0]-19.5f)<.001f);
 pose_translation(ref,s.m,0,1,39,1.5f,off);assert(fabsf(off[0]-7.8f)<.001f);
 m[0][3]=.7f;assert(gun_pose_select(&s,2,1,m,1)==2&&s.m[0][3]==.7f);
 assert(gun_pose_select(&s,3,0,0,1)==0);
 assert(gun_pose_select(&s,3,1,m,1)==2);
 gun_pose_clear(&s);assert(gun_pose_select(&s,3,0,0,1)==0);
 puts("PASS: pose hold, missing role, live recovery, body-relative transform, disable, device and session reset");
}
