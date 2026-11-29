"""Package Windows Setup + full corresponding source, without user music or ROMs."""
from pathlib import Path
import hashlib,json,subprocess,sys,zipfile
src=Path(__file__).resolve().parents[1];out=Path(sys.argv[1]).resolve()
version=json.loads((src/'RELEASE.json').read_text(encoding='utf-8'))['version']
setup=out/('NintendoMusicStudio-'+version+'-Windows-x64-Setup.exe')
assert setup.is_file()
subprocess.run([sys.executable,str(src/'tools/windows/check_runtime.py'),str(out/'runtime')],check=True)
dirs={'src','tests','third_party','docs','licenses','samples','.github','tools'}
files={'CMakeLists.txt','.clang-format','.gitignore','LICENSE','README.md','README.en.md','SOURCE.md','THIRD_PARTY_NOTICES.md','VALIDATION.md','RELEASE.json','CHANGELOG.md','LICENSE-REVIEW.md','LICENSE-INVENTORY.json'}
archive=out/('NintendoMusicStudio-'+version+'-Source.zip')
forbidden={'.exe','.dll','.lib','.obj','.pdb','.nes','.gba','.gb','.gbc','.fds','.nsf','.nsfe','.gbs','.gsf','.minigsf','.gsflib','.2sf','.mini2sf','.2sflib','.usf','.miniusf','.usflib','.nds','.mp3','.mid','.midi','.sf2','.dls','.vgm','.vgz','.spc','.bcstm','.bcwav','.brstm'}
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
 for p in sorted(src.rglob('*')):
  rel=p.relative_to(src)
  if not p.is_file() or rel.parts[0] not in dirs|files and not p.name.startswith('RELEASE-NOTES-'):continue
  if any(n in rel.parts for n in ['.git','__pycache__','node_modules','editor']):continue
  if p.suffix.lower()in forbidden:continue
  z.write(p,'NintendoMusicStudio-'+version+'-Source/'+rel.as_posix())
with zipfile.ZipFile(archive) as z:
 assert z.testzip() is None
 assert not any(Path(n).suffix.lower()in forbidden for n in z.namelist())
 for name in ['CMakeLists.txt','src/app/Updates.cpp','tools/windows/Setup.cs','tools/windows/build_setup.py','tools/package_setup.py']:
  assert z.read('NintendoMusicStudio-'+version+'-Source/'+name)==(src/name).read_bytes()
manifest={p.name:{'bytes':p.stat().st_size,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for p in [setup,archive]}
(out/'SHA256.json').write_text(json.dumps(manifest,indent=2),encoding='utf-8')
(out/'SHA256SUMS.txt').write_text(''.join(v['sha256']+'  '+n+'\n'for n,v in manifest.items()),encoding='utf-8')
print(json.dumps(manifest,indent=2))
