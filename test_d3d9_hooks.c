#include <assert.h>
#include <stdio.h>
#include "d3d9_hooks.h"
static int a,b,c,d,e;
static int write_ok(void **s,void *v){*s=v;return 1;}
static int write_fail(void **s,void *v){(void)s;(void)v;return 0;}
int main(void){HookTable t={0};void *normal[134]={0},*ex[134]={0};normal[17]=&a;ex[17]=&b;ex[121]=&c;ex[132]=&d;
 assert(hook_register(&t,&normal[17],&e,write_ok)==1);assert(hook_register(&t,&ex[17],&e,write_ok)==1);
 assert(hook_original(&t,&normal[17])==&a);assert(hook_original(&t,&ex[17])==&b);
 assert(hook_register(&t,&ex[17],&e,write_ok)==2);assert(hook_original(&t,&ex[17])==&b);
 assert(hook_register(&t,&ex[121],&e,write_ok)==1);assert(hook_original(&t,&ex[121])==&c);
 assert(hook_register(&t,&ex[132],&e,write_fail)==0);assert(ex[132]==&d);assert(!hook_original(&t,&ex[132]));
 assert(hook_register(&t,&ex[132],&e,write_ok)==1);assert(hook_original(&t,&ex[132])==&d);
 assert(hook_register(&t,&ex[132],&a,write_ok)==0);
 puts("D3D9/Ex independent vtable records, repeated hook, failed write recovery: PASS");return 0;}
