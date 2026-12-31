# Called by dump.py in a fresh emulator. No network access.
wr(sym['_PowerPCBase'],p(0x38000));wr(0x38000-0x12a,p(0x33000))
netlog=[];requests=[]
body=b'<html><title>PPC</title><body><h1>WarpOS HTTP OK</h1><a href="/more">Local link</a></body></html>'
response=io.BytesIO(b'HTTP/1.0 200 OK\r\nContent-Type: text/html\r\nContent-Length: '+str(len(body)).encode()+b'\r\n\r\n'+body)
def dispatch(base,pp):
 def get(k):return u(rd(pp+k,4))
 op=-get(4)&0xffffffff
 d0,d1,d2,a0,a1,a2,a3=[get(20+4*i) for i in [0,1,2,8,9,10,11]]
 netlog.append(op);result=0
 assert get(0)==0x34000 and get(76)==0x34000
 if op==294:assert u(rd(a0,4)) in (0x80000031,0x80000003)
 elif op==210:
  assert cstr(a0)==b'example.test'
  result=buf(p(a0)+p(0)+p(2)+p(4)+p(buf(p(buf(p(0xc0000201)))+p(0))))
 elif op==30:assert (d0,d1,d2)==(2,1,6)
 elif op==114:assert d0==0 and d1==0x8004667e
 elif op==54:
  assert d0==0 and d1==16 and rd(a0,8)==bytes.fromhex('10020050c0000201'),rd(a0,8)
 elif op==66:
  requests.append(rd(a0,d1));result=d1
 elif op==126:
  assert d0==1 and u(rd(a0,4))==1
  result=1
 elif op==78:
  part=response.read(min(d1,37));wr(a0,part);result=len(part)
 elif op==120:assert d0==0
 elif op==282:wr(a0,b'amiga\0')
 else:raise ValueError(op)
 wr(pp+20,p(result))
 return 0
hook(0x33000,dispatch,2)
