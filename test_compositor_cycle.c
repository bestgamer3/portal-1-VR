#include <assert.h>
#include <stdio.h>
#include <math.h>
#include "compositor_cycle.h"
static void yaw(float a,float m[3][4]){
 float c=cosf(a),s=sinf(a);
 float n[3][4]={{c,0,s,.01f},{0,1,0,1.6f},{-s,0,c,.02f}};
 for(int i=0;i<3;i++)for(int j=0;j<4;j++)m[i][j]=n[i][j];
}
int main(void){
 CompositorCycle c={0};assert(cycle_needs_prime(&c));
 cycle_wait_result(&c,0,10);assert(!cycle_needs_prime(&c));assert(cycle_pose_recent(&c,11));
 unsigned initial=c.generation;
 float render[3][4],cached[3][4];
 for(unsigned i=0;i<900;i++){
  unsigned now=10+i*11;
  assert(c.ready);assert(cycle_pose_recent(&c,now));
  float angle=.7f*sinf(i*.09f);yaw(angle,cached);yaw(angle,render);
  assert(cycle_same_matrix(render,cached));
  cycle_submit_attempt(&c);assert(cycle_needs_prime(&c));
  yaw(angle+.01f,render);assert(!cycle_same_matrix(render,cached));
  cycle_wait_result(&c,0,now+11);
 }
 assert(c.generation==initial+900);
 assert(!cycle_pose_recent(&c,c.stamp+101));
 cycle_wait_result(&c,101,10000);assert(cycle_needs_prime(&c));assert(!cycle_pose_recent(&c,10000));
 cycle_wait_result(&c,0,0xfffffff8u);assert(cycle_pose_recent(&c,3));
 c.generation=0xffffffffu;cycle_wait_result(&c,0,20);assert(c.generation==1);
 puts("PASS: compositor cycle bootstrap, 900 submit/wait cycles, exact pose matching, failure recovery, stale samples and wraparound");
 return 0;
}
