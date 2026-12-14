"""Optional Apple Silicon fallback libraries for the isolated East Island actor.

Build into agent/runtime. The Python wheel is never changed. Only necessary
when the driver cannot allocate MTLSharedEvent, and never run at game startup.
"""
import hashlib,os,sys,subprocess,shutil,sysconfig
from pathlib import Path
from importlib.metadata import version
from metal_compat import prepare
ROOT=Path(__file__).resolve().parent
WORK=ROOT.parent/'tmp/local-actor-build'
SITE=Path(sysconfig.get_path('purelib'))/'mlx'
ARCHIVES={
    'mlx':('https://codeload.github.com/ml-explore/mlx/tar.gz/refs/tags/v0.32.5',
           'b318f8763a31c9eb66b38e378ae2655e6c9874a51d1ef03aa7c4de4ab977c5af'),
    'fmt':('https://codeload.github.com/fmtlib/fmt/tar.gz/refs/tags/12.1.0',
           'ea7de4299689e12b6dddd392f9896f08fb0777ac7168897a244a6d6085043fea'),
    'json':('https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz',
            'd6c65aca6b1ed68e7a182f4757257b107ae403032760ed6ef121c9d55e81757d')}
def run(*cmd):subprocess.run(cmd,check=True)
def download(name):
    url,expected=ARCHIVES[name]
    path=WORK/(name+'.tar')
    if not path.is_file():
        run('/usr/bin/curl','-q','-fsSL','--proto','=https','--proto-redir','=https','--retry','3',
            url,'-o',str(path)+'.part')
        Path(str(path)+'.part').replace(path)
    with path.open('rb') as f:
        if hashlib.file_digest(f,'sha256').hexdigest()!=expected:raise ValueError('校验失败 '+name)
    dest=WORK/name
    dest.mkdir(exist_ok=True)
    run('/usr/bin/tar','-xf',path,'-C',dest,'--strip-components=1')
    return dest
def build(kind,source,cmake):
    gpu=kind=='compat'
    dest=WORK/('out-'+kind)
    if gpu:prepare(source)
    run(cmake,'-G','Ninja','-S',source,'-B',dest,'-DCMAKE_BUILD_TYPE=Release',
        '-DFETCHCONTENT_SOURCE_DIR_JSON='+str(WORK/'json'),'-DFETCHCONTENT_SOURCE_DIR_FMT='+str(WORK/'fmt'),
        '-DMLX_BUILD_METAL='+('ON' if gpu else 'OFF'),'-DMLX_BUILD_CPU=ON','-DMLX_BUILD_TESTS=OFF',
        '-DMLX_BUILD_PYTHON_BINDINGS=OFF','-DMLX_BUILD_EXAMPLES=OFF','-DMLX_BUILD_GGUF=OFF',
        '-DMLX_USE_CCACHE=OFF','-DBUILD_SHARED_LIBS=ON','-DMLX_EXPORT_ALL_SYMBOLS=ON',
        '-DCMAKE_OSX_ARCHITECTURES=arm64','-DMLX_METAL_PATH=./',
        '-DFETCHCONTENT_SOURCE_DIR_METAL_CPP='+str(SITE/'include/metal_cpp'))
    run(cmake,'--build',dest,'--target','mlx','--parallel',str(max(1,min(int(os.environ.get('RAIN_JOBS','2')),4))))
    folder=ROOT/'runtime'/kind
    lib=folder/'mlx/lib'
    lib.mkdir(exist_ok=True,parents=True)
    shutil.copy2(next(SITE.glob('core*.so')),folder/'mlx')
    shutil.copy2(dest/'libmlx.dylib',lib)
    if gpu:shutil.copy2(SITE/'lib/mlx.metallib',lib)
    for name in ('mlx','json','fmt'):
        for license in (WORK/name).glob('LICENSE*'):
            if license.is_file():shutil.copy2(license,folder/(name+'-'+license.name))
    check='import sys; sys.path.insert(0,sys.argv[1]); import mlx.core as mx; assert mx.ones(6).sum().item()==6; print(mx.default_device(),mx.__version__)'
    run(sys.executable,'-I','-c',check,folder)
if __name__=='__main__':
    if version('mlx')!='0.32.5' or sys.platform!='darwin' or sys.prefix==sys.base_prefix:
        raise SystemExit('请用工程内的 Python 3.11 环境和 MLX 0.32.5 运行。')
    WORK.mkdir(parents=True,exist_ok=True)
    helpers=WORK/'tools'
    cmake=helpers/'cmake/data/bin/cmake'
    if not cmake.is_file() or not (helpers/'bin/ninja').is_file():
        run(sys.executable,'-m','pip','install','--target',helpers,'cmake==3.31.10','ninja')
    os.environ.update(PATH=str(helpers/'bin')+':'+os.environ['PATH'],MACOSX_DEPLOYMENT_TARGET='14.0')
    download('json');download('fmt')
    build('cpu',download('mlx'),cmake)
    build('compat',download('mlx'),cmake)
