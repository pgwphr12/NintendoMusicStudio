"""Differential test against the retained, unmodified Corrscope renderer functions.
Install Matplotlib only in the test environment; it is not a runtime dependency.
Usage: python compare_pitch_colors.py PITCH_COLOR_TESTS.EXE OUTPUT_DIRECTORY
"""
from pathlib import Path
import ast, math, json, subprocess, sys
from typing import List, Optional
import matplotlib
import matplotlib.colors

src=Path(__file__).resolve().parents[1]
out=Path(sys.argv[2]).resolve();out.mkdir(parents=True,exist_ok=True)
reference=src/'third_party/corrscope/reference'
tree=ast.parse((reference/'renderer.py').read_text(encoding='utf-8'))
functions=[x for x in tree.body if isinstance(x,ast.FunctionDef) and x.name in ['gen_circular_cmap','freq_to_color']]
assert len(functions)==2
scope=dict(List=List,Optional=Optional,matplotlib=matplotlib,math=math)
exec(compile(ast.Module(body=functions,type_ignores=[]),'retained-upstream-renderer','exec'),scope)
palette_tree=ast.parse((reference/'generate/__init__.py').read_text(encoding='utf-8'))
palettes=[ast.literal_eval(x.value) for x in ast.walk(palette_tree) if isinstance(x,ast.Assign) and isinstance(x.value,ast.List) and any(isinstance(t,ast.Name) and t.id=='spectral_colors' for t in x.targets)]
assert len(palettes)==1 and len(palettes[0])==12
cmap=scope['gen_circular_cmap'](palettes[0])
keys=[60+(i+.3)*12/256 for i in range(256)]+[n+d for n in range(12,121) for d in [0,.1234,.5,.9876]]
frequencies=[440*2**((k-69)/12) for k in keys]+[0]
path=out/'frequencies.txt';path.write_text(''.join(format(f,'.17g')+'\n' for f in frequencies))
expected=[]
for f in frequencies:
 color=matplotlib.colors.to_rgba(scope['freq_to_color'](cmap,f,'#ffffff'))
 expected.append(tuple(math.floor(c*255+.5) for c in color[:3]))
result=subprocess.run([sys.argv[1],str(path)],check=True,capture_output=True,text=True)
actual=[tuple(map(int,s.split(','))) for s in result.stdout.splitlines()]
assert actual==expected,[(i,a,b) for i,(a,b) in enumerate(zip(actual,expected)) if a!=b][:10]
report={'pass':True,'cases':len(expected),'LUTBins':256,'sourceCommit':'6838a0d30057543b928565df29c57ea50eba9359','reference':'Original gen_circular_cmap/freq_to_color and spectral_colors, executed with Matplotlib','nativeRGBMaxError':0,'matplotlibVersion':matplotlib.__version__,'physicalVideoPixelIdentityClaimed':False}
(out/'result.json').write_text(json.dumps(report,indent=2))
print(json.dumps(report))
