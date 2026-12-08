#ifndef FRAME_PACING_H
#define FRAME_PACING_H
/* Count successful mono submit intervals, not attempted Presents. */
typedef struct {unsigned intervals,over15,over25,over40;float peak,total;} FramePacing;
static void pacing_add(FramePacing *s,float ms){if(!(ms>0&&ms<10000))return;++s->intervals;s->total+=ms;if(ms>s->peak)s->peak=ms;if(ms>15)++s->over15;if(ms>25)++s->over25;if(ms>40)++s->over40;}
#endif
