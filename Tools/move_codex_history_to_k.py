import hashlib
import os
from pathlib import Path
import shutil
import subprocess

root = Path(r'C:\Users\20ori\.codex\sessions\2026')
destination = Path(r'K:\CLASS\CodexSessionArchive\2026')
for relative in (Path('12/02'), Path('11/23'), Path('11/09')):
    source = root / relative
    target = destination / relative
    backup = source.with_name(source.name + '.__verified_move__')
    if Path(os.path.realpath(source)) != source or not source.is_dir() or target.exists() or backup.exists():
        raise RuntimeError(f'Unexpected existing path: {source} / {target}')
    files = {}
    for base, dirs, names in os.walk(source, followlinks=False):
        for name in dirs + names:
            item = Path(base, name)
            if os.lstat(item).st_file_attributes & 1024:
                raise RuntimeError(f'Unexpected link: {item}')
        for name in names:
            item = Path(base, name)
            files[item.relative_to(source)] = item.stat().st_size
    print('COPY', source, len(files), flush=True)
    target.mkdir(parents=True)
    result = subprocess.run(['robocopy', str(source), str(target), '/E', '/COPY:DAT', '/DCOPY:DAT', '/XJ', '/R:2', '/W:2', '/MT:8', '/NP', '/NFL', '/NDL', '/NJH', '/NJS'])
    if result.returncode >= 8:
        raise RuntimeError(f'Copy failed: {result.returncode}')
    for relative_file, size in files.items():
        a, b = source / relative_file, target / relative_file
        if a.stat().st_size != size or b.stat().st_size != size:
            raise RuntimeError(f'Size changed: {a}')
        with open(a, 'rb') as fa, open(b, 'rb') as fb:
            if hashlib.file_digest(fa, 'sha256').digest() != hashlib.file_digest(fb, 'sha256').digest():
                raise RuntimeError(f'Content mismatch: {a}')
    if {p.relative_to(source): p.stat().st_size for p in source.rglob('*') if p.is_file()} != files:
        raise RuntimeError(f'Source changed: {source}')
    os.rename(source, backup)
    try:
        made = subprocess.run(['cmd.exe', '/d', '/c', 'mklink', '/J', str(source), str(target)], capture_output=True, text=True)
        if made.returncode or os.path.normcase(os.path.realpath(source)) != os.path.normcase(os.path.realpath(target)):
            raise RuntimeError(f'Junction failed: {made.stdout} {made.stderr}')
    except Exception:
        if not source.exists(): os.rename(backup, source)
        raise
    if Path(os.path.realpath(backup)) != backup or backup.parent != source.parent:
        raise RuntimeError(f'Unexpected backup: {backup}')
    shutil.rmtree(backup)
    print('MOVED AND VERIFIED', source, flush=True)
