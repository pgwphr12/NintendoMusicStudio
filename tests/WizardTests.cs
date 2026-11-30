// SPDX-License-Identifier: GPL-3.0-or-later
// Controls only its own exact Popen-equivalent child installer; stops before Install.
using System;using System.IO;using System.Text;using System.Drawing;using System.Diagnostics;using System.Threading;using System.Runtime.InteropServices;
class WizardTests{
 delegate bool CB(IntPtr h,IntPtr p);
 [DllImport("user32.dll")]static extern bool EnumWindows(CB c,IntPtr p);
 [DllImport("user32.dll")]static extern bool EnumChildWindows(IntPtr h,CB c,IntPtr p);
 [DllImport("user32.dll")]static extern uint GetWindowThreadProcessId(IntPtr h,out uint p);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)]static extern int GetWindowText(IntPtr h,StringBuilder b,int n);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)]static extern int GetClassName(IntPtr h,StringBuilder b,int n);
 [DllImport("user32.dll")]static extern IntPtr GetDlgItem(IntPtr h,int id);
 [DllImport("user32.dll")]static extern IntPtr SendMessage(IntPtr h,uint m,IntPtr w,IntPtr l);
 [DllImport("user32.dll",EntryPoint="SendMessageW",CharSet=CharSet.Unicode)]static extern IntPtr SendText(IntPtr h,uint m,IntPtr w,StringBuilder b);
 [DllImport("user32.dll")]static extern bool PostMessage(IntPtr h,uint m,IntPtr w,IntPtr l);
 [DllImport("user32.dll")]static extern bool MoveWindow(IntPtr h,int x,int y,int w,int ht,bool redraw);
 [DllImport("user32.dll")]static extern bool PrintWindow(IntPtr h,IntPtr dc,uint flags);
 [DllImport("user32.dll")]static extern bool GetWindowRect(IntPtr h,out Rect r);
 [StructLayout(LayoutKind.Sequential)]struct Rect{public int l,t,r,b;}
 static string Text(IntPtr h){var b=new StringBuilder(4096);SendText(h,0xd,(IntPtr)b.Capacity,b);return b.ToString();}
 static IntPtr Find(int pid,string title=null){IntPtr result=IntPtr.Zero;EnumWindows((h,p)=>{uint owner;GetWindowThreadProcessId(h,out owner);var c=new StringBuilder(64);GetClassName(h,c,64);if(owner==pid&&c.ToString()=="#32770"&&(title==null||Text(h).Contains(title))){result=h;return false;}return true;},IntPtr.Zero);return result;}
 static void Shot(IntPtr h,string file){Rect r;GetWindowRect(h,out r);using(var b=new Bitmap(r.r-r.l,r.b-r.t))using(var g=Graphics.FromImage(b)){IntPtr dc=g.GetHdc();try{if(!PrintWindow(h,dc,0))throw new Exception("PrintWindow");}finally{g.ReleaseHdc(dc);}b.Save(file);}}
 static int Main(string[] args){Process child=null;try{string exe=Path.GetFullPath(args[0]),root=Path.GetFullPath(args[1]);Directory.CreateDirectory(root);string target=Path.Combine(root,"선택한 설치 위치");child=Process.Start(new ProcessStartInfo(exe,"--install-dir \""+target+"\""){UseShellExecute=false,WindowStyle=ProcessWindowStyle.Hidden});IntPtr main=IntPtr.Zero;
  for(int i=0;i<100&&main==IntPtr.Zero&&!child.HasExited;i++){Thread.Sleep(50);main=Find(child.Id,"Nintendo Music Studio");}if(main==IntPtr.Zero)throw new Exception("Wizard missing");Rect rect;GetWindowRect(main,out rect);MoveWindow(main,-22000,-22000,rect.r-rect.l,rect.b-rect.t,true);Thread.Sleep(150);Shot(main,Path.Combine(root,"welcome.png"));
  SendMessage(GetDlgItem(main,1),0xf5,IntPtr.Zero,IntPtr.Zero);Thread.Sleep(200);Shot(main,Path.Combine(root,"license.png"));SendMessage(GetDlgItem(main,1),0xf5,IntPtr.Zero,IntPtr.Zero);Thread.Sleep(200);
  Shot(main,Path.Combine(root,"directory.png"));bool found=false;EnumChildWindows(main,(h,p)=>{if(Text(h)==target)found=true;return true;},IntPtr.Zero);if(!found)throw new Exception("Directory page did not preserve updater install-dir argument");Shot(main,Path.Combine(root,"directory.png"));
  PostMessage(main,0x111,(IntPtr)1,GetDlgItem(main,1));Thread.Sleep(250);int types=0;EnumChildWindows(main,(h,z)=>{string t=Text(h);if(t.StartsWith(".")&&t.Length<12)types++;return true;},IntPtr.Zero);if(types!=25)throw new Exception("Production registration page must show 25 types");Shot(main,Path.Combine(root,"registration.png"));
  PostMessage(main,0x10,IntPtr.Zero,IntPtr.Zero);Thread.Sleep(150);EnumWindows((h,p)=>{uint id;GetWindowThreadProcessId(h,out id);if(id==child.Id&&h!=main){var yes=GetDlgItem(h,6);if(yes!=IntPtr.Zero)PostMessage(yes,0xf5,IntPtr.Zero,IntPtr.Zero);}return true;},IntPtr.Zero);
  if(!child.WaitForExit(5000))throw new Exception("Owned cancellation did not close");if(Directory.Exists(target))throw new Exception("Navigation/cancel must not install");
  File.WriteAllText(Path.Combine(root,"validation.json"),"{\"pass\":true,\"welcome_license_directory_pages\":true,\"updater_install_directory_argument\":true,\"registration_selection_page_25_types\":true,\"cancel_before_install\":true,\"user_installation_operated\":false}");Console.WriteLine("NSIS wizard welcome/license/directory/cancel PASS");return 0;
 }catch(Exception e){Console.Error.WriteLine(e);return 1;}finally{if(child!=null&&!child.HasExited){child.Kill();child.WaitForExit();}}}
}
