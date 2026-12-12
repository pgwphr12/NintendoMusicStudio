from pathlib import Path
import ctypes as C
from ctypes import wintypes as W
import os,subprocess,sys,time,wave,struct,math,json
exe=Path(sys.argv[1]).resolve();out=Path(sys.argv[2]).resolve();out.mkdir(parents=True,exist_ok=True)
audio=out/'fixture.vgm';data=bytearray(0x100);data[:4]=b'Vgm '
struct.pack_into('<I',data,8,0x150);struct.pack_into('<I',data,0x0c,3579545);struct.pack_into('<I',data,0x34,0xcc)
data.extend([0x50,0x80,0x50,0x01,0x50,0x90,0x62]);loop=len(data)
data.extend([0x50,0x9f,0x62,0x50,0x90,0x62,0x66]);struct.pack_into('<I',data,4,len(data)-4)
struct.pack_into('<I',data,0x18,2205);struct.pack_into('<I',data,0x1c,loop-0x1c);struct.pack_into('<I',data,0x20,1470);audio.write_bytes(data)
second=bytearray(data[:-1]);second.extend([0x61,0x44,0xac,0x66]);struct.pack_into('<I',second,4,len(second)-4);struct.pack_into('<I',second,0x18,46305);struct.pack_into('<I',second,0x20,45570);(out/'fixture2.vgm').write_bytes(second)
settings=out/'settings.ini';settings.write_text('controlsRevision=1415\nrecording=0\nautoplay=1\nrepeat=1\nreverb=0\nuiLanguage=0\n')
u=C.WinDLL('user32',use_last_error=True);CB=C.WINFUNCTYPE(W.BOOL,W.HWND,W.LPARAM)
u.GetWindowThreadProcessId.argtypes=[W.HWND,C.POINTER(W.DWORD)];u.GetClassNameW.argtypes=[W.HWND,W.LPWSTR,C.c_int]
u.GetDlgItem.argtypes=[W.HWND,C.c_int];u.GetDlgItem.restype=W.HWND;u.GetClientRect.argtypes=[W.HWND,C.POINTER(W.RECT)]
u.SendMessageTimeoutW.argtypes=[W.HWND,W.UINT,W.WPARAM,W.LPARAM,W.UINT,W.UINT,C.POINTER(C.c_size_t)]
def send(h,m,a=0,b=0):
 r=C.c_size_t();assert u.SendMessageTimeoutW(h,m,a,b,2,3000,C.byref(r));return r.value
def find(pid,name):
 matches=[]
 @CB
 def cb(h,_):
  p=W.DWORD();u.GetWindowThreadProcessId(h,C.byref(p));s=C.create_unicode_buffer(128);u.GetClassNameW(h,s,128)
  if p.value==pid and s.value==name:matches.append(h)
  return True
 u.EnumWindows(cb,0);return matches[0] if matches else None
def wait(fn):
 end=time.monotonic()+10
 while time.monotonic()<end:
  x=fn()
  if x:return x
  time.sleep(.03)
 raise AssertionError('Owned window timeout')

u.GetWindowTextW.argtypes=[W.HWND,W.LPWSTR,C.c_int];u.GetWindowRect.argtypes=[W.HWND,C.POINTER(W.RECT)]
def text(h):
 b=C.create_unicode_buffer(32768);send(h,0xd,len(b),C.addressof(b));return b.value
def rect(h):
 r=W.RECT();u.GetWindowRect(h,C.byref(r));return r
def capture(h,name):
 g=C.WinDLL('gdi32');u.GetDC.argtypes=[W.HWND];u.GetDC.restype=W.HDC;u.ReleaseDC.argtypes=[W.HWND,W.HDC];u.PrintWindow.argtypes=[W.HWND,W.HDC,W.UINT]
 g.CreateCompatibleDC.argtypes=[W.HDC];g.CreateCompatibleDC.restype=W.HDC;g.CreateCompatibleBitmap.argtypes=[W.HDC,C.c_int,C.c_int];g.CreateCompatibleBitmap.restype=W.HBITMAP;g.SelectObject.argtypes=[W.HDC,W.HGDIOBJ];g.SelectObject.restype=W.HGDIOBJ;g.GetDIBits.argtypes=[W.HDC,W.HBITMAP,W.UINT,W.UINT,C.c_void_p,C.c_void_p,W.UINT];g.DeleteObject.argtypes=[W.HGDIOBJ];g.DeleteDC.argtypes=[W.HDC]
 r=W.RECT();u.GetClientRect(h,C.byref(r));w,z=r.right,r.bottom;dc=u.GetDC(h);mem=g.CreateCompatibleDC(dc);bmp=g.CreateCompatibleBitmap(dc,w,z);old=g.SelectObject(mem,bmp)
 try:
  u.PrintWindow(h,mem,1);g.SelectObject(mem,old)
  info=struct.pack('<IiiHHIIiiII',40,w,-z,1,32,0,w*z*4,0,0,0,0);buf=C.create_string_buffer(w*z*4);assert g.GetDIBits(mem,bmp,0,z,buf,C.create_string_buffer(info),0)==z
  (out/(name+'.bmp')).write_bytes(struct.pack('<2sIHHI',b'BM',54+w*z*4,0,0,54)+info+buf.raw)
 finally:g.SelectObject(mem,old);g.DeleteObject(bmp);g.DeleteDC(mem);u.ReleaseDC(h,dc)

class MonitorInfo(C.Structure):
 _fields_=[('size',W.DWORD),('monitor',W.RECT),('work',W.RECT),('flags',W.DWORD)]
u.MonitorFromWindow.argtypes=[W.HWND,W.DWORD];u.MonitorFromWindow.restype=W.HANDLE
u.GetMonitorInfoW.argtypes=[W.HANDLE,C.POINTER(MonitorInfo)]
u.SetWindowPos.argtypes=[W.HWND,W.HWND,C.c_int,C.c_int,C.c_int,C.c_int,W.UINT]
def check_work_area(h):
 m=MonitorInfo();m.size=C.sizeof(m);assert u.GetMonitorInfoW(u.MonitorFromWindow(h,2),C.byref(m));r=rect(h);w=m.work
 assert r.left>=w.left and r.top>=w.top and r.right<=w.right and r.bottom<=w.bottom,('outside work area',r.left,r.top,r.right,r.bottom,w.left,w.top,w.right,w.bottom)
 return w

def edit(h,id,value):
 b=C.create_unicode_buffer(str(value));send(u.GetDlgItem(h,id),0xc,0,C.addressof(b))
def pixels(path,rgb):
 data=path.read_bytes();offset=struct.unpack_from('<I',data,10)[0];b,g,r=rgb[2],rgb[1],rgb[0];needle=bytes((b,g,r));return sum(data[i:i+3]==needle for i in range(offset,len(data),4))

env=dict(os.environ,SDL_AUDIODRIVER='dummy',NGMV_TEST_SESSION='lane-style',NGMV_TEST_SNAPSHOT_MS='20000',NGMV_SETTINGS_TEST_FILE=str(settings))
p=subprocess.Popen([str(exe),'--snapshot',str(audio),str(out/'main.bmp'),'--size='+(sys.argv[3] if len(sys.argv)>3 else '1920x1080')],env=env,creationflags=subprocess.CREATE_NO_WINDOW)
try:
 main=wait(lambda:find(p.pid,'NintendoMusicStudioWindow'));state=lambda n,b=0:send(main,0x8000+74,n,b);wait(lambda:state(0));send(main,0x100,0x7b);remote=wait(lambda:find(p.pid,'NintendoMusicStudioRemote'));press=lambda h,id:send(u.GetDlgItem(h,id),0xf5)
 if state(1):press(remote,2102)
 wait(lambda:not state(43));time.sleep(.15)
 if state(15):send(main,0x100,0x78)
 capture(main,'normal-before');press(remote,2128);custom=wait(lambda:find(p.pid,'NintendoMusicStudioRecordingStyle'));check_work_area(custom)
 assert send(u.GetDlgItem(custom,2827),0x147)==2
 edit(custom,2815,32);press(custom,2823) # Existing saved margin must not shorten the wave.
 send(main,0x100,0x78);time.sleep(.1);capture(main,'black-default')
 assert pixels(out/'black-default.bmp',(0,0,0))>1500000
 assert pixels(out/'black-default.bmp',(255,255,255))>3000
 data=(out/'black-default.bmp').read_bytes();width=struct.unpack_from('<i',data,18)[0];height=abs(struct.unpack_from('<i',data,22)[0]);offset=struct.unpack_from('<I',data,10)[0]
 for x in (0,width-1):assert sum(data[offset+(y*width+x)*4:offset+(y*width+x)*4+3]==b'\xff\xff\xff' for y in range(height))>0,'Wave does not reach the edge'
 assert pixels(out/'black-default.bmp',(18,24,35))==0 and pixels(out/'black-default.bmp',(16,22,32))==0
 edit(custom,2807,'#15365A');edit(custom,2828,'#704020')
 for style in (0,1,2):
  send(u.GetDlgItem(custom,2827),0x14e,style);press(custom,2823);time.sleep(.1);capture(main,'style'+str(style))
  assert pixels(out/('style'+str(style)+'.bmp'),(21,54,90))>50000
  if style==0:assert pixels(out/'style0.bmp',(18,24,35))+pixels(out/'style0.bmp',(16,22,32))>100000
  if style==1:assert pixels(out/'style1.bmp',(112,64,32))>100000
  if style==2:assert pixels(out/'style2.bmp',(112,64,32))==0 and pixels(out/'style2.bmp',(18,24,35))==0
 send(main,0x100,0x78);capture(main,'normal-after');assert (out/'normal-before.bmp').read_bytes()==(out/'normal-after.bmp').read_bytes()
 capture(custom,'controls');press(custom,2825);assert send(u.GetDlgItem(custom,2827),0x147)==2
 send(main,0x113,2);assert p.wait(timeout=10)==0
finally:
 if p.poll()is None:p.terminate();p.wait(timeout=5)
(out/'result.json').write_text(json.dumps({'pass':True,'defaultBlackAndNoLanes':True,'alternatingSolidHidden':True,'overallBackgroundSeparate':True,'normalViewPixelIdentical':True,'resetToHidden':True,'audio':'dummy'},indent=2))
print('PASS black default, no lane decoration, independent overall/lane colors, three lane styles, normal-view pixel identity and reset')
