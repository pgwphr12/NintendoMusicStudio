// SPDX-License-Identifier: GPL-3.0-or-later
// Mirrors WindowsIntegration.cpp. Registers candidates, never UserChoice/defaults.
using System;using System.IO;using System.Linq;using System.Collections.Generic;using Microsoft.Win32;using System.Runtime.InteropServices;
internal static class FileTypes {
 public static string TestPrefix;
 public static int TestFailAfterWrites;
 public static readonly string[] Extensions="nsf nsfe spc gbs gsf minigsf 2sf mini2sf usf miniusf bcstm bcwav brstm bns adx vgm vgz mp3 wav ogg flac mid midi gba nes".Split(' ');
 public sealed class Value {public string Key,Name,Text;public Value(string k,string n,string t){Key=(TestPrefix??"")+k;Name=n;Text=t;}}
 public static List<Value> Plan(string root){return PlanSelected(root,Extensions);}
 public static List<Value> PlanSelected(string root,string[] selected){
  string exe=Path.Combine(Path.GetFullPath(root),"NintendoMusicStudio.exe"),q=Product.Quote(exe),cmd=q+" --play \"%1\"";
  string caps=@"Software\NintendoMusicStudio\Capabilities",apps=@"Software\Classes\Applications\NintendoMusicStudio.exe";
  var v=new List<Value>{new Value(caps,"ApplicationName",Product.Name),new Value(caps,"ApplicationDescription","NES, SNES, Game Boy, GBA, DS, Nintendo 64, 3DS, SMS and Mega Drive game music, MIDI and ordinary audio"),new Value(caps,"ApplicationIcon",q+",0"),new Value(@"Software\RegisteredApplications","NintendoMusicStudio",caps),new Value(apps,"FriendlyAppName",Product.Name),new Value(apps+@"\DefaultIcon","",q+",0"),new Value(apps+@"\shell\open\command","",cmd),new Value(@"Software\Microsoft\Windows\CurrentVersion\App Paths\NintendoMusicStudio.exe","",exe)};
  foreach(string ext in selected){string e="."+ext,id="NintendoMusicStudio"+e,key=@"Software\Classes\"+id;
   v.Add(new Value(key,"","Nintendo Game Music ("+e+")"));v.Add(new Value(key+@"\DefaultIcon","",q+",0"));v.Add(new Value(key+@"\shell\open\command","",cmd));v.Add(new Value(caps+@"\FileAssociations",e,id));v.Add(new Value(@"Software\Classes\"+e+@"\OpenWithProgids",id,""));v.Add(new Value(apps+@"\SupportedTypes",e,""));
  }return v;
 }
 [DllImport("shell32.dll")]static extern void SHChangeNotify(uint e,uint f,IntPtr a,IntPtr b);
 static void Notify(){if(TestPrefix==null)SHChangeNotify(0x08000000,0,IntPtr.Zero,IntPtr.Zero);}
 static void Prune(IEnumerable<string> paths){foreach(string p in paths.Distinct().OrderByDescending(x=>x.Length)){using(var k=Registry.CurrentUser.OpenSubKey(p)){if(k==null||k.ValueCount!=0||k.SubKeyCount!=0)continue;}Registry.CurrentUser.DeleteSubKey(p,false);}}
 public sealed class Transaction {
  sealed class Old {public Value V;public bool Exists;public object Data;public RegistryValueKind Kind;}
  readonly List<Old> old=new List<Old>();readonly List<string> created=new List<string>();
  public void Apply(string root){ApplyValues(Plan(root));}
  public void ApplySelected(string root,string csv){var selected=(csv??"").Split(new[]{','},StringSplitOptions.RemoveEmptyEntries).Distinct(StringComparer.OrdinalIgnoreCase).ToArray();if(selected.Any(x=>!Extensions.Contains(x,StringComparer.Ordinal)))throw new IOException("Unsupported file registration option.");if(selected.Length>0)ApplyValues(PlanSelected(root,selected));}
  void ApplyValues(List<Value> values){int writes=0;foreach(var v in values){
   string path=v.Key;while(path.Contains("\\")){using(var k=Registry.CurrentUser.OpenSubKey(path)){if(k!=null)break;}created.Add(path);path=path.Substring(0,path.LastIndexOf('\\'));}
   using(var k=Registry.CurrentUser.CreateSubKey(v.Key)){bool exists=k.GetValueNames().Contains(v.Name,StringComparer.OrdinalIgnoreCase);old.Add(new Old{V=v,Exists=exists,Data=exists?k.GetValue(v.Name,null,RegistryValueOptions.DoNotExpandEnvironmentNames):null,Kind=exists?k.GetValueKind(v.Name):RegistryValueKind.String});k.SetValue(v.Name,v.Text,RegistryValueKind.String);}
   if(TestFailAfterWrites>0&&++writes==TestFailAfterWrites)throw new IOException("Injected registration failure.");
  }Notify();}
  public void Rollback(){foreach(var o in old.AsEnumerable().Reverse())using(var k=Registry.CurrentUser.CreateSubKey(o.V.Key)){if(o.Exists)k.SetValue(o.V.Name,o.Data,o.Kind);else k.DeleteValue(o.V.Name,false);}Prune(created);Notify();}
 }
 public static void Remove(string root){var plan=Plan(root);var command=plan.First(x=>x.Key.EndsWith(@"Applications\NintendoMusicStudio.exe\shell\open\command",StringComparison.OrdinalIgnoreCase));using(var k=Registry.CurrentUser.OpenSubKey(command.Key)){if(k==null||!String.Equals(k.GetValue("")as string,command.Text,StringComparison.OrdinalIgnoreCase))return;}
  foreach(var v in plan)using(var k=Registry.CurrentUser.OpenSubKey(v.Key,true)){if(k!=null&&String.Equals(k.GetValue(v.Name)as string,v.Text,StringComparison.Ordinal))k.DeleteValue(v.Name,false);}
  var paths=new List<string>();foreach(var v in plan){string p=v.Key;while(p.Contains("\\")){paths.Add(p);p=p.Substring(0,p.LastIndexOf('\\'));}}Prune(paths);Notify();
 }
}
