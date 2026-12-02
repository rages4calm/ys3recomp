"""Make Ys III's player-side setup profile (pce-port-setup-1, toolkit #95/#177): numbers and hashes only.

    python -B scripts/make_setup_profile.py CONFIG.json OUT_DIR

CONFIG names private inputs (never published):
  map            - the build's pce-cd-load-map-1 (numbers and hashes)
  emitted        - the build's emitted identities (pickle: [(pc, mprs, physical addresses, bytes), ...])
  recipe_base    - the build's prepare-input TOML (runtime, limits, media hashes)
  bios_sha256    - the owner's System Card (Super System Card 3.0) SHA-256
  port_renderer, title_adapter - repository-relative sources and declared settings, as in the build config
  firmware_services, boot_route - as the qualified build boots

OUT_DIR receives profile.json and a consumer/ folder with Ys III's own authored sources (renderer, title adapter),
ready for `python -m pcerecomp export-port-kit OUT_DIR/profile.json --out KIT`.

System Card coverage is declared from the build's own System Card identities as numeric source offsets (no
opcode bytes). Instruction bytes from `emitted` are read only to select System Card identities and are dropped.
"""
from __future__ import annotations

import json
import pickle
from pathlib import Path
import shutil
import sys
import tomllib

ROOT = Path(__file__).resolve().parents[1]
ROM_END = 0x68 * 8192          # Super System Card: banks $68..$7F are RAM, never firmware


def boot_roots(emitted, bios_sha256):
    roots, seen = [], set()
    for pc, mprs, physical, _ in emitted:
        if not physical or any(p >= ROM_END for p in physical):
            continue
        key = (pc, tuple(mprs))
        if key in seen:
            continue
        seen.add(key)
        roots.append(dict(pc=int(pc), mpr=[int(m) for m in mprs], selector=0, source_offsets=[int(p) & 0x3FFFF for p in physical]))
    roots.sort(key=lambda r: (r['pc'], r['mpr']))
    return dict(format='pce-declared-boot-roots-1', schema=1, kind='declared', execution_evidence=False,
                image=dict(kind='system-card', sha256=bios_sha256, profile='super'), roots=roots)


def main() -> int:
    if len(sys.argv) != 3:
        print(__doc__)
        return 2
    config = json.loads(Path(sys.argv[1]).read_text(encoding='utf-8'))
    out = Path(sys.argv[2]).resolve()
    if out.exists():
        shutil.rmtree(out)
    (out / 'consumer').mkdir(parents=True)
    load_map = json.loads(Path(config['map']).read_text(encoding='utf-8'))
    media = load_map['media']
    base = tomllib.loads(Path(config['recipe_base']).read_text(encoding='utf-8'))
    emitted = pickle.load(open(config['emitted'], 'rb'))['emitted']

    recipe = dict(schema=1, format=base['format'], name='ys3-player',
                  module={'kind': 'cd-loads', 'path': 'cd-loads/roots.json'},
                  runtime=base['runtime'], limits=base['limits'],
                  boot={'mode': 'card-data-boot', 'profile': 'super'},
                  boot_state={'path': '$boot_state'}, card_data={'path': '$card_data'},
                  disc={'path': '$disc'}, toc={'path': '$toc'}, libchdr={'path': '$libchdr'},
                  firmware_services=config['firmware_services'])
    # Ys III's own authored code (repository paths from the build config), copied beside the profile for the kit.
    renderer = config['port_renderer']
    kit_renderer = {}
    for i, name in enumerate([renderer['source'], *renderer.get('headers', [])]):
        source = ROOT / name
        target = out / 'consumer' / name
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(source, target)
        if i == 0:
            kit_renderer['source'] = 'consumer/' + name
        else:
            kit_renderer.setdefault('headers', []).append('consumer/' + name)
    kit_renderer['settings'] = renderer.get('settings', {})
    if renderer.get('files'):
        kit_renderer['files'] = renderer['files']
    recipe['port_renderer'] = kit_renderer
    if config.get('title_adapter'):
        adapter = config['title_adapter']
        for name in (adapter['source'], adapter['manifest']):
            (out / 'consumer' / name).parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(ROOT / name, out / 'consumer' / name)
        recipe['title_adapter'] = {'source': 'consumer/' + adapter['source'], 'manifest': 'consumer/' + adapter['manifest']}
    profile = dict(format='pce-port-setup-1', schema=1, recipe=recipe, cd_loads=dict(map=load_map),
                   boot_capture=dict(bootstrap=boot_roots(emitted, config['bios_sha256']), route=config['boot_route']),
                   assets=dict(bios=[config['bios_sha256']], disc=[media['image_sha256']], toc=[media['toc_sha256']],
                               libchdr=[media['libchdr_sha256']]))
    (out / 'profile.json').write_text(json.dumps(profile), encoding='utf-8')
    print(f"profile: {len(profile['boot_capture']['bootstrap']['roots'])} System Card roots, "
          f"{len(load_map.get('groups', []))} CD load groups")
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
