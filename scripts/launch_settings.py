"""Launcher settings shared by scripts/play_local.py and the stand-alone package runner (stdlib only).

The package build copies this file next to the runner, so it must not import anything from the project.
"""
from __future__ import annotations

import json
from pathlib import Path

# In-game options menu (toolkit #172). The boosts and the refresh choice are menu settings by index; the launcher
# keeps them as multipliers and a present rate.
BOOSTS = (1, 2, 4, 8, 16)


def menu_values(menu):
    """The launcher presentation values a saved menu file stands for ({key: value or None to remove})."""
    ports, host = menu.get('port_settings', {}), menu.get('presentation', {})
    out = {}
    for key in ('hd', 'smooth'):
        if key in ports: out[key] = bool(ports[key])
    if 'dedither' in ports: out['dedither'] = int(ports['dedither'])
    for key in ('exp_boost', 'gold_boost'):
        if key in ports and 0 <= int(ports[key]) < len(BOOSTS): out[key] = BOOSTS[int(ports[key])]
    if 'present_rate' in ports: out['present_rate'] = 'display' if int(ports['present_rate']) else None
    if 'port_view' in host: out['port_view'] = None if host['port_view'] == 'guest' else host['port_view']
    if 'fullscreen' in host: out['fullscreen'] = bool(host['fullscreen'])
    if 'shader' in host: out['shader'] = None if host['shader'] == 'off' else host['shader']
    return out


def merge_menu(presentation, menu_file, base_file):
    """Apply choices made in the in-game menu over the launcher's, key by key, whichever changed last.

    The launcher writes its settings on every Play, so recency is tracked per key: `base_file` records the launcher
    values of the previous launch. A key the launcher still has unchanged takes the menu's value; a key changed in
    the launcher since then keeps the launcher's value, and that key is dropped from the menu file so an older
    menu choice cannot return on a later launch.
    """
    launcher = dict(presentation or {})
    base = json.loads(base_file.read_text(encoding='utf-8')) if base_file.is_file() else None
    base_file.write_text(json.dumps(launcher, indent=1), encoding='utf-8')
    if base is None or not menu_file.is_file():
        return launcher
    menu = json.loads(menu_file.read_text(encoding='utf-8'))
    merged, stale = dict(launcher), []
    for key, value in menu_values(menu).items():
        if launcher.get(key) != base.get(key):
            stale.append(key)
        elif value is None:
            merged.pop(key, None)
        else:
            merged[key] = value
    if stale:
        names = {'port_view': ('presentation', 'port_view'), 'fullscreen': ('presentation', 'fullscreen'),
                 'shader': ('presentation', 'shader')}
        for key in stale:
            section, name = names.get(key, ('port_settings', key))
            menu.get(section, {}).pop(name, None)
        menu_file.write_text(json.dumps(menu), encoding='utf-8')
    return merged


# Owner playtest mode (toolkit #197): off unless `diagnostics/on.txt` exists beside the game. Each session gets a
# crash-safe log of code that ran in the interpreter and a marks folder; keyboard B saves a numbered state, a
# screenshot and one log line ("MARKED N" on screen, play never pauses). Room-state bytes logged with each mark:
# area selector, entrance, area code file, current HP, maximum HP (physical WRAM addresses).
MARK_WATCH = (0x1F007C, 0x1F007D, 0x1F0F9C, 0x1F0D18, 0x1F0D1E)
MARK_KEY = 'B'


def playtest(presentation, root, stamp):
    """Add the playtest keys to `presentation` when `root/diagnostics/on.txt` exists; return the diagnostics
    folder or None. The mark key is added to a copy of the input profile (written beside it) unless B is taken."""
    folder = Path(root) / 'diagnostics'
    if not (folder / 'on.txt').is_file():
        return None
    marks = folder / 'marks'
    marks.mkdir(parents=True, exist_ok=True)
    presentation['residual_log'] = str(folder / f'residual-{stamp}.json')
    presentation['marks_dir'] = str(marks)
    presentation['mark_watch'] = list(MARK_WATCH)
    source = presentation.get('input_profile')
    if source:
        source = Path(source)
        profile = json.loads(source.read_text(encoding='utf-8'))
        used = {key for slot in profile.get('slots', []) for keys in slot.get('keyboard', {}).values() for key in keys}
        used |= {key for name, keys in profile.get('hotkeys', {}).get('keyboard', {}).items() if name != 'mark' for key in keys}
        if MARK_KEY not in used:
            profile.setdefault('hotkeys', {}).setdefault('keyboard', {})['mark'] = [MARK_KEY]
            copy = source.with_name(source.stem + '.playtest.json')
            copy.write_text(json.dumps(profile), encoding='utf-8')
            presentation['input_profile'] = str(copy)
    return folder

