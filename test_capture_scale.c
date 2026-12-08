#include <assert.h>
#include "capture_scale.h"
int main(void){assert(validated_capture_scale(0)==75);assert(validated_capture_scale(101)==75);assert(capture_dimension(1920,75)==1440);assert(capture_dimension(1080,75)==810);assert(capture_dimension(1280,100)==1280);assert(capture_dimension(1,40)==1);assert(capture_dimension(720,50)==360);return 0;}
