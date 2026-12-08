#include <assert.h>
#include <stdio.h>
#include "grab_aim.h"
int main(void){
 assert(!grab_aim_select(0,0,0,0,0));assert(grab_aim_select(1,0,0,0,0)==1);
 assert(grab_aim_select(0,1,1,30,20)==2);assert(grab_aim_select(1,1,1,30,20)==2);
 assert(!grab_aim_select(0,1,1,250,20));assert(!grab_aim_select(1,1,1,20,250));
 assert(!grab_aim_select(0,1,0,10,10));assert(grab_aim_select(1,1,1,300,30)==1);
 float b[3][3]={{0,-1,0},{1,0,0},{0,0,1}},f[3],r[3],u[3];
 grab_aim_vectors(b,f,r,u);assert(f[0]==0&&f[1]==1&&f[2]==0);assert(r[0]==1&&r[1]==0&&r[2]==0);assert(u[2]==1);
 float d[3][3]={{0,0,1},{0,1,0},{-1,0,0}};grab_aim_vectors(d,f,0,0);assert(f[2]==-1);grab_aim_vectors(d,0,0,u);assert(u[0]==1);
 puts("PASS: controller pickup ray, right/up basis, short tap, stale rejection and native fallback");
}
