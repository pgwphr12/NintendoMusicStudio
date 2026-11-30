"""Build a per-user Setup and maintenance helper; supplied music is never packaged."""
from pathlib import Path
import hashlib,json,shutil,subprocess,sys,zipfile
src=Path(__file__).resolve().parents[2]
build=Path(sys.argv[1]).resolve();out=Path(sys.argv[2]).resolve()
runtime=out/'runtime';runtime.mkdir(parents=True,exist_ok=True);gen=out/'setup-build';gen.mkdir(exist_ok=True)
sha=lambda b:hashlib.sha256(b).hexdigest()
for name in ['NintendoMusicStudio.exe','NMSPlayback.dll']:shutil.copy2(build/'bin/Release'/name,runtime/name)
shutil.copy2(build/'_deps/sdl-build/Release/SDL2.dll',runtime/'SDL2.dll')
crt=Path('C:/Program Files/Microsoft Visual Studio/2022/Community/VC/Redist/MSVC/14.44.35112/x64/Microsoft.VC143.CRT')
# Microsoft's app-local VC143 redistributable runtime, separate from the game decoders.
for name in ['msvcp140.dll','msvcp140_1.dll','msvcp140_2.dll','msvcp140_atomic_wait.dll','msvcp140_codecvt_ids.dll','vcruntime140.dll','vcruntime140_1.dll','vcruntime140_threads.dll','concrt140.dll']:
 shutil.copy2(crt/name,runtime/name)
for name in ['README.md','README.en.md','LICENSE','THIRD_PARTY_NOTICES.md','SOURCE.md','RELEASE.json','CHANGELOG.md','RELEASE-NOTES-1.6.4b.md','LICENSE-REVIEW.md','LICENSE-INVENTORY.json']:
 shutil.copy2(src/name,runtime/name)
shutil.copytree(src/'licenses',runtime/'licenses',dirs_exist_ok=True)
manifest={p.relative_to(runtime).as_posix():sha(p.read_bytes()) for p in sorted(runtime.rglob('*')) if p.is_file() and p.name != "NMSMaintenance.exe"}
csc='C:/Windows/Microsoft.NET/Framework64/v4.0.30319/csc.exe'
common=[csc,'/nologo','/target:winexe','/platform:x64','/optimize+','/codepage:65001','/reference:System.Windows.Forms.dll','/reference:System.Drawing.dll','/reference:System.Web.Extensions.dll','/reference:System.IO.Compression.dll','/reference:System.IO.Compression.FileSystem.dll','/win32icon:'+str(src/'src/app/resources/viewer.ico')]
maintenance=gen/'maintenance-manifest.json';maintenance.write_text(json.dumps(manifest),encoding='utf-8')
subprocess.run(common+['/resource:'+str(maintenance)+',manifest','/out:'+str(runtime/'NMSMaintenance.exe'),str(src/'tools/windows/Setup.cs'),str(src/'tools/windows/FileTypes.cs')],check=True)
manifest['NMSMaintenance.exe']=sha((runtime/'NMSMaintenance.exe').read_bytes())
full=gen/'manifest.json';full.write_text(json.dumps(manifest),encoding='utf-8')
setup=out/'NintendoMusicStudio-1.6.4b-Windows-x64-Setup.exe'
nsis=Path(sys.argv[3]).resolve() if len(sys.argv)>3 else src.parents[1]/'nsis-tools/nsis-3.11/makensis.exe'
subprocess.run([str(nsis),'/V2','/DOUTPUT='+str(setup),'/DRUNTIME='+str(runtime),'/DAPPICON='+str(src/'src/app/resources/viewer.ico'),'/DLICENSEFILE='+str(src/'LICENSE'),str(src/'tools/windows/Installer.nsi')],check=True)
(out/'payload-manifest.json').write_text(json.dumps(manifest,indent=2),encoding='utf-8')
print(json.dumps({'setup':str(setup),'sha256':sha(setup.read_bytes()),'bytes':setup.stat().st_size,'DLLs':sorted(p.name for p in runtime.glob('*.dll'))},indent=2))
