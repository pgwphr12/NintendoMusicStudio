"""Read PE import tables. Reject missing app-local DLLs; never execute input binaries."""
from pathlib import Path
import struct,json,sys
root=Path(sys.argv[1]).resolve()
def imports(path):
 b=path.read_bytes();u16=lambda n:struct.unpack_from('<H',b,n)[0];u32=lambda n:struct.unpack_from('<I',b,n)[0]
 pe=u32(60);assert b[pe:pe+4]==b'PE\0\0';o=pe+24;assert u16(o)==0x20b
 sections=[]
 for n in range(u16(pe+6)):
  p=o+u16(pe+20)+n*40;sections.append((u32(p+12),max(u32(p+8),u32(p+16)),u32(p+20)))
 def off(rva):
  for start,size,raw in sections:
   if start<=rva<start+size:return raw+rva-start
  raise ValueError('PE RVA')
 rva=u32(o+120)
 if not rva:return []
 at=off(rva);names=[]
 while any(b[at:at+20]):
  p=off(u32(at+12));names.append(b[p:b.index(0,p)].decode('ascii'));at+=20
 return names
system=set('kernel32 user32 gdi32 shell32 shlwapi advapi32 ole32 oleaut32 comdlg32 comctl32 winmm dxgi dwmapi uxtheme version imm32 setupapi cfgmgr32 avrt dsound msacm32 powrprof ws2_32 bcrypt ntdll ucrtbase winspool msvcrt mscoree hid'.split())
local={p.name.lower() for p in root.glob('*.dll')}
result={}
for name in ['NintendoMusicStudio.exe','NMSPlayback.dll','SDL2.dll']:
 values=imports(root/name);result[name]=values
 for dll in values:assert dll.lower() in local or dll.lower().removesuffix('.dll') in system or dll.lower().startswith(('api-ms-win-','ext-ms-win-')),(name,dll)
assert 'nmsplayback.dll' in [n.lower()for n in result['NintendoMusicStudio.exe']]
assert 'sdl2.dll' in [n.lower()for n in result['NMSPlayback.dll']]
assert not any(n.lower().startswith(('gme','sdl'))for n in result['NintendoMusicStudio.exe'])
print(json.dumps({'pass':True,'imports':result,'dlls_adjacent':sorted(local)},indent=2))
