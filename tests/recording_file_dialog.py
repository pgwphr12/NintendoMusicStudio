"""Drive only the file dialog belonging to an owned hidden test process."""
import ctypes as C
from ctypes import wintypes as W
def choose(u,send,find,wait,pid,editor,button,path):
 u.PostMessageW.argtypes=[W.HWND,W.UINT,W.WPARAM,W.LPARAM]
 u.PostMessageW(u.GetDlgItem(editor,button),0xf5,0,0)
 dialog=wait(lambda:find(pid,'#32770'))
 edits=[]
 cbtype=C.WINFUNCTYPE(W.BOOL,W.HWND,W.LPARAM)
 @cbtype
 def child(h,_):
  name=C.create_unicode_buffer(128);u.GetClassNameW(h,name,128)
  if name.value=='Edit':edits.append((h,u.GetDlgCtrlID(h)))
  return True
 u.EnumChildWindows.argtypes=[W.HWND,cbtype,W.LPARAM]
 def filename():
  edits.clear();u.EnumChildWindows(dialog,child,0)
  return next((h for h,id in edits if id==1148),None) or (edits[-1][0] if edits else None)
 edit=wait(filename)
 value=C.create_unicode_buffer(str(path));send(edit,0xc,0,C.addressof(value))
 u.PostMessageW(dialog,0x111,1,u.GetDlgItem(dialog,1))
 wait(lambda:not find(pid,'#32770'))
