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

u.PostMessageW.argtypes=[W.HWND,W.UINT,W.WPARAM,W.LPARAM]
u.IsWindowEnabled.argtypes=[W.HWND];u.IsWindowEnabled.restype=W.BOOL
results=[]
env=dict(os.environ,SDL_AUDIODRIVER='dummy',NGMV_TEST_SESSION='color-picker',NGMV_TEST_SNAPSHOT_MS='20000',NGMV_SETTINGS_TEST_FILE=str(settings))
p=subprocess.Popen([str(exe),'--snapshot',str(audio),str(out/'main.bmp'),'--size=1920x1080'],env=env,creationflags=subprocess.CREATE_NO_WINDOW)
try:
 main=wait(lambda:find(p.pid,'NintendoMusicStudioWindow'));wait(lambda:send(main,0x8000+74,0));send(main,0x100,0x7b);remote=wait(lambda:find(p.pid,'NintendoMusicStudioRemote'));send(u.GetDlgItem(remote,2128),0xf5);custom=wait(lambda:find(p.pid,'NintendoMusicStudioRecordingStyle'))
 for fullscreen in (False,True):
  if fullscreen:send(main,0x100,0x7a)
  for button,field,rgb in [(2808,2807,(21,54,90)),(2804,2803,(0,255,51)),(2806,2805,(255,192,0)),(2829,2828,(112,64,32))]:
   old=text(u.GetDlgItem(custom,field))
   u.PostMessageW(u.GetDlgItem(custom,button),0xf5,0,0);d=wait(lambda:find(p.pid,'#32770'));check_work_area(d)
   assert not u.IsWindowEnabled(custom),'Picker must block only its owner'
   for control,value in zip((706,707,708),rgb):
    edit(d,control,value);send(d,0x111,(0x300<<16)|control,u.GetDlgItem(d,control))
   send(d,0x111,1,0);wait(lambda:not find(p.pid,'#32770'))
   expected='#%02X%02X%02X'%rgb;assert text(u.GetDlgItem(custom,field))==expected
   u.PostMessageW(u.GetDlgItem(custom,button),0xf5,0,0);d=wait(lambda:find(p.pid,'#32770'));send(d,0x111,2,0);wait(lambda:not find(p.pid,'#32770'))
   assert text(u.GetDlgItem(custom,field))==expected and u.IsWindowEnabled(custom)
   results.append({'fullscreen':fullscreen,'button':button,'value':expected,'acceptedAndCancelled':True,'workArea':True})
 send(u.GetDlgItem(custom,2823),0xf5);assert settings.with_name(settings.name+'.recording').is_file()
 send(main,0x113,2);assert p.wait(timeout=10)==0
finally:
 if p.poll()is None:p.terminate();p.wait(timeout=5)
(out/'result.json').write_text(json.dumps({'pass':True,'checks':results,'audio':'dummy','method':'real native picker dialog, RGB edit notifications, OK and Cancel; owned test processes only'},indent=2))
print('PASS all four native color pickers: windowed/fullscreen, accept/cancel, visible work area, owner re-enabled and saved')
