#include <assert.h>
#include "jump_button.h"
#include <math.h>
static float absf(float f){return fabsf(f);}
static float wrap(float f){while(f>180)f-=360;while(f< -180)f+=360;return f;}
static float cosine(float a){return cosf(a*0.0174532925199433f);}
static float sine(float a){return sinf(a*0.0174532925199433f);}
#include "snap_turn.h"
int main(void){
 GrabButton left={0,0,0xffffffffu},right={0,0,0xffffffffu},grab={0,0,0xffffffffu};
 int types[5]={2,3,0,0,0}; int axis=jump_axis_select(types,-1);
 unsigned long long click=1ULL<<(32+axis);
 assert(jump_step(&right,1,2,click,axis)==0);
 assert(jump_step(&right,1,2,0,axis)==0);
 assert(jump_step(&left,1,1,0,axis)==0);
 assert(grab_step(&grab,1,2,0)==0);
 assert(jump_step(&right,1,2,1ULL<<33,axis)==0);
 assert(jump_step(&right,1,2,click,axis)==1);
 assert(jump_step(&left,1,1,click,axis)==1);
 assert(grab_step(&grab,1,2,click|2)==1);
 assert(jump_step(&right,1,2,click|2,axis)==0);
 int armed=0,chosen;float axes[5][2]={{0}};unsigned mask=snap_axis_mask(types,-1);
 assert(snap_axes_step(1,axes,mask,.55f,&armed,&chosen)==0&&armed);
 axes[0][0]=.8f;assert(snap_axes_step(1,axes,mask,.55f,&armed,&chosen)==-1);
 assert(jump_step(&right,1,2,click,axis)==0); /* held while snap turning */
 assert(jump_step(&right,1,2,0,axis)==-1);
 assert(jump_step(&right,1,2,click,axis)==1);
 assert(jump_step(&right,0,2,click,axis)==-1);
 assert(jump_step(&right,1,2,click,axis)==0);
 assert(jump_step(&right,1,2,0,axis)==0);
 assert(jump_step(&right,1,2,click,axis)==1);
 assert(jump_step(&right,1,3,click,axis)==-1);
 assert(jump_step(&left,1,1,0,axis)==-1);
 return 0;
}
