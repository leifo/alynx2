import os
local=os.environ.get('PROFILE')=='local'
from struct import unpack_from,pack,pack_into
import re
def u(b,o=0): return unpack_from('>I',b,o)[0]
def p(v):return pack('>I',v&0xffffffff)
f=open('ALynxLocalPPC' if local else 'ALynxPPC','rb').read()
def get():
 global i
 i+=4
 return u(f,i-4)
i=0
assert get()==1011 and get()==0
n=get();assert get()==0 and get()==n-1
sizes=[(get()&0x3fffffff)*4 for j in range(n)]
base=[0x100000]
for s in sizes:base.append(base[-1]+((s+4095)&~4095))
segs=[]; rel=0
for j,size in enumerate(sizes):
 typ=get()&0xffff
 assert typ in (1001,1002,1003),(j,typ)
 z=get()*4;assert z<=size
 b=bytearray(size)
 if typ!=1003:b[:z]=f[i:i+z];i+=z
 while True:
  typ=get()
  if typ==1010:break
  assert typ==1004,(j,typ)
  while (num:=get()):
   tgt=get();rel+=num
   for k in range(num):
    o=get();assert o+4<=size and tgt<n
    pack_into('>I',b,o,(u(b,o)+base[tgt])&0xffffffff)
 segs.append(b)
assert i==len(f)
sym={};idx=-1
for l in open('offline.map' if local else 'local.map'):
 if l.startswith('Symbols of '):
  idx+=1
  if idx==0 and l.startswith('Symbols of .text:'):idx=1
 m=re.match('  0x([0-9a-f]+) (.*?): global reloc',l)
 if m:sym[m[2]]=base[idx]+int(m[1],16)
sym["_LinkerDB"]=base[2]+0x7ffe
print(n,'hunks',rel,'relocs',len(sym),'symbols',hex(base[-1]))
from capstone import *
cs=Cs(CS_ARCH_PPC,CS_MODE_32|CS_MODE_BIG_ENDIAN)
def dis(a,count):
 if type(a)==str:a=sym[a]
 for t in cs.disasm(segs[1][a-base[1]:a-base[1]+4*count],a):print(hex(t.address),t.mnemonic,t.op_str)
if __name__=='__main__':
 print({k:hex(sym[k]) for k in ['_main','_LinkerDB','___stack','_OpenLibrary']})
 dis(base[1],24)
 dis('_OpenLibrary',16)
 dis('_NativePath',22)
