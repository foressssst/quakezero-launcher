import argparse
import hashlib
import io
import os
import shutil
import sys
import tarfile
import zipfile

ASSETS = {
    'windows-x64':  'quakezero-setup-windows-x64.exe',
    'windows-arm64': 'quakezero-setup-windows-arm64.exe',
    'linux-x86_64': 'quakezero-setup-linux-x86_64.tar.gz',
    'linux-arm64':  'quakezero-setup-linux-arm64.tar.gz',
    'macos-arm64':  'quakezero-setup-macos.zip',
    'macos-x86_64': 'quakezero-setup-macos-x86_64.zip',
}

LICENSE = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'launcher', 'OFL.txt')
LICENSE_NAME = 'quakezero-launcher-OFL.txt'


def linux(src, out):
    with tarfile.open(src) as t:
        member = t.getmember('quakezero-launcher')
        with tarfile.open(out, 'w:gz') as gz:
            info = tarfile.TarInfo('quakezero-launcher')
            info.size = member.size
            info.mode = 0o755
            info.mtime = member.mtime
            gz.addfile(info, t.extractfile(member))
            with open(LICENSE, 'rb') as f:
                text = f.read()
            info = tarfile.TarInfo(LICENSE_NAME)
            info.size = len(text)
            info.mode = 0o644
            info.mtime = member.mtime
            gz.addfile(info, io.BytesIO(text))


def macos(src, out):
    with tarfile.open(src) as t:
        members = sorted((m for m in t.getmembers() if m.isfile()), key=lambda m: m.name)
        with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as zf:
            for m in members:
                arc = m.name[2:] if m.name.startswith('./') else m.name
                leaf = arc.rsplit('/', 1)[-1]
                if leaf.startswith('._') or leaf == '.DS_Store':
                    continue
                zi = zipfile.ZipInfo(arc)
                zi.compress_type = zipfile.ZIP_DEFLATED
                zi.external_attr = (0o100000 | (m.mode & 0o777)) << 16
                zi.create_system = 3
                zf.writestr(zi, t.extractfile(m).read())


def sha256(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for block in iter(lambda: f.read(1 << 20), b''):
            h.update(block)
    return h.hexdigest()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--launchers', required=True)
    ap.add_argument('--output', required=True)
    args = ap.parse_args()

    os.makedirs(args.output, exist_ok=True)
    lines = []
    for key, name in ASSETS.items():
        src = os.path.join(args.launchers, f'launcher-{key}')
        out = os.path.join(args.output, name)
        if key.startswith('windows'):
            shutil.copyfile(os.path.join(src, 'quakezero-launcher.exe'), out)
        elif key.startswith('linux'):
            linux(os.path.join(src, 'launcher.tar'), out)
        else:
            macos(os.path.join(src, 'launcher.tar'), out)
        lines.append(f'{name} {os.path.getsize(out)} {sha256(out)}')
        print(lines[-1])
    out = os.path.join(args.output, LICENSE_NAME)
    shutil.copyfile(LICENSE, out)
    lines.append(f'{LICENSE_NAME} {os.path.getsize(out)} {sha256(out)}')
    print(lines[-1])
    with open(os.path.join(args.output, 'files.txt'), 'w', newline='\n') as f:
        f.write('\n'.join(lines) + '\n')


if __name__ == '__main__':
    sys.exit(main())
