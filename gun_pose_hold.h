#ifndef GUN_POSE_HOLD_H
#define GUN_POSE_HOLD_H
/* Cache in tracking space, never in world space. Walking, portal traversal,
   and snap turns must still transform a held visual pose with the player. */
typedef struct {float m[3][4];unsigned device;int ready;} GunPoseHold;
static void gun_pose_clear(GunPoseHold *s){s->ready=0;s->device=0xffffffffu;}
/* 2 = live pose, 1 = cached visual pose, 0 = no usable pose.
   Missing role is transient; a different assigned device invalidates cache. */
static int gun_pose_select(GunPoseHold *s,unsigned device,int valid,const float m[3][4],int hold){
 if(device<64&&s->ready&&device!=s->device)gun_pose_clear(s);
 if(device<64&&valid&&m){
  for(int i=0;i<3;i++)for(int j=0;j<4;j++)s->m[i][j]=m[i][j];
  s->device=device;s->ready=1;return 2;
 }
 return hold&&s->ready?1:0;
}
#endif
