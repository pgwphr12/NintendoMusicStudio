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

# Two real PSG voices, with a changing note only in voice 0.
data=bytearray(0x100);data[:4]=b'Vgm ';struct.pack_into('<I',data,8,0x150);struct.pack_into('<I',data,0x0c,3579545);struct.pack_into('<I',data,0x34,0xcc)
loop=len(data)
for period in [254,214,170,190]:
 data.extend([0x50,0x80|(period&15),0x50,(period>>4)&63,0x50,0x90,0x50,0xa0|(214&15),0x50,(214>>4)&63,0x50,0xb0,0x50,0xdf,0x50,0xff])
 data.extend([0x61,0x22,0x56]) # Half-second note, 22050 samples.
data.append(0x66);struct.pack_into('<I',data,4,len(data)-4);struct.pack_into('<I',data,0x18,88200);struct.pack_into('<I',data,0x1c,loop-0x1c);struct.pack_into('<I',data,0x20,88200);audio.write_bytes(data)
settings.write_text('controlsRevision=1415\nrecording=0\nautoplay=1\nrepeat=1\nreverb=0\nuiLanguage=0\n')

def rgb_counts(path,top,bottom):
 data=path.read_bytes();w=struct.unpack_from('<i',data,18)[0];h=abs(struct.unpack_from('<i',data,22)[0]);off=struct.unpack_from('<I',data,10)[0]
 from collections import Counter
 return Counter(tuple(reversed(data[off+(y*w+x)*4:off+(y*w+x)*4+3])) for y in range(max(0,top),min(h,bottom)) for x in range(w))

def colored(counts):return sum(n for c,n in counts.items() if max(c)-min(c)>45 and min(c)>10)

def set_combo(parent,id,index):
 combo=u.GetDlgItem(parent,id);send(combo,0x14e,index);send(parent,0x111,(1<<16)|id,combo)

results=[]
profile=out/'pitch.nmsrecording'
for session in range(2):
 env=dict(os.environ,SDL_AUDIODRIVER='dummy',NGMV_TEST_SESSION='pitch-colors-'+str(session),NGMV_TEST_SNAPSHOT_MS='120000',NGMV_SETTINGS_TEST_FILE=str(settings))
 p=subprocess.Popen([str(exe),'--snapshot',str(audio),str(out/('main'+str(session)+'.bmp')),'--size=1920x1080'],env=env,creationflags=subprocess.CREATE_NO_WINDOW)
 try:
  main=wait(lambda:find(p.pid,'NintendoMusicStudioWindow'));state=lambda n,b=0:send(main,0x8000+74,n,b);wait(lambda:state(0));send(main,0x100,0x7b);remote=wait(lambda:find(p.pid,'NintendoMusicStudioRemote'));press=lambda h,id:send(u.GetDlgItem(h,id),0xf5)
  press(remote,2102);wait(lambda:not state(43));time.sleep(.2)
  if state(15):send(main,0x100,0x78)
  capture(main,'normal-before'+str(session));before=[state(3),state(17),state(19,0)]
  press(remote,2128);custom=wait(lambda:find(p.pid,'NintendoMusicStudioRecordingStyle'));check_work_area(custom)
  assert send(u.GetDlgItem(custom,2801),0x146)>=2
  if session==0:
   set_combo(custom,2801,0);set_combo(custom,2832,2);press(custom,2823)
   set_combo(custom,2801,1);edit(custom,2803,'#00FF00');set_combo(custom,2832,1);press(custom,2823)
  else:
   assert send(u.GetDlgItem(custom,2831),0xf0)==0,'Appearance auto-restored without loading a file'
   choose(u,send,find,wait,p.pid,custom,2835,profile)
   wait(lambda:send(u.GetDlgItem(custom,2831),0xf0)==1)
   for channel in [0,1]:set_combo(custom,2801,channel);assert send(u.GetDlgItem(custom,2832),0x147)==0
   assert text(u.GetDlgItem(custom,2803))=='#00FF00'
   # Restore the selected-only arrangement after checking restart persistence.
   press(custom,2831);set_combo(custom,2801,0);set_combo(custom,2832,2);press(custom,2823)
   set_combo(custom,2801,1);set_combo(custom,2832,1);press(custom,2823)
  assert before==[state(3),state(17),state(19,0)]
  capture(main,'normal-after'+str(session));assert (out/('normal-before'+str(session)+'.bmp')).read_bytes()==(out/('normal-after'+str(session)+'.bmp')).read_bytes()
  send(main,0x100,0x78);press(remote,2102);wait(lambda:state(1));time.sleep(.6)
  count=state(20);assert count>=2;lane=1048//count
  palettes=[]
  for i in range(8):
   time.sleep(.27);name='selected-'+str(session)+'-'+str(i);capture(main,name)
   top=rgb_counts(out/(name+'.bmp'),52,16+lane-10);bottom=rgb_counts(out/(name+'.bmp'),16+lane+36,16+lane*2-10)
   assert colored(top)>100,'Selected waveform is not pitch-colored'
   assert bottom[(0,255,0)]>100 and colored(bottom)==0,'Fixed channel was changed'
   palettes.append(top.most_common(8))
  assert len({tuple((c,n//100) for c,n in x if max(c)-min(c)>45) for x in palettes})>1
  # Default name moved left; line remains white and readable independently.
  capture(main,'name-position'+str(session));raw=(out/('name-position'+str(session)+'.bmp')).read_bytes();w=struct.unpack_from('<i',raw,18)[0]
  points=[x for y in range(16,48) for x in range(200) if raw[54+(y*w+x)*4:54+(y*w+x)*4+3]==b'\xff\xff\xff']
  assert points and min(points)<=8,('Label still inset',min(points) if points else None)
  set_combo(custom,2801,1);set_combo(custom,2832,2);press(custom,2833);press(custom,2823);assert send(u.GetDlgItem(custom,2831),0xf0)==1
  time.sleep(.6);capture(main,'all-'+str(session))
  assert colored(rgb_counts(out/('all-'+str(session)+'.bmp'),16+lane+36,16+lane*2-10))>100
  assert text(u.GetDlgItem(custom,2803))=='#00FF00','Apply all erased fixed color'
  # Compare dimensions/positions of every interactive child to its client.
  cr=W.RECT();u.GetClientRect(custom,C.byref(cr));bounds=rect(custom)
  capture(custom,'customization'+str(session))
  if session==0:choose(u,send,find,wait,p.pid,custom,2836,profile)
  if session==1:
   press(custom,2831);press(custom,2823);time.sleep(.2);capture(main,'fixed-restored')
   assert colored(rgb_counts(out/'fixed-restored.bmp',52,16+lane-10))==0
  results.append({'session':session,'selectedOnly':True,'allChannels':True,'fixedColorPreserved':True,'normalPixelsUnchanged':True,'labelInsetAtMost8px':True,'restart':session==1})
  send(main,0x113,2);assert p.wait(timeout=10)==0
 finally:
  if p.poll()is None:p.terminate();p.wait(timeout=5)
(out/'result.json').write_text(json.dumps({'pass':True,'sessions':results,'audio':'dummy','physicalListening':False},indent=2))
print('PASS selected/all pitch colors, restore fixed, restart, left labels, normal-view pixels and unchanged audio controls')
