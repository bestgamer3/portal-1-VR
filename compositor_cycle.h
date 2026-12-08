#ifndef COMPOSITOR_CYCLE_H
#define COMPOSITOR_CYCLE_H
/* Single compositor owner: Present. Publish the render pose for the next
   game frame, use the same outstanding WaitGetPoses for submission. */
typedef struct {unsigned generation,stamp;int ready;} CompositorCycle;
static void cycle_wait_result(CompositorCycle *c,int error,unsigned now){
 ++c->generation;if(!c->generation)++c->generation;
 c->stamp=now;c->ready=!error;
}
static int cycle_pose_recent(const CompositorCycle *c,unsigned now){return c->ready&&(unsigned)(now-c->stamp)<=100;}
static int cycle_needs_prime(const CompositorCycle *c){return !c->ready;}
static void cycle_submit_attempt(CompositorCycle *c){c->ready=0;}
static int cycle_same_matrix(const float a[3][4],const float b[3][4]){
 for(int i=0;i<3;i++)for(int j=0;j<4;j++)if(a[i][j]!=b[i][j])return 0;
 return 1;
}
#endif
