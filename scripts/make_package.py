"""Make a self-contained, private Ys III package from the selected qualified build.

    python -B scripts/make_package.py OUT_DIR

The package holds the built game and its DLLs, the owner's disc image and System Card data, the boot state, the
disc's track table, the HD art pack, and a small runner (runner/play.py, standard library only). It plays without
this project folder, the toolkit or the build tools. Every file is listed with its SHA-256 in package.json and
the runner checks them before each launch.

The package contains copyrighted game code and owner media: it is for the owner's own PC and must never be
published. OUT_DIR must not exist yet, or must be an earlier package (its contents are replaced).
"""
from __future__ import annotations

import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts'))
import play_local  # noqa: E402
from launch_settings import BOOSTS  # noqa: E402

TOOLKIT_QUERY = r'''
import json, sys
from pathlib import Path
sys.path.insert(0, sys.argv[3])
from pcerecomp import project
from pcerecomp.port_renderer import declaration, menu_argument
descriptor, boosts = Path(sys.argv[1]), json.loads(sys.argv[2])
p = project.verify(descriptor)
titles = {}
if 'title_adapter' in p['config']:
    for exp in boosts:
        for gold in boosts:
            if exp == 1 and gold == 1:
                continue
            t = project._title_options(p, 'enhanced', {'exp': exp, 'gold': gold})
            titles[f'{exp},{gold}'] = ['--title-mode', t['mode'], '--title-settings', t['canonical']]
entry = p['config'].get('port_renderer') or {}
declared = declaration(entry)[0] if entry else {}
print(json.dumps(dict(titles=titles, declared=declared, menu=menu_argument(declared) if declared else '')))
'''


def sha(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open('rb') as stream:
        for block in iter(lambda: stream.read(1 << 20), b''):
            digest.update(block)
    return digest.hexdigest()


def main() -> int:
    if len(sys.argv) != 2:
        print(__doc__)
        return 2
    out = Path(sys.argv[1]).resolve()
    # An earlier package, or the Companion launcher's install folder (ys3.Companion.exe) to install the game into.
    if out.exists() and not ((out / 'runner' / 'package.json').is_file() or (out / 'ys3.Companion.exe').is_file()):
        raise SystemExit(f'{out} exists and is neither an earlier package nor a Ys III Companion install; choose a new folder.')
    selected, module, package, command, environment, isolation, save = play_local.prepare(None)
    binary = Path(command[0]).resolve(strict=True)

    staging = out.with_name(out.name + '.new')
    shutil.rmtree(staging, ignore_errors=True)
    (staging / 'data').mkdir(parents=True)
    (staging / 'runner').mkdir()
    shutil.copytree(binary.parent, staging / 'bin')

    # Every other file argument (boot state, card data, disc, CHD reader, track table) goes to data/.
    template, files = [], {}
    for i, arg in enumerate(command):
        value = str(arg)
        path = Path(value)
        if i == 0:
            template.append('{root}/bin/' + binary.name)
        elif path.is_absolute() and path.is_file():
            target = staging / 'data' / path.name
            if not target.exists():
                shutil.copy2(path, target)
            template.append('{root}/data/' + path.name)
        else:
            template.append(value)
    # Boosts are chosen per launch from the precomputed title table, so drop the pristine title arguments.
    if '--title-mode' in template:
        i = template.index('--title-mode')
        del template[i:i + 2]
    if '--title-settings' in template:
        i = template.index('--title-settings')
        del template[i:i + 2]

    if play_local.HD_PACK.is_file():
        shutil.copy2(play_local.HD_PACK, staging / 'data' / 'ys3-hd.pack')
    env = dict(os.environ, PYTHONPATH=save['tool'], PYTHONSAFEPATH='1', PYTHONDONTWRITEBYTECODE='1')
    query = json.loads(subprocess.check_output([sys.executable, '-I', '-B', '-c', TOOLKIT_QUERY, save['descriptor'],
                                                json.dumps(list(BOOSTS)), save['tool']], env=env, cwd=save['tool'], text=True))

    shutil.copy2(ROOT / 'scripts' / 'package_runner.py', staging / 'runner' / 'play.py')
    shutil.copy2(ROOT / 'scripts' / 'launch_settings.py', staging / 'runner' / 'launch_settings.py')
    shutil.copy2(Path(save['tool']) / 'pcerecomp' / 'saves.py', staging / 'runner' / 'saves.py')

    for folder in ('bin', 'data', 'runner'):
        for path in sorted((staging / folder).rglob('*')):
            if path.is_file():
                files[path.relative_to(staging).as_posix()] = sha(path)
    manifest = dict(schema=1, kind='ys3-private-package', toolkit=selected.get('revision'),
                    command=template, titles=query['titles'], declared=query['declared'], port_menu=query['menu'],
                    hd_pack='data/ys3-hd.pack' if (staging / 'data' / 'ys3-hd.pack').is_file() else None,
                    save_identity=save['identity'], files=files,
                    # Owner playtest flags (toolkit #197) exist in this build's host.
                    playtest='--marks-dir' in (Path(save['tool']) / 'pcerecomp' / 'project.py').read_text(encoding='utf-8'),
                    # Game window icon (toolkit #200) exists in this build's host.
                    window_icon='--window-icon' in (Path(save['tool']) / 'pcerecomp' / 'project.py').read_text(encoding='utf-8'))
    (staging / 'runner' / 'package.json').write_text(json.dumps(manifest, indent=1), encoding='utf-8')
    (staging / 'README.txt').write_text(
        'Ys III native PC port: private package for the owner\'s own PC. Do not share it: it contains the game.\n\n'
        'Point the Ys III launcher\'s "Ys III project folder" at this folder, or run:\n'
        '    python runner\\play.py\n', encoding='utf-8')
    # Replace only the package's own entries; everything else in the folder (the Companion launcher and its files,
    # the owner's playtest logs and marks, play-session logs, saves) is left exactly as it is.
    out.mkdir(parents=True, exist_ok=True)
    for entry in sorted(staging.iterdir()):
        target = out / entry.name
        if target.is_dir():
            shutil.rmtree(target)
        elif target.exists():
            target.unlink()
        shutil.move(str(entry), str(target))
    staging.rmdir()
    total = sum((out / name).stat().st_size for name in files)
    print(f'Package written: {out} ({len(files)} files, {total / 2**20:.0f} MB)')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
