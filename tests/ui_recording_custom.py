from pathlib import Path
import ctypes as C
from ctypes import wintypes as W
import os,subprocess,sys,time,wave,struct,math,json
from recording_file_dialog import choose
exe=Path(sys.argv[1]).resolve();out=Path(sys.argv[2]).resolve();out.mkdir(parents=True,exist_ok=True)
audio=out/'fixture.vgm';data=bytearray(0x100);data[:4]=b'Vgm '
struct.pack_into('<I',data,8,0x150);struct.pack_into('<I',data,0x0c,3579545);struct.pack_into('<I',data,0x34,0xcc)
data.extend([0x50,0x80,0x50,0x01,0x50,0x90,0x62]);loop=len(data)
data.extend([0x50,0x9f,0x62,0x50,0x90,0x62,0x66]);struct.pack_into('<I',data,4,len(data)-4)
struct.pack_into('<I',data,0x18,2205);struct.pack_into('<I',data,0x1c,loop-0x1c);struct.pack_into('<I',data,0x20,1470);audio.write_bytes(data)
second=bytearray(data[:-1]);second.extend([0x61,0x44,0xac,0x66]);struct.pack_into('<I',second,4,len(second)-4);struct.pack_into('<I',second,0x18,46305);struct.pack_into('<I',second,0x20,45570);(out/'fixture2.vgm').write_bytes(second)
settings=out/'settings.ini';settings.write_text('controlsRevision=1415\nrecording=0\nautoplay=1\nrepeat=1\nreverb=0\nuiLanguage=0\n')
legacy=out/'settings.ini.recording';legacy.write_text('version=1\nbackground=12345\nlaneBorders=1\n')
profile=out/'appearance.nmsrecording'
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
results=[]
for session in range(2):
 env=dict(os.environ,SDL_AUDIODRIVER='dummy',NGMV_TEST_SESSION='record-custom-'+str(session),NGMV_TEST_SNAPSHOT_MS='60000',NGMV_SETTINGS_TEST_FILE=str(settings))
 p=subprocess.Popen([str(exe),'--snapshot',str(audio),str(out/('main'+str(session)+'.bmp')),'--size=1920x1080'],env=env,creationflags=subprocess.CREATE_NO_WINDOW)
 try:
  main=wait(lambda:find(p.pid,'NintendoMusicStudioWindow'));state=lambda n,b=0:send(main,0x8000+74,n,b);wait(lambda:state(0));send(main,0x100,0x7b);remote=wait(lambda:find(p.pid,'NintendoMusicStudioRemote'))
  press=lambda h,id:send(u.GetDlgItem(h,id),0xf5)
  if state(1):press(remote,2102)
  wait(lambda:not state(43));time.sleep(.15)
  if state(15):send(main,0x100,0x78)
  capture(main,'normal-before'+str(session))
  before=[state(3),state(17),state(19,0),state(2)]
  press(remote,2128);custom=wait(lambda:find(p.pid,'NintendoMusicStudioRecordingStyle'));check_work_area(custom)
  assert not send(u.GetDlgItem(custom,2834),0xf0) and text(u.GetDlgItem(custom,2807))=='','Appearance was automatically restored'
  if session==1:
   choose(u,send,find,wait,p.pid,custom,2835,profile)
   wait(lambda:send(u.GetDlgItem(custom,2834),0xf0)==1)
  if session==0:
   press(custom,2834)
  assert text(u.GetDlgItem(custom,2801))
  if session==0:
   edit(custom,2802,'리드 [A] 🎵');edit(custom,2803,'#00FF33');edit(custom,2805,'#FFC000');edit(custom,2807,'#15365A');edit(custom,2809,'Consolas');edit(custom,2810,32);edit(custom,2813,5)
   send(u.GetDlgItem(custom,2814),0x14e,2);send(u.GetDlgItem(custom,2819),0x14e,2)
   for id,value in [(2815,20),(2816,20),(2817,16),(2818,12),(2820,-4),(2821,3)]:edit(custom,id,value)
   if send(u.GetDlgItem(custom,2812),0xf0):press(custom,2812)
   press(custom,2823);time.sleep(.15)
  else:
   assert text(u.GetDlgItem(custom,2802))=='리드 [A] 🎵'
   assert text(u.GetDlgItem(custom,2803))=='#00FF33'
   assert text(u.GetDlgItem(custom,2807))=='#15365A'
   assert text(u.GetDlgItem(custom,2809))=='Consolas' and text(u.GetDlgItem(custom,2810))=='32'
   assert send(u.GetDlgItem(custom,2814),0x147)==2 and send(u.GetDlgItem(custom,2819),0x147)==2
  capture(main,'normal-after'+str(session))
  assert (out/('normal-before'+str(session)+'.bmp')).read_bytes()==(out/('normal-after'+str(session)+'.bmp')).read_bytes(),'Recording style leaked into normal view'
  if session==0:
   combo=u.GetDlgItem(remote,2125);send(combo,0x14e,1);send(remote,0x111,(1<<16)|2125,combo)
   assert text(u.GetDlgItem(custom,2823))=='Apply' and text(u.GetDlgItem(custom,2814))=='2 columns'
   assert text(u.GetDlgItem(custom,2802))=='리드 [A] 🎵' and text(u.GetDlgItem(custom,2809))=='Consolas'
   capture(custom,'customization-english')
   send(combo,0x14e,0);send(remote,0x111,(1<<16)|2125,combo)
  capture(custom,'customization'+str(session))
  assert before==[state(3),state(17),state(19,0),state(2)],'Style changed playback state'
  send(main,0x100,0x78);assert state(15);time.sleep(.2);capture(main,'recording'+str(session))
  assert pixels(out/('recording'+str(session)+'.bmp'),(0x15,0x36,0x5a))>100000,'Recording background missing'
  assert pixels(out/('recording'+str(session)+'.bmp'),(0,255,51))>500,'Channel wave color missing'
  border=(0x2d,0x4e,0x72)
  assert pixels(out/('recording'+str(session)+'.bmp'),border)>2000,'Subtle outline missing with hidden lane background'
  press(custom,2834);press(custom,2823);time.sleep(.15);capture(main,'borders-off'+str(session))
  assert pixels(out/('borders-off'+str(session)+'.bmp'),border)==0,'Outline remains when disabled'
  press(custom,2834);press(custom,2823)
  if session==0:
   choose(u,send,find,wait,p.pid,custom,2836,profile)
   assert profile.is_file() and 'laneBorders=1' in profile.read_text()
  assert legacy.read_text()=='version=1\nbackground=12345\nlaneBorders=1\n','Legacy automatic settings were overwritten'
  results.append({'session':session,'normalViewPixelIdentical':True,'backgroundAndWaveColorPresent':True,'audioStateUnchanged':True,'savedNameFontLayoutRestored':session==1,'manualProfileLoaded':session==1,'autoRestoreDisabled':True,'legacyFileUntouched':True,'borderToggle':True})
  if session==1:
   press(custom,2824);assert text(u.GetDlgItem(custom,2802))=='' and text(u.GetDlgItem(custom,2803))==''
   press(custom,2825);assert text(u.GetDlgItem(custom,2807))=='' and text(u.GetDlgItem(custom,2810))=='0';assert not send(u.GetDlgItem(custom,2834),0xf0)
   time.sleep(.15);capture(main,'defaults-restored');assert pixels(out/'defaults-restored.bmp',(0x15,0x36,0x5a))==0,'Restore did not apply immediately'
  send(main,0x113,2);assert p.wait(timeout=10)==0
 finally:
  if p.poll()is None:p.terminate();p.wait(timeout=5)
(out/'result.json').write_text(json.dumps({'pass':True,'sessions':results,'audio':'dummy','limits':'Color/font dialogs inspected via controls; physical hardware not tested'},indent=2))
print('PASS recording-only colors/background/font/name/layout, normal-view pixel identity, unchanged audio state, restart, resets')
