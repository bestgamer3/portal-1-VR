#ifndef GRAB_BUTTON_H
#define GRAB_BUTTON_H
/* Legacy Oculus Touch B (right) = OpenVR ApplicationMenu (button 1). */
typedef struct {int armed,down;unsigned device;} GrabButton;
/* Return +1 for press, -1 for release, 0 for no change. Require release
   after loss of focus/tracking or a controller replacement. */
static int button_step(GrabButton *s,int valid,unsigned device,int pressed){
 if(!valid||device!=s->device){s->armed=0;s->device=valid?device:0xffffffffu;}
 if(valid&&!pressed)s->armed=1;
 int want=valid&&s->armed&&pressed;
 int change=want-s->down;s->down=want;return change;
}
static int grab_step(GrabButton *s,int valid,unsigned device,unsigned long long buttons){
 return button_step(s,valid,device,(int)((buttons>>1)&1u));
}
#endif
