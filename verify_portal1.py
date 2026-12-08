"""Offline compatibility check of the exact Portal 1 modules. Does not execute them."""
import struct, sys, pathlib, hashlib
root=pathlib.Path(sys.argv[1]); U=lambda b,i:struct.unpack_from('<I',b,i)[0]
class PE:
 def __init__(self,path,stamp,size):
  self.b=path.read_bytes(); b=self.b; n=U(b,60); assert b[n:n+4]==b'PE\0\0' and U(b,n+8)==stamp and U(b,n+0x50)==size
  self.base=U(b,n+0x34); sh=n+24+struct.unpack_from('<H',b,n+20)[0];self.sec=[]
  for i in range(struct.unpack_from('<H',b,n+6)[0]):
   vs,rva,sz,raw=struct.unpack_from('<IIII',b,sh+40*i+8); self.sec.append((rva,sz,raw))
  print(path.name,hashlib.sha256(b).hexdigest())
 def read(self,r,n):
  for a,s,o in self.sec:
   if a<=r and r+n<=a+s:return self.b[o+r-a:o+r-a+n]
  raise ValueError(hex(r))
 def code(self,r,expected): assert self.read(r,len(bytes.fromhex(expected)))==bytes.fromhex(expected),hex(r)
 def vt(self,r,slots):
  for i,target in slots.items(): assert U(self.read(r+i*4,4),0)==self.base+target,(hex(r),i)
 def call(self,r,target):
  b=self.read(r,5); assert b[0]==0xe8 and r+5+struct.unpack_from('<i',b,1)[0]==target
c=PE(root/'portal/bin/client.dll',0x68362d89,0x5d6000)
e=PE(root/'bin/engine.dll',0x675781e6,0x6d9000)
s=PE(root/'portal/bin/server.dll',0x67578384,0x83e000)
c.vt(0x3fadac,{0:0x22f330,16:0x16700,17:0x10a380,18:0x109fe0});c.code(0x10a380,'55 8b ec 83 ec 58');c.code(0x10a5bc,'c2 04 00')
c.vt(0x3da768,{5:0x1cc690,6:0x1e3e60,7:0x1cc180});c.code(0x1e3e60,'55 8b ec 81 ec fc 01');c.code(0x1e4d18,'c2 0c 00');c.code(0x1ccbb0,'ff 50 18')
c.vt(0x3f7f3c,{0:0x228520,223:0x228b20,224:0x228ed0,225:0x1351c0});c.code(0x228ed0,'55 8b ec 83 ec 30');c.code(0x22901d,'c2 08 00');c.code(0x1cd2a4,'ff 90 80 03 00 00')
c.vt(0x3daf54,{7:0x1d2050,8:0x1d1fe0,9:0x1d2ae0});c.code(0x1d1fe0,'55 8b ec');c.code(0x1d2039,'c2 0c 00')
e.vt(0x3231c0,{7:0xc6b40,26:0x1b4b70});e.code(0xc6b73,'c2 04 00');e.code(0x1b4b79,'0f 94 c0 c3')
s.vt(0x614d7c,{272:0x46c940,273:0x46cb20});s.code(0x46a860,'55 8b ec 81 ec 98 01');s.code(0x46aea9,'c2 0c 00');s.code(0x46a706,'6a 00 6a 00 6a 00');s.code(0x46a7b6,'6a 00 6a 00 6a 01');s.call(0x46a70e,0x46a860);s.call(0x46a7be,0x46a860)
# Evidence for camera structure field offsets and optional firing vector argument.
c.code(0x1ccf9c,'8d 77 4c');c.code(0x1ccfa2,'8d 5f 40');c.code(0x1cc90f,'d9 5e 38');c.code(0x1cca45,'f3 0f 11 4e 6c');s.code(0x46abdb,'f3 0f 10 0b f3 0f 10 53 04 f3 0f 10 5b 08');s.code(0xfdfa0,'8b 91 60 04 00 00')
print('PASS: build metadata, six vtables, ABI return sizes, fire call targets and layout evidence')
# Alpha 3: player pickup only, matching UpdateObject's two arguments and bool return.
s.vt(0x60ce5c,{0:0x43f870,131:0x122ac0,267:0x4dce0})
s.vt(0x613144,{0:0x45e2a0,97:0x4690e0})
s.code(0x45e2a6,'8d 8e 38 03 00 00 c7 01 80 2f 61 10')
s.code(0x468300,'53 8b dc 83 ec 08');s.code(0x468814,'c2 08 00');s.code(0x468f35,'c2 08 00')
s.code(0x468368,'8b 8e 50 20 00 00');s.code(0x468377,'8b 15 fc c9 66 10')
s.code(0x469106,'8b 96 c8 23 00 00');s.code(0x468687,'80 b8 c1 12 00 00 00')
s.code(0x4683f2,'8b 80 0c 02 00 00 ff d0');s.code(0x468584,'ff 90 2c 04 00 00')
s.code(0x4dcf2,'c2 04 00');s.code(0x122b6a,'c3')
s.code(0x4682c4,'52 8b ce');s.code(0x469327,'50 8d 8e 38 03 00 00')
s.call(0x4682c7,0x468300);s.call(0x46932e,0x468300);s.call(0x469078,0x468300)
print('PASS: player carry vtables, embedded controller layout, local pickup call targets and native ABI')

# Alpha 4: native PlayerUse and FindUseEntity call EyeVectors(forward,right,up).
s.vt(0x60ce5c,{407:0x441690,409:0x443ff0})
s.code(0x4416b0,'8b 86 88 0a 00 00 0b 86 80 0a 00 00 8b 8e 84 0a 00 00 0b c1 a8 20')
s.code(0x4417a1,'8b 80 64 06 00 00 ff d0')
s.code(0x4417ad,'6a 00 85 ff 0f 85 ad 00 00 00 50 8d 45 e4 50')
s.code(0x444014,'8b f9 50 6a 00 8d 45 d4 89 7d ec 50')
s.code(0x122c60,'55 8b ec 56 8b f1');s.code(0x122c93,'c2 0c 00');s.code(0x122cb2,'c2 0c 00')
s.call(0x4417bc,0x122c60);s.call(0x444020,0x122c60)
print('PASS: native PlayerUse and FindUseEntity EyeVectors call sites, IN_USE mask and ABI')
