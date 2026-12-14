"""Install the optional local actor, or verify files without any network I/O.

Run using Python 3.11. A content-addressed manifest pins the model snapshots.
The game never invokes this script automatically.
"""
import argparse,hashlib,json,shutil,subprocess,sys
from pathlib import Path
from urllib.parse import urlparse
HERE=Path(__file__).resolve().parent

def digest(path):
    with path.open('rb') as src:
        return hashlib.file_digest(src,'sha256').hexdigest()
def valid(path,item):
    return path.is_file() and path.stat().st_size==item['bytes'] and digest(path)==item['sha256']
def checked_files(root):
    for item in json.loads((HERE/'model_files.json').read_text()):
        url=urlparse(item['source'])
        path=root/item['path']
        if (url.scheme!='https' or url.netloc not in ('huggingface.co','github.com')
            or not item['path'].startswith(('weights/','voices/'))
            or not path.resolve().is_relative_to(root) or path.is_symlink()
            or len(item['sha256'])!=64 or item['bytes']<=0):
            raise ValueError('模型文件清单不合法')
        yield path,item
def obtain(path,item):
    path.parent.mkdir(parents=True,exist_ok=True)
    target=path.with_suffix(path.suffix+'.partial')
    if target.is_symlink():raise RuntimeError('请移走下载目录内的符号链接 '+target.name)
    if target.exists() and target.stat().st_size>=item['bytes'] and not valid(target,item):
        raise RuntimeError('临时文件校验失败，请移走后重试 '+str(target))
    if not target.exists() or target.stat().st_size<item['bytes']:
        cmd=['/usr/bin/curl','--disable','--fail','--location','--retry','3',
             '--connect-timeout','20','--continue-at','-','--progress-bar',
             '--proto','=https','--proto-redir','=https','--output',str(target),item['source']]
        subprocess.run(cmd,check=True)
    if not valid(target,item):
        raise RuntimeError('校验失败，未替换本机文件 '+str(target))
    if path.exists():
        # An older local variant might be intentional. Preserve it.
        backup=path.with_name(path.name+'.previous-'+digest(path)[:12])
        if backup.exists():raise FileExistsError(backup)
        path.rename(backup)
    target.rename(path)
def main():
    parser=argparse.ArgumentParser(description='配置巨人馆可选的本地模型')
    parser.add_argument('--check',action='store_true',help='只在本地校验，不下载')
    args=parser.parse_args()
    files=list(checked_files(HERE))
    missing=[(path,item) for path,item in files if not valid(path,item)]
    print('已核对 %d / %d 个文件。'%(len(files)-len(missing),len(files)),flush=True)
    if missing and args.check:
        for path,item in missing:print('缺失或版本不符',item['path'])
        return 1
    need=sum(item['bytes'] for _,item in missing)
    if missing and shutil.disk_usage(HERE).free<need:
        raise RuntimeError('磁盘剩余空间不足，还需要约 %.2f GB'%(need/1e9))
    for i,(path,item) in enumerate(missing):
        print('(%d/%d) %s'%(i+1,len(missing),item['path']),flush=True)
        obtain(path,item)
    print('本地模型校验完成。进入游戏后按 Esc，选「本地 AI 对话」。')
    return 0
if __name__=='__main__':
    sys.exit(main())
