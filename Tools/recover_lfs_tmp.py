import hashlib
import os
from pathlib import Path
import shutil
import subprocess

source = Path(r'C:\Users\20ori\Desktop\IsekaiClass\.git\lfs\tmp_before_k_20261205')
target = Path(r'K:\CLASS\GitLfsTemp_Recovery_20261205')
if Path(os.path.realpath(source)) != source or not source.is_dir() or target.exists():
    raise RuntimeError('Unexpected source or existing target')

def inventory(root):
    entries = {}
    for base, dirs, files in os.walk(root, followlinks=False):
        for name in dirs + files:
            p = Path(base, name)
            if os.lstat(p).st_file_attributes & 1024:
                raise RuntimeError(f'Unexpected reparse point: {p}')
        for name in files:
            p = Path(base, name)
            s = p.stat()
            entries[p.relative_to(root)] = (s.st_size, s.st_mtime_ns)
    return entries

files = inventory(source)
size = sum(x[0] for x in files.values())
if shutil.disk_usage(target.parent).free < size + 2 * 1024**3:
    raise RuntimeError('Insufficient free space on K drive')
print('COPY', len(files), 'files', round(size/1024**3, 2), 'GiB', flush=True)
target.mkdir(parents=True)
result = subprocess.run(['robocopy', str(source), str(target), '/E', '/COPY:DAT', '/DCOPY:DAT', '/XJ', '/R:2', '/W:2', '/MT:8', '/NP', '/NFL', '/NDL', '/NJH', '/NJS'])
if result.returncode >= 8:
    raise RuntimeError(f'Copy failed: {result.returncode}; original retained')
copied = inventory(target)
if copied.keys() != files.keys():
    raise RuntimeError('Copy file list differs; original retained')
print('VERIFY', len(files), 'files', flush=True)
for number, (relative, (size, modified)) in enumerate(files.items(), 1):
    a, b = source / relative, target / relative
    before = a.stat()
    if (before.st_size, before.st_mtime_ns) != (size, modified) or b.stat().st_size != size:
        raise RuntimeError(f'File changed or size mismatch: {a}; original retained')
    with a.open('rb') as fa, b.open('rb') as fb:
        if hashlib.file_digest(fa, 'sha256').digest() != hashlib.file_digest(fb, 'sha256').digest():
            raise RuntimeError(f'Hash mismatch: {a}; original retained')
    if number % 100 == 0:
        print('VERIFIED', number, 'of', len(files), flush=True)
if inventory(source) != files:
    raise RuntimeError('Source changed during verification; original retained')
if Path(os.path.realpath(source)) != source:
    raise RuntimeError('Source path changed; original retained')
print('VERIFIED; removing only the copied original temporary directory', flush=True)
shutil.rmtree(source)
print('COMPLETE', flush=True)
