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

u.PostMessageW.argtypes=[W.HWND,W.UINT,W.WPARAM,W.LPARAM];u.GetWindowLongPtrW.argtypes=[W.HWND,C.c_int];u.GetWindowLongPtrW.restype=C.c_ssize_t
fixture=Path(sys.argv[3]).resolve()/'channels.nsf';raw=bytearray(fixture.read_bytes());raw[6]=80;audio=out/'tracks.nsf';audio.write_bytes(raw)
env=dict(os.environ,SDL_AUDIODRIVER='dummy',NGMV_TEST_SESSION='tools-and-tracks',NGMV_TEST_SNAPSHOT_MS='20000',NGMV_SETTINGS_TEST_FILE=str(settings))
p=subprocess.Popen([str(exe),'--snapshot',str(audio),str(out/'main.bmp'),'--size=1920x1080'],env=env,creationflags=subprocess.CREATE_NO_WINDOW)
try:
 main=wait(lambda:find(p.pid,'NintendoMusicStudioWindow'));state=lambda n,b=0:send(main,0x8000+74,n,b);wait(lambda:state(0));press=lambda h,id:send(u.GetDlgItem(h,id),0xf5)
 def click(x,y):
  rr=W.RECT();u.GetClientRect(main,C.byref(rr));scale=min(rr.right/1920,rr.bottom/1080);lx=int((rr.right-1920*scale)/2+x*scale);ly=int((rr.bottom-1080*scale)/2+y*scale);pos=lx|(ly<<16);send(main,0x201,1,pos);send(main,0x202,0,pos)
 click(270,164);tracks=wait(lambda:find(p.pid,'NintendoMusicStudioTracks'));lb=u.GetDlgItem(tracks,2901);check_work_area(tracks)
 assert send(lb,0x18b)==80 and u.GetWindowLongPtrW(lb,-16)&0x200000,'Missing track list/vertical scrollbar'
 send(lb,0x197,0)
 for i in range(4):send(lb,0x20a,((-120&0xffff)<<16),0)
 assert send(lb,0x18e)>0,'Mouse wheel did not scroll list'
 edit(tracks,2900,'77');assert send(lb,0x18b)==1
 press(tracks,1);wait(lambda:state(29)==76);assert state(1),'Choosing a track did not autoplay'
 edit(tracks,2900,'no_such_item_nms');assert send(lb,0x18b)==0 and not u.IsWindowEnabled(u.GetDlgItem(tracks,1))
 edit(tracks,2900,'');assert send(lb,0x18b)==80
 send(lb,0x186,12);u.PostMessageW(lb,0x100,13,0);wait(lambda:state(29)==12)
 capture(tracks,'tracks');press(tracks,2)
 send(main,0x100,0x7b);remote=wait(lambda:find(p.pid,'NintendoMusicStudioRemote'));capture(remote,'remote');press(remote,2107);eq=wait(lambda:find(p.pid,'NintendoMusicStudioEqualizer'));capture(eq,'equalizer')
 press(remote,2128);custom=wait(lambda:find(p.pid,'NintendoMusicStudioRecordingStyle'));capture(custom,'customization');check_work_area(custom)
 press(remote,2114);hidden=wait(lambda:find(p.pid,'NintendoMusicStudioHiddenChannels'));capture(hidden,'hidden')
 send(main,0x100,0x76);spectrum=wait(lambda:find(p.pid,'NintendoMusicStudioSpectrumChoices'));capture(spectrum,'spectrum')
 click(980,48);export=wait(lambda:find(p.pid,'NintendoMusicStudioExport'));capture(export,'export')
 send(main,0x100,0x70);about=wait(lambda:find(p.pid,'NintendoMusicStudioInfo'));capture(about,'about')
 # MIDI menu remains a native keyboard-accessible menu, but all rows are themed.
 u.PostMessageW(main,0x100,0x77,0);menu=wait(lambda:find(p.pid,'#32768'));capture(menu,'midi-menu');u.PostMessageW(main,0x1f,0,0);wait(lambda:not u.IsWindow(menu))
 colors={}
 for name in ['tracks','remote','equalizer','customization','hidden','spectrum','export','about','midi-menu']:
  data=(out/(name+'.bmp')).read_bytes();w=struct.unpack_from('<i',data,18)[0];h=abs(struct.unpack_from('<i',data,22)[0]);amount=pixels(out/(name+'.bmp'),(12,18,28))+pixels(out/(name+'.bmp'),(18,27,40))
  assert amount>w*h*.3,(name,'Dark theme missing',amount,w*h);colors[name]=amount
 send(main,0x113,2);assert p.wait(timeout=10)==0
finally:
 if p.poll()is None:p.terminate();p.wait(timeout=5)
(out/'result.json').write_text(json.dumps({'pass':True,'NSFTracks':80,'wheelScroll':True,'verticalScrollbar':True,'searchOriginalIndex77':True,'keyboardSelect':True,'autoPlay':True,'themedWindows':colors,'audio':'dummy'},indent=2))
print('PASS searchable 80-track list, wheel, scrollbar, correct original index, keyboard/autoplay and nine dark UI surfaces')
