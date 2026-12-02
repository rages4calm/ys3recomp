"""Run a private Ys III package (copied into the package as runner/play.py; standard library only).

    python runner/play.py [--settings LAUNCHER_SETTINGS.json] [--save-dir DIR] [--save-namespace NAME] [--info]

The same command line as scripts/play_local.py, so the Ys III launcher can start either. Before each launch every
file in runner/package.json is checked against its SHA-256 (re-hashed only when its size or time changed).
"""
from __future__ import annotations

import argparse
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import uuid

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(HERE))
from launch_settings import BOOSTS, merge_menu, playtest  # noqa: E402

SHADER_CONTROLS = ('scanline', 'mask', 'grid', 'vignette', 'brightness', 'saturation', 'dedither')
SAVE_BACKUPS = 10


def fail(message: str) -> None:
    raise SystemExit('Ys III package: ' + message)


def sha(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open('rb') as stream:
        for block in iter(lambda: stream.read(1 << 20), b''):
            digest.update(block)
    return digest.hexdigest()


def verify(manifest: dict) -> None:
    """Check every packaged file; reuse a digest only while the file's size and time are unchanged."""
    cache_path = HERE / '.verified.json'
    try:
        cache = json.loads(cache_path.read_text(encoding='utf-8'))
    except (OSError, ValueError):
        cache = {}
    fresh = {}
    for name, expected in manifest['files'].items():
        path = ROOT / name
        if not path.is_file():
            fail(f'{name} is missing; make the package again.')
        info = path.stat()
        key = [info.st_size, info.st_mtime_ns, expected]
        if cache.get(name) != key and sha(path) != expected:
            fail(f'{name} has changed since the package was made; make the package again.')
        fresh[name] = key
    if fresh != cache:
        cache_path.write_text(json.dumps(fresh), encoding='utf-8')


def load_settings(path: Path) -> dict:
    value = json.loads(path.read_text(encoding='utf-8-sig'))
    if type(value) is not dict or value.get('schema') != 1 or type(value.get('presentation', {})) is not dict:
        fail('unknown launcher settings layout')
    return dict(value.get('presentation', {}))


def has_menu_hotkey(profile: str | None) -> bool:
    if not profile:
        return False
    hotkeys = json.loads(Path(profile).read_text(encoding='utf-8')).get('hotkeys', {})
    return any(type(v) is dict and 'menu' in v for v in hotkeys.values())


def arguments(manifest: dict, p: dict) -> list[str]:
    """Host arguments for the launcher's presentation (the toolkit's flags, as play_local would pass them)."""
    args = []
    exp, gold = p.pop('exp_boost', 1), p.pop('gold_boost', 1)
    if (exp, gold) == (1, 1) or not manifest['titles']:
        args += ['--title-mode', 'pristine', '--title-settings', 'exp=1,gold=1']
    else:
        args += manifest['titles'][f'{exp},{gold}']
    view = p.get('port_view') not in (None, 'guest')
    pack = ROOT / manifest['hd_pack'] if manifest.get('hd_pack') else None
    smooth = bool(p.pop('smooth', False)) and view
    hd = bool(p.pop('hd', False)) and view and pack is not None and pack.is_file()
    dedither = int(p.get('dedither', 0))
    if hd and 'dedither' in p:
        p['dedither'] = 0          # the renderer dedithers before it scales; the shader would see nothing
    if view:
        args += ['--port-view', p['port_view']]
        values = dict(smooth=int(smooth), hd=int(hd), dedither=dedither,
                      exp_boost=BOOSTS.index(exp) if exp in BOOSTS else 0, gold_boost=BOOSTS.index(gold) if gold in BOOSTS else 0,
                      present_rate=int(p.get('present_rate') == 'display'))
        declared = manifest['declared']
        for name, item in sorted(declared.items()):
            value = min(max(int(values.get(name, item['default'])), item['min']), item['max'])
            args += ['--port-setting', f'{name}={value}']
        if declared:
            args += ['--port-menu', manifest['port_menu']]
        if pack is not None and pack.is_file():
            args += ['--port-file', f'hd_pack={pack}']
    if 'vsync' in p:
        args += ['--vsync', 'on' if p['vsync'] else 'off']
    if 'present_rate' in p and view:
        args += ['--present-rate', p['present_rate']]
    for key, flag in (('mode', '--display-mode'), ('filter', '--display-filter'), ('shader', '--display-shader')):
        if key in p:
            args += [flag, str(p[key])]
    if 'fullscreen' in p:
        args += ['--fullscreen', 'on' if p['fullscreen'] else 'off']
    if 'scale' in p:
        args += ['--window-scale', str(int(p['scale']))]
    for key in SHADER_CONTROLS:
        if key in p:
            args += ['--shader-' + key, str(int(p[key]))]
    for key in ('softness', 'persistence'):
        if key in p:
            args += ['--display-' + key, str(int(p[key]))]
    for key, flag in (('quick_state_dir', '--quick-state-dir'), ('screenshot_dir', '--screenshot-dir')):
        if key in p:
            args += [flag, str(Path(p[key]).resolve(strict=True))]
    if 'menu_settings' in p and has_menu_hotkey(p.get('input_profile')):
        args += ['--menu-settings', str(Path(p['menu_settings']).resolve())]
    if 'fast_forward_speed' in p:
        args += ['--fast-forward-speed', str(int(p['fast_forward_speed']))]
    icon = ROOT / 'ys3-game.ico'                            # game window/taskbar icon (toolkit #200)
    if manifest.get('window_icon') and icon.is_file():
        args += ['--window-icon', str(icon)]
    if manifest.get('playtest') and 'marks_dir' in p:      # owner playtest mode (toolkit #197)
        args += ['--marks-dir', str(Path(p['marks_dir']).resolve(strict=True)), '--residual-log', str(Path(p['residual_log']))]
        for address in p.get('mark_watch', []):
            args += ['--mark-watch', f'{address:06X}']
    if 'input_profile' in p:
        args += ['--input-profile', str(Path(p['input_profile']).resolve(strict=True))]
    return args


def run_with_saves(command, cwd, session, save_dir: Path, namespace: str, identity: str):
    """As play_local: a toolkit BRAM session, published only after a clean, orderly exit (last 10 backed up)."""
    from saves import BramSession
    save_dir = save_dir.resolve(strict=True)
    with BramSession(save_dir, namespace, identity, initial_bram='formatted') as bram:
        extra = (['--bram', str(bram.seed_path)] if bram.seed_path is not None else []) + ['--bram-out', str(bram.output_path)]
        with (session / 'stdout.log').open('xb') as out, (session / 'stderr.log').open('xb') as err:
            result = subprocess.run(command + extra, cwd=cwd, stdout=out, stderr=err)
        if result.returncode == 0 and Path(bram.output_path).is_file():
            envelope = Path(bram.save_path)
            if envelope.is_file():
                backup = save_dir / 'backups' / session.name
                backup.mkdir(parents=True, exist_ok=False)
                shutil.copy2(envelope, backup / envelope.name)
                for stale in sorted((save_dir / 'backups').iterdir())[:-SAVE_BACKUPS]:
                    shutil.rmtree(stale)
            bram.commit()
    return result


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--settings', type=Path)
    parser.add_argument('--save-dir', type=Path)
    parser.add_argument('--save-namespace', default='player-one')
    parser.add_argument('--info', action='store_true')
    args = parser.parse_args()
    manifest = json.loads((HERE / 'package.json').read_text(encoding='utf-8'))
    if manifest.get('schema') != 1 or manifest.get('kind') != 'ys3-private-package':
        fail('unknown package manifest')
    verify(manifest)
    if args.info:
        print('Readiness verified. No game or folder was opened.')
        return 0
    presentation = load_settings(args.settings) if args.settings else {}
    if args.settings:
        menu_file = args.settings.resolve().parent / 'menu-settings.json'
        presentation = merge_menu(presentation, menu_file, menu_file.with_name('menu-base.json'))
        presentation['menu_settings'] = str(menu_file)
    # Owner playtest mode: on when diagnostics/on.txt sits in the package folder and this build supports it.
    if manifest.get('playtest'):
        playtest(presentation, ROOT, datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%SZ'))
    command =[part.replace('{root}', str(ROOT)) for part in manifest['command']] + arguments(manifest, presentation)
    session = ROOT / 'sessions' / (datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%SZ-') + uuid.uuid4().hex[:8])
    cwd = session / 'cwd'
    cwd.mkdir(parents=True)
    if args.save_dir:
        result = run_with_saves(command, cwd, session, args.save_dir, args.save_namespace, manifest['save_identity'])
    else:
        with (session / 'stdout.log').open('xb') as out, (session / 'stderr.log').open('xb') as err:
            result = subprocess.run(command, cwd=cwd, stdout=out, stderr=err)
    (session / 'session.json').write_text(json.dumps(dict(command=command, exit_code=result.returncode), indent=1), encoding='utf-8')
    return result.returncode


if __name__ == '__main__':
    raise SystemExit(main())
