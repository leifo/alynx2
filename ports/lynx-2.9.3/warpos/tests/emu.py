from load import *
from unicorn import *
from unicorn.ppc_const import *
import bisect
cpu=Uc(UC_ARCH_PPC,UC_MODE_PPC32|UC_MODE_BIG_ENDIAN)
cpu.ctl_set_cpu_model(UC_CPU_PPC32_604E_V2_4)
cpu.mem_map(0x10000,0x2000000)
wr=cpu.mem_write
rd=lambda a,n:bytes(cpu.mem_read(a,n))
def cstr(a):return rd(a,8192).split(b'\0')[0]
def reg(i):return cpu.reg_read(UC_PPC_REG_0+i)
def setr(i,v):cpu.reg_write(UC_PPC_REG_0+i,v&0xffffffff)
for addr,b in zip(base,segs):wr(addr,bytes(b))
setr(2,sym['_LinkerDB']);setr(1,0x1f00000)
cpu.reg_write(UC_PPC_REG_MSR,0x2000)
end=0x20000
ptr=0x400000
allocs={}
def alloc(size):
 global ptr
 a=ptr;ptr+=(size+31)&~15
 assert ptr<0x1d00000,(hex(ptr),size)
 allocs[a]=size
 return a
def buf(data):
 if type(data)==str:data=data.encode('latin1')
 a=alloc(len(data)+1);wr(a,data+b'\0');return a
def realloc(a,n):
 b=alloc(n)
 if a:wr(b,rd(a,min(allocs[a],n)))
 return b
def hook(name,fn,nargs=0):
 addr=sym[name] if isinstance(name,str) else name
 def cb(cpu,addr,size,data):
  val=fn(*[reg(3+i) for i in range(nargs)])
  if val!=None:setr(3,val)
  cpu.reg_write(UC_PPC_REG_PC,cpu.reg_read(UC_PPC_REG_LR))
 cpu.hook_add(UC_HOOK_CODE,cb,begin=addr,end=addr)
hook('_malloc',alloc,1);hook('_calloc',lambda n,s:alloc(n*s),2);hook('_realloc',realloc,2);hook('_free',lambda:None)
rev={v:k for k,v in sym.items() if base[1]<=v<base[2]}
keys=sorted(rev)
def where(a):
 i=bisect.bisect_right(keys,a)-1
 return rev[keys[i]]+'+'+hex(a-keys[i]) if i>=0 else hex(a)
def call(name,*args):
 sp=reg(1)
 for i,a in enumerate(args):setr(i+3,a)
 cpu.reg_write(UC_PPC_REG_LR,end)
 try:
  cpu.emu_start(sym[name],end,count=40000000)
  assert cpu.reg_read(UC_PPC_REG_PC)==end
 except:
  pc=cpu.reg_read(UC_PPC_REG_PC)
  print('PC',hex(pc),where(pc),'LR',where(cpu.reg_read(UC_PPC_REG_LR)),[hex(reg(i)) for i in range(12)])
  dis(pc-12,9)
  a=reg(1)
  for _ in range(20):
   if not a:break
   print(hex(a),where(u(rd(a+8,4))))
   a=u(rd(a,4))
  raise
 assert reg(1)==sp and reg(2)==sym['_LinkerDB']
 return reg(3)
if __name__=='__main__':
 assert u(rd(sym['___stack'],4))==524288
 assert call('_stricmp',buf('AmIGA'),buf('Amiga'))==0
 b=buf('a%20b%2Fc')
 call('_HTUnEscape',b);print(cstr(b));assert cstr(b)==b'a b/c'
 a=call('_HTParse',buf('../test.html'),buf('file://localhost/DH0/abc/page.html'),31)
 print(cstr(a));assert cstr(a)==b'file://localhost/DH0/test.html'
 b=alloc(256);call('wos_sprintf',b,buf('%s %d / %x'),buf('WarpOS'),604,0x1234)
 print(cstr(b));assert cstr(b)==b'WarpOS 604 / 1234'
 a=alloc(4);call('_HTSprintf0',a,buf('ALynx %s %d'),buf('PPC'),604)
 print(cstr(u(rd(a,4))));assert cstr(u(rd(a,4)))==b'ALynx PPC 604'
 # Status line format. It failed on hardware with a decimal comma locale.
 wr(a,p(0));call('_HTSprintf0',a,buf('-more- %.12s'),buf('file://localhost/'))
 print(cstr(u(rd(a,4))));assert cstr(u(rd(a,4)))==b'-more- file://local'
 output=[]
 hook(0x31000,lambda s,n:output.append(rd(s,n)),2)
 txt=b'# Amiga 4000\n\n**CyberStormPPC** & WarpOS\n'
 assert call('_md_html',buf(txt),len(txt),0x31000,0,0,0)==0
 print(b''.join(output));assert b'<strong>CyberStormPPC</strong>' in b''.join(output)
 wr(sym['_PowerPCBase'],p(0x38000));wr(0x38000-0x12a,p(0x33000))
 def check_tags(power,block):
  assert u(rd(block+4,4))==(-606 & 0xffffffff)
  tags=u(rd(block+56,4))
  assert rd(tags,20)==b''.join(p(x) for x in (0x80000064,320,0x80000065,200,0))
  wr(block+20,p(0x43210))
  return 0
 hook(0x33000,check_tags,2)
 assert call('wos_OpenWindowTags',0,0x80000064,320,0x80000065,200,0)==0x43210
 print('OpenWindowTags parameter transfer OK')
