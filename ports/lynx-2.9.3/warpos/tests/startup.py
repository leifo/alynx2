from emu import *
from unicorn.m68k_const import *
def startup(args,enter):
 m=Uc(UC_ARCH_M68K,UC_MODE_BIG_ENDIAN)
 # Unicorn 2.1.4 qemu/target/m68k/cpu.c indexes m68060 at 4, not 5.
 m.ctl_set_cpu_model(int(os.getenv('M68K_INDEX','4')))
 m.mem_map(0,0x800000)
 for a,b in zip(base,segs):m.mem_write(a,bytes(b))
 ex=0x50000; dos=0x54000; power=0x38000; proc=0x60000; cli=0x65000; cmd=0x68000
 m.mem_write(4,p(ex));m.mem_write(proc+172,p(cli>>2));m.mem_write(cli+16,p(cmd>>2))
 m.mem_write(cmd,bytes([len(args[0])])+args[0].encode())
 raw=(' '.join(args[1:])+'\n').encode()
 m.mem_write(0x70000,raw+b'\0')
 m.reg_write(UC_M68K_REG_A0,0x70000);m.reg_write(UC_M68K_REG_D0,len(raw))
 m.reg_write(UC_M68K_REG_A7,0x7f0000);m.mem_write(0x7f0000,p(end))
 def r(a):return u(m.mem_read(a,4))
 def transfer():
  pp=m.reg_read(UC_M68K_REG_A0)
  entry=r(pp);argc=r(pp+20);argv=r(pp+24);toc=r(pp+68)
  assert toc==sym['_LinkerDB'] and entry==sym['__ppc_startup']
  assert argc==len(args)
  wr(0x71000,bytes(m.mem_read(0x71000,4096)))
  assert [cstr(u(rd(argv+4*i,4))).decode() for i in range(argc)]==args
  for k in ('_PowerPCBase','_SysBase','_DOSBase','__stdin','__stdout','__stderr'):
   assert r(sym[k]);wr(sym[k],p(r(sym[k])))
  result=enter(argc,argv)
  m.mem_write(pp+20,p(result))
  return 0
 def library():
  name=bytes(m.mem_read(m.reg_read(UC_M68K_REG_A1),32)).split(b'\0')[0]
  return {b'dos.library':dos,b'powerpc.library':power}[name]
 handlers={ex-294:lambda:proc,ex-552:library,ex-414:lambda:0,power-54:lambda:0x71000,
           power-30:transfer,power-60:lambda:0,dos-54:lambda:1,dos-60:lambda:2}
 def vector(uc,addr,size,data):m.reg_write(UC_M68K_REG_D0,handlers[addr]())
 for a in handlers:
  m.mem_write(a,b'\x4e\x75')
  m.hook_add(UC_HOOK_CODE,vector,begin=a,end=a)
 m.hook_add(UC_HOOK_INTR,lambda uc,n,d:(_ for _ in ()).throw(ValueError((n,hex(uc.reg_read(UC_M68K_REG_PC))))))
 m.emu_start(base[0],end,count=100000)
 assert m.reg_read(UC_M68K_REG_PC)==end
 return m.reg_read(UC_M68K_REG_D0)
