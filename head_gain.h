#ifndef HEAD_GAIN_H
#define HEAD_GAIN_H
/* Preserve continuity at +/-180. Non-unity yaw is intentionally incremental:
   a complete physical revolution need not equal a complete virtual revolution.
   F8 resets the reference. Inputs must be finite wrapped yaw and valid pitch. */
typedef struct {float last_yaw,view_yaw;int ready;} HeadGain;
static unsigned head_gain_percent(unsigned n){return n>=70&&n<=100?n:100;}
static void head_gain_apply(HeadGain *g,float yaw,float pitch,unsigned percent,int reset,float *out_yaw,float *out_pitch){
 float k=(float)head_gain_percent(percent)*0.01f;
 if(reset||!g->ready){g->last_yaw=yaw;g->view_yaw=head_wrap(yaw*k);g->ready=1;}
 else {g->view_yaw=head_wrap(g->view_yaw+head_wrap(yaw-g->last_yaw)*k);g->last_yaw=yaw;}
 if(percent==100)g->view_yaw=yaw;
 *out_yaw=g->view_yaw;*out_pitch=pitch*k;
}
#endif
