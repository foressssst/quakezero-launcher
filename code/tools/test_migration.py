import argparse
import hashlib
import os
import platform
import shutil
import signal
import subprocess
import sys
import time
import urllib.request
import zipfile

FILES_ROOT = 'https://pub-ad23407a3c15497799842a38688c8ab4.r2.dev'
MAC_HANDOFF = '''#!/bin/sh
root=$(cd "$(dirname "$0")/../../.." && pwd)
exec "$root/quakezero-launcher.app/Contents/MacOS/quakezero-launcher" "$@"
'''


def check(ok, what, failures):
    print(('  ok    ' if ok else '  FAIL  ') + what, flush=True)
    if not ok:
        failures.append(what)


def write(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(data if isinstance(data, bytes) else data.encode('utf-8'))


def package():
    machine = platform.machine().lower()
    arch = 'arm64' if machine in ('arm64', 'aarch64') else 'x86_64'
    if sys.platform == 'win32':
        return f'ioquakelive-windows-{"arm64" if arch == "arm64" else "x64"}.zip', arch
    if sys.platform == 'darwin':
        return f'ioquakelive-macos-{arch}.zip', arch
    return f'ioquakelive-linux-{arch}.zip', arch


def fetch(version, name, dest):
    req = urllib.request.Request(f'{FILES_ROOT}/v{version}/{name}', headers={'User-Agent': 'quakezero-ci'})
    with urllib.request.urlopen(req, timeout=300) as r, open(dest, 'wb') as f:
        shutil.copyfileobj(r, f)


def unpack(zip_path, root):
    if sys.platform == 'win32':
        zipfile.ZipFile(zip_path).extractall(root)
    else:
        os.makedirs(root, exist_ok=True)
        subprocess.run(['ditto', '-x', '-k', zip_path, root] if sys.platform == 'darwin' else ['unzip', '-q', zip_path, '-d', root], check=True)


def tree(root):
    out = {}
    for dirpath, _, files in os.walk(root):
        for name in files:
            path = os.path.join(dirpath, name)
            if not os.path.islink(path):
                with open(path, 'rb') as f:
                    out[os.path.relpath(path, root).replace(os.sep, '/')] = hashlib.sha1(f.read()).hexdigest()
    return out


def processes(word):
    if sys.platform == 'win32':
        r = subprocess.run(['powershell', '-NoProfile', '-Command',
                            f"Get-CimInstance Win32_Process | Where-Object {{ $_.ExecutablePath -like '*{word}*' }} | "
                            "ForEach-Object { \"$($_.ProcessId)|$($_.ExecutablePath)\" }"], capture_output=True, text=True)
        return [tuple(l.split('|', 1)) for l in r.stdout.splitlines() if '|' in l]
    r = subprocess.run(['ps', '-axo', 'pid=,command='], capture_output=True, text=True)
    out = []
    for line in r.stdout.splitlines():
        pid, _, cmd = line.strip().partition(' ')
        if word in cmd and 'test_migration' not in cmd:
            out.append((pid, cmd))
    return out


def stop(word):
    for pid, _ in processes(word):
        if sys.platform == 'win32':
            subprocess.run(['taskkill', '/PID', pid, '/F'], capture_output=True)
        else:
            try:
                os.kill(int(pid), signal.SIGKILL)
            except OSError:
                pass


def link_target(path):
    if sys.platform == 'win32':
        r = subprocess.run(['powershell', '-NoProfile', '-Command', f"(New-Object -ComObject WScript.Shell).CreateShortcut('{path}').TargetPath"],
                           capture_output=True, text=True)
        return r.stdout.strip()
    if sys.platform == 'darwin':
        return os.readlink(path) if os.path.islink(path) else ''
    with open(path, encoding='utf-8') as f:
        return next((l[5:].split('"')[1] for l in f.read().splitlines() if l.startswith('Exec="')), '')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--launcher', required=True)
    ap.add_argument('--work', required=True)
    ap.add_argument('--version', default='3.1.5')
    args = ap.parse_args()

    failures = []
    work = os.path.abspath(args.work)
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(work)
    games = os.path.join(work, 'Games')
    root = os.path.join(games, 'ioquakezero')
    name, arch = package()
    print(f'{name} {args.version} into {root}', flush=True)
    fetch(args.version, name, os.path.join(work, name))
    unpack(os.path.join(work, name), root)

    base = os.path.join(root, 'baseq3')
    write(os.path.join(base, 'pak00.pk3'), 'pak00')
    write(os.path.join(base, 'qzconfig.cfg'), 'seta cg_fov "117"\n')
    write(os.path.join(base, 'launcher.toml'), f'version = "{args.version}"\nlanguage = "pt"\nchannel = "beta"\nsetup = 0\n')
    write(os.path.join(base, 'demos', 'liga', 'final.dm_91'), 'demo')
    write(os.path.join(base, 'screenshots', 'shot0001.jpg'), 'shot')
    player = {k: v for k, v in tree(base).items() if k not in ('iobin.pk3', 'pak01.pk3', 'launcher.toml')}
    write(os.path.join(base, 'qzbin.pk3'), 'planted')

    launcher = os.path.abspath(args.launcher)
    home = os.path.expanduser('~')
    if sys.platform == 'darwin':
        app = launcher.split('.app/')[0] + '.app'
        shutil.copytree(app, os.path.join(root, 'quakezero-launcher.app'), symlinks=True)
        write(os.path.join(root, 'ioquakelive-launcher.app', 'Contents', 'MacOS', 'ioquakelive-launcher'), MAC_HANDOFF)
        os.chmod(os.path.join(root, 'ioquakelive-launcher.app', 'Contents', 'MacOS', 'ioquakelive-launcher'), 0o755)
        game = os.path.join(root, 'bin', 'quakezero.app', 'Contents', 'MacOS', 'quakezero')
        write(game, 'quakezero v' + args.version)
        write(os.path.join(root, 'bin', 'quakezero.app', 'Contents', 'Resources', 'baseqz', 'qzbin.pk3'), 'qzbin')
        start = os.path.join(root, 'ioquakelive-launcher.app', 'Contents', 'MacOS', 'ioquakelive-launcher')
        final = 'quakezero-launcher.app/Contents/MacOS/quakezero-launcher'
        desktop = os.path.join(home, 'Desktop')
        old_link = os.path.join(desktop, 'ioquakezero')
        new_link = os.path.join(desktop, 'Quake Zero')
        os.makedirs(desktop, exist_ok=True)
        for p in (old_link, new_link):
            if os.path.lexists(p):
                os.remove(p)
        os.symlink(os.path.join(root, 'ioquakelive-launcher.app'), old_link)
    else:
        ext = '.exe' if sys.platform == 'win32' else ''
        for n in ('quakezero-launcher' + ext, 'ioquakelive-launcher' + ext):
            shutil.copy2(launcher, os.path.join(root, n))
        for kind in ('', '-vulkan'):
            legacy_game = os.path.join(root, 'bin', f'ioquakelive{kind}.{arch}{ext}')
            if os.path.isfile(legacy_game):
                shutil.copy2(legacy_game, os.path.join(root, 'bin', f'quakezero{kind}.{arch}{ext}'))
        write(os.path.join(root, 'baseqz', 'qzbin.pk3'), 'qzbin')
        start = os.path.join(root, 'ioquakelive-launcher' + ext)
        final = 'quakezero-launcher' + ext
        if sys.platform == 'win32':
            desktop = subprocess.run(['powershell', '-NoProfile', '-Command', "[Environment]::GetFolderPath('Desktop')"],
                                     capture_output=True, text=True).stdout.strip()
            old_link = os.path.join(desktop, 'ioquakezero.lnk')
            new_link = os.path.join(desktop, 'Quake Zero.lnk')
            ps = (f"$s=(New-Object -ComObject WScript.Shell).CreateShortcut('{old_link}'); $s.TargetPath='{start}'; "
                  f"$s.WorkingDirectory='{root}'; $s.Save()")
            subprocess.run(['powershell', '-NoProfile', '-Command', ps], check=True)
        else:
            desktop = os.path.join(home, 'Desktop')
            old_link = os.path.join(desktop, 'ioquakezero.desktop')
            new_link = os.path.join(desktop, 'quakezero.desktop')
            write(old_link, f'[Desktop Entry]\nType=Application\nName=ioquakezero\nExec="{start}"\nPath={root}\nIcon=quakelive\n')
        if os.path.exists(new_link):
            os.remove(new_link)

    print('starting the old launcher name, as an old launcher does after updating', flush=True)
    subprocess.Popen([start, '--wait'], cwd=root, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, start_new_session=True)
    moved = os.path.join(games, 'quakezero')
    target = os.path.join(moved, *final.split('/'))
    for _ in range(90):
        time.sleep(1)
        if any(os.path.normcase(target) in os.path.normcase(cmd) for _, cmd in processes('quakezero')):
            break
    time.sleep(5)
    running = processes(work if sys.platform != 'win32' else 'Games')
    stop(work if sys.platform != 'win32' else 'Games')
    time.sleep(2)

    check(not os.path.exists(root), 'the ioquakezero folder was moved', failures)
    check(os.path.isdir(moved), 'to a folder called quakezero', failures)
    check(any(os.path.normcase(target) in os.path.normcase(cmd) for _, cmd in running), f'the new launcher ran from there ({running})', failures)
    check(not os.path.exists(os.path.join(moved, 'baseq3')), 'baseq3 was moved into baseqz', failures)
    now = tree(os.path.join(moved, 'baseqz')) if os.path.isdir(os.path.join(moved, 'baseqz')) else {}
    lost = [k for k, v in player.items() if now.get(k) != v]
    check(not lost, f'the {len(player)} player files are in baseqz, unchanged {lost}', failures)
    check(hashlib.sha1(b'planted').hexdigest() not in now.values(), 'a qzbin.pk3 left in baseq3 is not carried into baseqz', failures)
    if sys.platform != 'darwin':
        check(now.get('qzbin.pk3') == hashlib.sha1(b'qzbin').hexdigest(), 'the installed qzbin.pk3 is untouched', failures)
    with open(os.path.join(moved, 'baseqz', 'launcher.toml'), encoding='utf-8') as f:
        kept = f.read()
    check('language = "pt"' in kept and 'channel = "beta"' in kept, 'language and channel kept', failures)
    old = [p for p in tree(moved) if 'ioquakelive' in p or p.endswith('iobin.pk3')]
    if sys.platform == 'darwin':
        old += [d for d in ('ioquakelive-launcher.app', 'bin/ioquakelive.app') if os.path.exists(os.path.join(moved, d))]
    check(not old, f'no files left with the old name {old}', failures)
    check(not os.path.lexists(old_link), 'the old shortcut is gone', failures)
    check(os.path.lexists(new_link) and moved in link_target(new_link), f'the new shortcut points to the moved folder ({link_target(new_link) if os.path.lexists(new_link) else "missing"})', failures)
    if os.path.lexists(new_link):
        os.remove(new_link)

    print('result:', 'FAILED ' + str(len(failures)) if failures else 'passed')
    sys.exit(1 if failures else 0)


if __name__ == '__main__':
    main()
