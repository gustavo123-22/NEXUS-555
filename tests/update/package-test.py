#!/usr/bin/env python3
"""Confere os bytes realmente distribuídos e a igualdade de ZIP/7z/payload solto."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import zipfile
p = argparse.ArgumentParser(description=__doc__)
p.add_argument('zip', type=Path)
p.add_argument('--test', action='store_true')
a = p.parse_args()
with zipfile.ZipFile(a.zip) as archive:
    members = archive.namelist()
    root_name = 'NEXUS Teste' if a.test else 'NEXUS'
    assert members and all(name.startswith(root_name + '/') for name in members)
    files = {name[len(root_name) + 1:]: archive.read(name) for name in members}
manifest = json.loads(files['manifest.json'])
assert manifest['layout'] == 'launcher+app' and manifest['test_only'] == a.test
version = tuple(map(int, re.match(r'(\d+)\.(\d+)\.(\d+)', manifest['version']).groups()))
if version >= (0, 3, 3):
    assert 'server.example.txt' not in files
    assert 'docs/PRIVACY.md' in files
    start = files['START-HERE.txt'].decode()
    assert 'PRIVACY:' in start and 'PRIVACIDADE:' in start
    assert start.count('no-error-reports.txt') == 2
    assert 'error_reports=on' in files['settings.example.txt'].decode()
assert set(files) == set(manifest['files']) | {'manifest.json'}
for name, expected in manifest['files'].items():
    assert hashlib.sha256(files[name]).hexdigest() == expected, name
    assert not name.endswith(('.pem', '.key')) and 'private/' not in name
assert files['default.xex'].startswith(b'XEX2') and files['nexus.xex'].startswith(b'XEX2')
assert files['default.xex'] != files['nexus.xex']
assert files['nexus.xex'] == (a.zip.parent / 'nexus.xex').read_bytes()
assert manifest['packaged_xex_sha256'] == hashlib.sha256(files['nexus.xex']).hexdigest()
assert manifest['packaged_launcher_sha256'] == hashlib.sha256(files['default.xex']).hexdigest()
assert ('TEST-ONLY.txt' in files) == a.test
root = Path(__file__).resolve().parents[2]
assert files['intro-1.mpg'] == (root / 'client/assets/intro-1.mpg').read_bytes()
assert not any(f'intro-{number}.mpg' in files for number in range(2, 9))
assert (b'TUBE360-DISPOSABLE-UPDATE-TEST' in files['nexus.xex']) == a.test
for name in ('default.xex', 'nexus.xex'):
    for marker in (b'f40-playback.txt', b'f33-playback.txt', b'F40 APP', b'mudo.txt', b'bancada: mudo'):
        assert marker not in files[name], f'{name}: benchmark/mute marker {marker.decode()!r}'
if not a.test:
    keys = (root / 'client/src/update/public_key.hpp').read_bytes()
    rules_key = re.search(rb'publicKeyHex = "([0-9a-f]{64})"', keys)[1]
    app_key = re.search(rb'appKeyHex = "([0-9a-f]{64})"', keys)[1]
    assert rules_key in files['nexus.xex'], 'nexus.xex: missing rules public key'
    for name in ('default.xex', 'nexus.xex'):
        assert app_key in files[name], f'{name}: missing app public key'
for weight in (300, 400, 600, 700):
    assert f'inter-{weight}.ttf' in files
    assert f'noto-sans-arabic-{weight}.ttf' in files
assert "licenses/OFL-NotoSansArabic.txt" in files
assert "licenses/FriBidi-LGPL-2.1.txt" in files
seven = a.zip.with_suffix('.7z')
with tempfile.TemporaryDirectory(prefix='nexus-archive-proof-') as temporary:
    subprocess.run([shutil.which('7z') or shutil.which('7zz'), 'x', '-y', '-o' + temporary, str(seven.resolve())],
                   check=True, capture_output=True)
    top = next(Path(temporary).iterdir())
    extracted = {str(f.relative_to(top)): f.read_bytes() for f in top.rglob('*') if f.is_file()}
    assert files == extracted, 'ZIP and 7z must have identical file contents'
print('PASS package:', a.zip, len(files), 'members; ZIP = 7z; launcher/app distinct; all file hashes and detached payload match')
