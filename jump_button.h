#ifndef JUMP_BUTTON_H
#define JUMP_BUTTON_H
#include "grab_button.h"
/* OpenVR legacy Axis0..Axis4 press IDs = 32..36. Axis type 2 = joystick. */
static int jump_axis_select(const int types[5],int override){
 if(override>=0&&override<5)return override;
 for(int i=0;i<5;i++)if(types[i]==2)return i;
 return 0;
}
static int jump_step(GrabButton *s,int valid,unsigned device,unsigned long long pressed,int axis){
 valid=valid&&axis>=0&&axis<5;
 return button_step(s,valid,device,valid?(int)((pressed>>(32+axis))&1u):0);
}
#endif
