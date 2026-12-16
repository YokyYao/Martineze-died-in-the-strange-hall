"""Stage an offline Apple Silicon actor alongside a local build of RainMuseum.

Run using the project's Python 3.11 venv. Only immutable runtime dependencies are
copied. No downloads, user site packages, API credentials, caches or game saves.
"""
import os,sys,shutil,subprocess,sysconfig
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
LIB=Path(sys.base_prefix)/'lib'
PY=ROOT/'agent'
PROJECT=ROOT/'Unreal/RainMuseum'
DEPS=('articulation booth deposition dialogue dm island local_reader register '
      'speech tower actor_worker').split()
FILES=['agent/'+x+'.py' for x in DEPS]+['agent/east_cast.json','agent/east_subtitles.json',
      'reel/players.py','Unreal/RainMuseum/SourceArt/Voices/dialogue.json']
MODEL='Qwen3-TTS-12Hz-1.7B-CustomVoice-8bit'

def duplicate(src,dst):
    src=Path(src).resolve(strict=True)
    dst=Path(dst)
    dst.parent.mkdir(parents=True,exist_ok=True)
    if src.stat().st_size>(1<<20) and not dst.exists():
        if subprocess.run(['/bin/cp','-c',src,dst],stderr=subprocess.DEVNULL).returncode==0:return
    shutil.copy2(src,dst)

def ignore(directory,names):
    return {n for n in names if n in ('__pycache__','venv','test','tests','ensurepip','site-packages',
            'idlelib','turtledemo','tkinter','pip','pip-standalone-pip','distutils-precedence.pth','__pypackages__')
            or (n.startswith(('.','pip-','_tkinter.')) and n!='.dylibs') or n.endswith(('.pyc','.pyo','.a','.h','.cc','.pth','.log'))}
def tree(src,dest):
    shutil.copytree(src,dest,copy_function=duplicate,ignore=ignore)

def portable_terminal_libs(here):
    """Conda's ncurses may re-export libtinfo via an absolute build path."""
    for suffix in ('', 'w'):
        lib=here/f'libncurses{suffix}.6.dylib'
        if not lib.is_file():continue
        name=f'libtinfo{suffix}.6.dylib'
        linked=subprocess.check_output(['/usr/bin/otool','-L',lib],text=True)
        for line in linked.splitlines()[1:]:
            dependency=line.strip().split(' (compatibility version')[0]
            if dependency!=str(LIB/name):continue
            duplicate(LIB/name,here/name)
            target='@loader_path/'+name
            subprocess.run(['/usr/bin/install_name_tool','-change',dependency,target,lib],check=True)
            updated=subprocess.check_output(['/usr/bin/otool','-L',lib],text=True)
            if dependency in updated or target not in updated:raise RuntimeError(f'Failed to relocate {lib}')
            for file in (here/name,lib):
                subprocess.run(['/usr/bin/codesign','-f','-s','-','--timestamp=none',file],check=True)
                subprocess.run(['/usr/bin/codesign','--verify','--strict',file],check=True)
            notice=next((LIB.parents[2]/'pkgs').glob('ncurses-*/info/licenses/COPYING'),None)
            if notice and not (here/'ncurses-COPYING.txt').exists():
                duplicate(notice,here/'ncurses-COPYING.txt')

def libs(here):
    dynamic=here/'python3.11/lib-dynload'
    current=list(dynamic.glob('*.so'))
    while current:
        out=subprocess.check_output(['/usr/bin/otool','-L',*current],text=True)
        current=[]
        for line in out.splitlines():
            if not line.startswith('\t@rpath/'):continue
            name=line.split()[0].split('/')[-1]
            if (here/name).exists():continue
            duplicate(LIB/name,here/name)
            current.append(here/name)
    portable_terminal_libs(here)
def stage(dest):
    if sys.version_info[:2]!=(3,11) or sys.prefix==sys.base_prefix:
        raise RuntimeError('use agent/.venv/bin/python (3.11)')
    dest.mkdir(parents=True,exist_ok=False)
    exe=dest/'bin/python3.11'
    duplicate(Path(sys.executable),exe)
    std=dest/'lib/python3.11'
    tree(Path(sysconfig.get_path('stdlib')),std)
    libs(dest/'lib')
    tree(Path(sysconfig.get_path('purelib')),std/'site-packages')
    for f in FILES:duplicate(ROOT/f,dest/f)
    for kind in ('cpu','compat'):
        if (PY/'runtime'/kind/'mlx/lib/libmlx.dylib').is_file():
            tree(PY/'runtime'/kind,dest/'agent/runtime'/kind)
    for d in ['weights','voices/'+MODEL]:tree(PY/d,dest/'agent'/d)
    if (PY/'voices/archive').is_dir():
        # Only pre-recorded game speech, never model credentials or user text.
        for clip in (PY/'voices/archive').glob('*.wav'):
            if len(clip.stem)==24 and all(c in '0123456789abcdef' for c in clip.stem):
                duplicate(clip,dest/'agent/voices/archive'/clip.name)
    for name in ['kokoro-v1.0.onnx','voices-v1.0.bin']:duplicate(PY/'voices'/name,dest/'agent/voices'/name)
    ent=PROJECT/'Build/Mac/Resources/RainActor.entitlements'
    subprocess.run(['/usr/bin/codesign','-f','-s','-','--timestamp=none','--entitlements',ent,exe],check=True)
    subprocess.run(['/usr/bin/codesign','--verify','--strict',exe],check=True)
    assert not any(p.is_symlink() for p in dest.rglob('*'))
    print('Embedded offline actor for Apple Silicon',flush=True)
if __name__=='__main__':
    stage(Path(sys.argv[1]).resolve())
