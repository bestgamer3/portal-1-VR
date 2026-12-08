#ifndef P1_D3D9_HOOKS_H
#define P1_D3D9_HOOKS_H
/* One record per vtable slot address. Register before patching so any
   caller reaching the replacement can immediately resolve the original.
   The caller serializes installations; records are never relocated. */
typedef struct {void **slot;void *original;void *replacement;} HookRecord;
typedef struct {HookRecord records[64];} HookTable;
static void *hook_original(const HookTable *t,void **slot){
 for(unsigned i=0;i<64;i++)if(t->records[i].slot==slot)return t->records[i].original;
 return 0;
}
/* 0 = failure, 1 = installed, 2 = already installed. */
static int hook_register(HookTable *t,void **slot,void *replacement,int (*write_slot)(void **,void *)){
 if(!slot||!*slot||!replacement)return 0;
 unsigned i;
 for(i=0;i<64;i++)if(t->records[i].slot==slot)return (*slot==replacement&&t->records[i].replacement==replacement)?2:0;
 if(*slot==replacement)return 0;
 for(i=0;i<64;i++)if(!t->records[i].slot){
  HookRecord *r=&t->records[i];r->original=*slot;r->replacement=replacement;r->slot=slot;
  if(write_slot(slot,replacement))return 1;
  r->slot=0;r->original=0;r->replacement=0;return 0;
 }
 return 0;
}
#endif
