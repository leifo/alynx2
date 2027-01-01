from emu import *
import sys,io,pathlib
for i,k in enumerate(['stdin','stdout','stderr']):wr(sym['__'+k],p(i+1))
hook('___WarpIsInteractive',lambda:0)
hook('__chkabort',lambda:0)
hook('_OpenLibrary',lambda s:0 if os.getenv('NO_TCP') and cstr(s)==b'bsdsocket.library' else 0x34000,1)
hook('_CloseLibrary',lambda:0)
hook('_GetVar',lambda:-1)
hook('_SetVar',lambda:1)
hook('_getenv',lambda:0)
hook('_time',lambda:1400000000)
hook('_Delay',lambda:0)
hook('_SetSignal',lambda:0)
decimal = os.getenv('ALYNX_TEST_DECIMAL')
if decimal:
 import check_locale
 check_locale.install(decimal)
else:
 assert '_setlocale' not in sym  # See patch.py: printf needs the C locale.
task=alloc(512);wr(task+8,b'\x0d')
hook('_FindTask',lambda:task)
files={x.name.lower():x.read_bytes() for x in pathlib.Path('ALynxSC12').iterdir() if x.is_file()}
buffer_line=b'1234567890'*6+b'123'
files['buffered.txt']=(buffer_line+b'\n')*514+b'tail-ok\n'
buffer_handles=set()
buffer_reads=[]
dirs=['t:','ram:','progdir:','dh0:','dh0:alynx']
def path(a):
 n=cstr(a).decode('latin1').lower()
 for pre in ('dh0:alynx/','progdir:'):
  if n.startswith(pre) and len(n)>len(pre):return n[len(pre):]
 return n
locks={}
def lock(a):
 name=path(a);print('lock',name)
 if name not in files and name not in dirs: return 0
 l=100+len(locks);locks[l]=name;return l
def examine(l,fib):
 name=locks[l];wr(fib+4,p(2 if name in dirs else -3));wr(fib+124,p(len(files.get(name,b''))))
 return 1
def namefrom(l,b,n):
 s=('DH0:ALynx/'+locks[l]).encode('latin1')+b'\0'
 if len(s)>n:return 0
 wr(b,s);return 1
hook('_Lock',lock,1);hook('_UnLock',lambda:0);hook('_NameFromLock',namefrom,3)
hook('_AllocDosObject',lambda:alloc(260));hook('_FreeDosObject',lambda:0);hook('_Examine',examine,2)
fd={1:io.BytesIO(),2:io.BytesIO(),3:io.BytesIO()}
def newfile(fp,a):
 name=path(a);print('open',name,hex(a),hex(reg(4)),reg(5),where(cpu.reg_read(UC_PPC_REG_LR)))
 if name not in files:return 0
 h=1+len(fd)
 if name=='buffered.txt':buffer_handles.add(h)
 fd[h]=io.BytesIO(files[name]);wr(fp,p(h));return h
def read(h,b,n):
 if h in buffer_handles:buffer_reads.append(n)
 s=fd[h].read(n);wr(b,s);return len(s)
def write(h,b,n):
 s=rd(b,n);print('out',h,s[:100]) if h==3 else None
 return fd[h].write(s)
def seek(h,o,m):
 pos=fd[h].tell();fd[h].seek(o if o<2**31 else o-2**32,(m+1)&0xffffffff);return pos
hook('___read',read,3);hook('___write',write,3);hook('___open',newfile,2);hook('___close',lambda:1);hook('___seek',seek,3)
hook('_IoErr',lambda:0) if '_IoErr' in sym else None
from startup import startup
netlog=[];requests=[]
if '_SocketBase' in sym:exec(open('nettest.py').read())
def enter(argc,argv):
 wr(0x38000-0x22c,p(0x32000))
 wr(0x38000-0x15a,p(0x32040))
 wr(task+0x3a,p(0x1e80000))
 hook(0x32000,lambda x,n:0 if n==524288 else 1,2)
 hook(0x32040,lambda:task)
 return call('__ppc_startup',argc,argv)
args=['ALynxLocalPPC' if local else 'ALynxPPC','-cfg=PROGDIR:lynx.cfg','-dump','-nolist']+sys.argv[1:]
status=startup(args,enter)
if decimal:
 assert status == 0, status
 check_locale.verify(decimal)
print('status',status,'stdout',fd[2].getvalue()[:1600],'stderr',fd[3].getvalue()[:350])
print(netlog,requests)
if os.getenv('CHECK_DUMP'):
 out=fd[2].getvalue()
 token=sys.argv[-1]
 expect={'buffered.txt':b'tail-ok', 'TestDisplay.html':b'Opperm\xe4nner, \xdcberblick, S\xfcdstrand, Stra\xdfe.',
         'TestGuide':b'Open the chapter', 'Test.doc':b'Open(<file>) & Close()',
         'TestForm.html':b'Local input test','example.html':b'ALynx link target',
         'TestMarkdown.md':b'Markdown on the Amiga','-version':b'Lynx Version 2.9.3'}
 if token in expect:
  assert status==0 and expect[token] in out and not netlog
  if token=='buffered.txt':
   assert 32768 in buffer_reads,buffer_reads
   assert out.count(buffer_line)==514
  if token=='TestDisplay.html':assert b'SCRIPT MUST STAY HIDDEN' not in out and b'Text after script.' in out
 elif token.startswith('https:'):
  assert status==20 and b'HTTPS' in out and not netlog
 elif os.getenv('NO_TCP'):
  assert status==20 and b'bsdsocket.library' in out and not netlog
 else:
  assert status==0 and b'WarpOS HTTP OK' in out and len(requests)==1
  assert requests[0].startswith(b'GET / HTTP/1.1\r\nHost: example.test\r\n') and b'WarpOS; PowerPC' in requests[0]
  assert netlog.count(78)>1 and netlog.count(120)==1
 print('PASS',args[0],token,'RC',status, 'NO_TCP' if os.getenv('NO_TCP') else '')
