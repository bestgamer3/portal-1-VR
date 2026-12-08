#ifndef COMFORT_TRACKING_H
#define COMFORT_TRACKING_H
/* Accept only approximately rigid, finite OpenVR matrices. */
static int comfort_matrix_valid(const float m[3][4]){
 for(int i=0;i<3;i++){
  for(int j=0;j<4;j++)if(!finitef(m[i][j])||absf(m[i][j])>(j==3?100.0f:1.01f))return 0;
  float n=0;for(int j=0;j<3;j++)n+=m[i][j]*m[i][j];if(absf(n-1.0f)>0.035f)return 0;
  for(int k=0;k<i;k++){float d=0;for(int j=0;j<3;j++)d+=m[i][j]*m[k][j];if(absf(d)>0.035f)return 0;}
 }
 float det=m[0][0]*(m[1][1]*m[2][2]-m[1][2]*m[2][1])-m[0][1]*(m[1][0]*m[2][2]-m[1][2]*m[2][0])+m[0][2]*(m[1][0]*m[2][1]-m[1][1]*m[2][0]);
 return det>0.95f&&det<1.05f;
}
/* A late sample must be a nearby physical orientation, not a tracking reset.
   Trace(R_old^T R_new) = 1+2*cos(theta); threshold is ~45 degrees. */
static int comfort_late_near(const float a[3][4],const float b[3][4]){
 float trace=0,d=0;for(int i=0;i<3;i++){for(int j=0;j<3;j++)trace+=a[i][j]*b[i][j];float x=b[i][3]-a[i][3];d+=x*x;}
 return trace>=2.41421356f&&d<=0.0625f;
}
static int comfort_recent(unsigned now,unsigned stamp,unsigned max){return (unsigned)(now-stamp)<=max;}
/* Never tag an asynchronous backbuffer with an unverified camera pose. */
static int comfort_tag_ok(int valid,unsigned now,unsigned stamp,unsigned render_thread,unsigned present_thread){return valid&&render_thread&&render_thread==present_thread&&comfort_recent(now,stamp,100);}
#endif
