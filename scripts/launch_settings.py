"""Launcher settings shared by scripts/play_local.py and the stand-alone package runner (stdlib only).

The package build copies this file next to the runner, so it must not import anything from the project.
"""
from __future__ import annotations

import json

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
