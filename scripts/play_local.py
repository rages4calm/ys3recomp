"""Open the privately selected qualified native build or its generated sources."""
from __future__ import annotations

import argparse
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import tomllib
import uuid

if __package__:
    from .package_checks import packaged_environment, verify_package
    from .replay_route import validate_project_binding
else:
    from package_checks import packaged_environment, verify_package
    from replay_route import validate_project_binding

ROOT = Path(__file__).resolve().parents[1]
SELECTION = ROOT / '.local/launcher/selection.json'
METADATA_LIMIT = 16 * 1024 * 1024
REPLAY_RECEIPT_LIMIT = 128 * 1024 * 1024


def require(condition, message):
    if not condition:
        raise ValueError(message)


def sha(path):
    with Path(path).open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def load(path, *, size_limit=METADATA_LIMIT):
    require(Path(path).stat().st_size <= size_limit, 'Metadata exceeds its size bound')
    return json.loads(Path(path).read_text(encoding='utf-8-sig'))


def load_replay_receipt(path):
    """Long finite routes retain every state; other metadata keeps its small cap."""
    return load(path, size_limit=REPLAY_RECEIPT_LIMIT)


def bound(path, digest, graph=None):
    path = (ROOT / path).resolve(strict=True)
    require(path.is_file() and sha(path) == digest, 'Selected file changed: ' + str(path))
    if graph is not None:
        require(graph.get(str(path)) == digest, 'File is absent from the selected qualification: ' + str(path))
    return path


def shared(arguments, environment):
    return json.loads(subprocess.check_output(arguments, cwd=ROOT, env=environment,
                                              text=True, timeout=900))


def receipt_contract(receipt, qualification=None):
    """Decode retained receipt layouts without changing their bindings."""
    require(receipt.get('passed') is True and type(receipt.get('exit_code')) is int
            and receipt['exit_code'] == 0, 'Selected route did not pass with a clean exit')
    composed = receipt.get('kind') == 'ys3-composed-native-route'
    if 'cut_policy' in receipt or composed:
        if composed:
            require('cut_policy' not in receipt
                    and all(receipt.get(k) is True for k in
                            ('explicit_quit', 'natural_quit', 'child_stopped')),
                    'Selected composed route did not close naturally')
        else:
            require(receipt['cut_policy'] == 'explicit-milestones'
                    and all(receipt.get(k) is True for k in
                            ('explicit_manifest_quit', 'natural_quit', 'child_stopped')),
                    'Selected sparse scenario did not close naturally at explicit milestones')
        require(receipt.get('reference') is False
                and type(receipt.get('native')) is int and receipt['native'] > 0
                and type(receipt.get('interpreted')) is int and receipt['interpreted'] == 0,
                'Selected sparse scenario is not native execution')
        require(type(qualification) is dict and qualification.get('native_qualified') is True,
                'Sparse scenario requires its native qualification')
        package = receipt.get('package_after')
        require(type(package) is dict and bool(package)
                and receipt.get('package_before') == package
                and qualification.get('current_package') == package,
                'Sparse scenario package differs from its qualification')
        identity = qualification.get('tool')
        require(type(identity) is dict, 'Missing qualified toolkit identity')
        if set(identity) == {'revision', 'runtime_abi', 'shared_source_identity', 'tracked_source_clean'}:
            require(identity['tracked_source_clean'] is True
                    and type(identity['runtime_abi']) is int and identity['runtime_abi'] > 0,
                    'Invalid qualified toolkit verification')
            source = identity['shared_source_identity']
            require(type(source) is dict and identity['revision'] == source.get('revision'),
                    'Qualified toolkit revisions disagree')
        else:
            source = identity
        require(set(source) == {'revision', 'source_sha256', 'source_files'}
                and type(source['revision']) is str and re.fullmatch('[0-9a-f]{40}', source['revision'])
                and type(source['source_sha256']) is str and re.fullmatch('[0-9a-f]{64}', source['source_sha256'])
                and type(source['source_files']) is int and source['source_files'] > 0,
                'Invalid qualified toolkit source identity')
        def scenario_artifact(name):
            path = receipt.get(name)
            require(type(path) is str and bool(path) and '\0' not in path,
                    'Invalid sparse scenario artifact: ' + name)
            inputs = receipt.get('input_bindings')
            require(type(inputs) is dict, 'Missing sparse scenario input bindings')
            digest = inputs.get(path)
            require(type(digest) is str and re.fullmatch('[0-9a-f]{64}', digest),
                    'Missing sparse scenario artifact digest: ' + name)
            return path, digest
        return (scenario_artifact('project_descriptor'), scenario_artifact('project_build_receipt'),
                identity, package)
    if receipt.get('kind') == 'ys3-reset-extension-replay':
        require(receipt.get('child_stopped') is True and receipt.get('natural_quit') is True,
                'Selected extension did not close naturally')
        def artifact(name):
            entry = receipt[name]
            require(type(entry) is dict and set(entry) == {'path', 'sha256'},
                    'Unexpected extension artifact binding: ' + name)
            require(type(entry['path']) is str and bool(entry['path']) and '\0' not in entry['path'],
                    'Invalid extension artifact path: ' + name)
            require(type(entry['sha256']) is str and re.fullmatch('[0-9a-f]{64}', entry['sha256']),
                    'Invalid extension artifact digest: ' + name)
            return entry['path'], entry['sha256']
        descriptor, built = artifact('project_descriptor'), artifact('project_build_receipt')
        require(receipt['tool_identity_before'] == receipt['tool_identity_after'],
                'Qualified extension toolkit changed')
        require(receipt['package_before'] == receipt['package_after'],
                'Qualified extension package changed')
        return descriptor, built, receipt['tool_identity_after'], receipt['package_after']
    return ((receipt['project_descriptor'], receipt['project_descriptor_sha256']),
            (str(Path(receipt['project_build']) / 'build-receipt.json'),
             receipt['project_build_receipt_sha256']),
            receipt['tool_identity'], receipt['desktop_contract']['package_after'])


def tree_members(directory):
    directory = Path(directory)
    require(directory.is_dir() and not directory.is_symlink() and not directory.is_junction(),
            'Verification tree is missing or linked')
    rows = []
    for path in directory.rglob('*'):
        if '__pycache__' in path.parts:
            continue
        require(not path.is_symlink() and not path.is_junction(), 'Linked verification input')
        rows.append([path.relative_to(directory).as_posix(), path.is_dir()])
    return sorted(rows)


def recheck_inputs(snapshot):
    for path, digest in snapshot['raw_bindings'].items():
        require(sha(path) == digest, 'Verified input changed before launch: ' + path)
    for directory, members in snapshot['trees'].items():
        require(tree_members(directory) == members, 'Verified artifact membership changed: ' + directory)


def verified_launch(tool, descriptor, binary, selected, environment, presentation=None):
    """Use one official verification object for binding and command derivation."""
    code = '''import json,sys
from pathlib import Path
sys.path[:0]=[sys.argv[1],sys.argv[2]]
from scripts.verify_tool import verify as verify_tool
from scripts.play_local import sha,tree_members
from pcerecomp import project
tool,descriptor,binary=map(Path,sys.argv[2:5])
expected=json.loads(sys.argv[5])
presentation=json.loads(sys.argv[6])
save_contract=sys.argv[7]
actual=verify_tool(tool,expected['revision'],expected['runtime_abi'])
p=project.verify(descriptor)
actual['shared_source_identity']=p['tool_identity']
if actual!=expected:raise ValueError('Selected clean toolkit identity differs from its qualification')
command=project.command_for(p,binary)
# Launcher display/input options use the toolkit's own validator (desktop package verified by the caller).
# Reward boosts are the consumer title adapter's settings, not display options (toolkit title adapters).
boost={k:presentation.pop(k) for k in ('exp_boost','gold_boost') if k in presentation}
# Hotkeys (toolkit #148 part 2): older toolkits refuse the keys and the profile's hotkeys object, so drop both there.
import inspect
if presentation and 'quick_state_dir' not in inspect.getsource(project._presentation_args):
 for k in ('quick_state_dir','screenshot_dir','fast_forward_speed'):presentation.pop(k,None)
 if presentation.get('input_profile'):
  source=Path(presentation['input_profile']);profile=json.loads(source.read_text(encoding='utf-8'))
  if 'hotkeys' in profile:
   profile.pop('hotkeys');plain=source.with_name(source.stem+'.no-hotkeys.json');plain.write_text(json.dumps(profile),encoding='utf-8')
   presentation['input_profile']=str(plain)
# VSync / display-paced presents (toolkit #154): older toolkits refuse the keys, so drop them there.
if presentation and 'present_rate' not in inspect.getsource(project._presentation_args):
 for k in ('vsync','present_rate'):presentation.pop(k,None)
# In-game menu (toolkit #172): older toolkits refuse menu_settings and the profile's menu hotkey, so drop both there.
if presentation and presentation.get('input_profile') and 'menu_settings' not in inspect.getsource(project._presentation_args):
 source=Path(presentation['input_profile']);profile=json.loads(source.read_text(encoding='utf-8'))
 hot=profile.get('hotkeys',{})
 if any(type(v) is dict and 'menu' in v for v in hot.values()):
  for v in hot.values():
   if type(v) is dict:v.pop('menu',None)
  plain=source.with_name(source.stem+'.no-menu.json');plain.write_text(json.dumps(profile),encoding='utf-8')
  presentation['input_profile']=str(plain)
# The host requires a menu hotkey with menu_settings.
if presentation and 'menu_settings' in presentation:
 hot=json.loads(Path(presentation['input_profile']).read_text(encoding='utf-8')).get('hotkeys',{}) if presentation.get('input_profile') else {}
 if 'menu_settings' not in inspect.getsource(project._presentation_args) or not any('menu' in v for v in hot.values() if type(v) is dict):presentation.pop('menu_settings')
command+=project._presentation_args({'desktop':True},presentation,renderer=p['config'].get('port_renderer',False)) if presentation else []
if any(v!=1 for v in boost.values()) and 'title_adapter' in p['config']:   # builds without the adapter ignore boosts
 title=project._title_options(p,'enhanced',{'exp':boost.get('exp_boost',1),'gold':boost.get('gold_boost',1)})
 command+=['--title-mode',title['mode'],'--title-settings',title['canonical']]
raw={str(path):p['identities'][name] for name,path in p['files'].items()}
raw[str(descriptor)]=p['descriptor_sha256']
directories=[tool/name for name in ('runtime','pcerecomp','cmake','scripts') if (tool/name).is_dir()]
directories.append(Path(p['files']['module_source']).parent)
trees={str(path):tree_members(path) for path in directories}
for directory in directories[:-1]:
 for path in directory.rglob('*'):
  if path.is_file() and '__pycache__' not in path.parts and path.suffix in ('.py','.cpp','.hpp','.h','.cmake'):raw[str(path)]=sha(path)
raw[str(tool/'CMakeLists.txt')]=sha(tool/'CMakeLists.txt')
if project.source_identity(tool)!=p['tool_identity']:raise ValueError('Toolkit changed during command derivation')
if verify_tool(tool,expected['revision'],expected['runtime_abi'])!={k:v for k,v in actual.items() if k!='shared_source_identity'}:raise ValueError('Toolkit verification changed')
print(json.dumps(dict(tool=actual,verification=dict(schema=1,verified=True,**project._binding(p)),command=command,raw_bindings=raw,trees=trees,save_identity=project.save_identity(p,save_contract))))
'''
    with tempfile.TemporaryDirectory(prefix='ys3-launch-source-') as prefix:
        require(not any(Path(prefix).iterdir()), 'Source-only import prefix must start empty')
        return shared([sys.executable, '-I', '-B', '-X', 'pycache_prefix=' + prefix,
                       '-c', code, str(ROOT), str(tool), str(descriptor), str(binary),
                       json.dumps(selected), json.dumps(presentation or {}), SAVE_CONTRACT], environment)


PRESENTATION_KEYS = {'mode', 'filter', 'shader', 'fullscreen', 'scale', 'input_profile', 'softness', 'persistence',
                     'scanline', 'mask', 'grid', 'vignette', 'brightness', 'saturation', 'dedither', 'port_view',
                     'exp_boost', 'gold_boost', 'quick_state_dir', 'screenshot_dir', 'fast_forward_speed', 'hd', 'smooth',
                     'vsync', 'present_rate'}
# HD frame & HUD (renderer/ys3_hd.hpp): the private art pack the renderer loads.
HD_PACK = ROOT / '.local/hd-art/ys3-hd.pack'


def hd_environment(presentation, declared=None):
    """Turn the launcher's 'hd' and 'smooth' switches into renderer input; return (presentation, extra environment).

    Both need the widescreen view; HD also needs the private art pack. The renderer applies dedither itself before
    it scales 4x (the display shader cannot see one-pixel dithering after that), so the shader's is turned off.
    `declared`: the build's declared renderer settings (toolkit #155). With them the switches become port_settings
    and the pack a port_file; builds before #155 read environment variables instead.
    """
    presentation = dict(presentation or {})
    view = presentation.get('port_view') not in (None, 'guest')
    smooth = bool(presentation.pop('smooth', False)) and view
    hd = bool(presentation.pop('hd', False))
    if hd and not view:
        print('HD frame & HUD needs the widescreen view; using the original picture.', file=sys.stderr)
        hd = False
    if hd and not HD_PACK.is_file():
        print('HD art pack not found; using the original frame and HUD.', file=sys.stderr)
        hd = False
    dedither = int(presentation.get('dedither', 0))
    if hd and 'dedither' in presentation:
        presentation['dedither'] = 0
    if declared is not None:
        if view:
            # Every declared setting is passed explicitly, so the in-game menu (#172) starts from the launcher's
            # choices: boosts and the refresh choice as menu indexes, the art pack whenever it exists so HD can be
            # switched on in game.
            boost = lambda key: BOOSTS.index(presentation.get(key, 1)) if presentation.get(key, 1) in BOOSTS else 0
            values = (('smooth', int(smooth)), ('hd', int(hd)), ('dedither', dedither),
                      ('exp_boost', boost('exp_boost')), ('gold_boost', boost('gold_boost')),
                      ('present_rate', int(presentation.get('present_rate') == 'display')))
            presentation['port_settings'] = {k: v for k, v in values if k in declared}
            if HD_PACK.is_file():
                presentation['port_files'] = {'hd_pack': str(HD_PACK)}
        return presentation, {}
    extra = {}
    if hd:
        extra.update(YS3_HD=str(HD_PACK), YS3_HD_DEDITHER=str(dedither))
    if smooth:
        extra['YS3_SMOOTH'] = '1'
    return presentation, extra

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


def load_settings(path):
    """Launcher settings: {"schema": 1, "presentation": {...}}; unknown keys are refused."""
    value = load(path, size_limit=64 * 1024)
    require(type(value) is dict and value.get('schema') == 1 and set(value) <= {'schema', 'presentation'},
            'Unknown launcher settings layout')
    presentation = value.get('presentation', {})
    require(type(presentation) is dict and set(presentation) <= PRESENTATION_KEYS, 'Unknown presentation option')
    if 'input_profile' in presentation:
        profile = Path(presentation['input_profile'])
        require(profile.is_absolute() and profile.is_file(), 'Input profile must be an existing absolute file')
    return presentation


PLAN_CACHE = ROOT / '.local/launcher/verified-plan.json'
# Documented save-layout contract: the unmodified original Ys III backup-memory format.
# Change this text (and therefore its digest) whenever a mod changes how saves are interpreted.
SAVE_CONTRACT_TEXT = 'ys3recomp vanilla save layout v1: original Ys III (USA) System Card backup memory, no mods'
SAVE_CONTRACT = hashlib.sha256(SAVE_CONTRACT_TEXT.encode()).hexdigest()
SAVE_BACKUPS = 10


def cached_launch(key, compute):
    """Reuse a fully verified launch plan only while every bound byte is unchanged.

    The first launch runs the complete official verification (`compute`). Later launches
    re-hash every raw input the plan bound (all observation-history members, descriptor,
    module, toolkit sources) plus the generated-source tree membership; any change, or a
    different selection/settings key, forces the full verification again.
    """
    try:
        cached = json.loads(PLAN_CACHE.read_text(encoding='utf-8'))
        if cached.get('schema') == 1 and cached.get('key') == key:
            recheck_inputs(cached['plan'])
            return cached['plan'], True
    except (OSError, ValueError, KeyError, TypeError):
        pass
    plan = compute()
    PLAN_CACHE.parent.mkdir(parents=True, exist_ok=True)
    temporary = PLAN_CACHE.with_suffix('.tmp')
    temporary.write_text(json.dumps(dict(schema=1, key=key, plan=plan)), encoding='utf-8')
    os.replace(temporary, PLAN_CACHE)
    return plan, False


def prepare(presentation=None):
    config = load(SELECTION)
    config_digest = sha(SELECTION)
    require(config.get('schema') == 1, 'Unknown private launcher selection schema')
    qualification_digest = config['qualification']['digest']
    qfile = bound(**config['qualification'])
    qualification = load(qfile)
    require(qualification.get('result') == 'pass' or qualification.get('passed') is True,
            'Selected qualification did not pass')
    graph = qualification['evidence_sha256']
    receipt_path = bound(**config['replay_receipt'], graph=graph)
    receipt = load_replay_receipt(receipt_path)
    descriptor_binding, build_binding, selected, qualified_package = receipt_contract(receipt, qualification)
    descriptor = bound(*descriptor_binding, graph=graph)
    built_path = bound(*build_binding, graph=graph)
    built = load(built_path)
    config = tomllib.loads(descriptor.read_text(encoding='utf-8'))
    tool = (descriptor.parent / config['tool']['path']).resolve(strict=True)
    if presentation and 'port_view' in presentation and 'port_renderer' not in config:
        # Builds qualified before the widescreen renderer cannot present a port view: play the original picture.
        presentation = {k: v for k, v in presentation.items() if k != 'port_view'}
        print('This build has no widescreen renderer yet; using the original picture.', file=sys.stderr)
    presentation, hd_extra = hd_environment(presentation, (config.get('port_renderer') or {}).get('settings'))
    presentation = presentation or None
    if 'cut_policy' in receipt or receipt.get('kind') == 'ys3-composed-native-route':
        source = selected.get('shared_source_identity', selected)
        expected = dict(revision=source['revision'], runtime_abi=config['tool']['runtime_abi'],
                        shared_source_identity=source, tracked_source_clean=True)
        require(set(selected) == set(source) or selected == expected,
                'Qualified toolkit differs from the bound descriptor ABI')
        selected = expected
    environment = dict(os.environ, PYTHONPATH=str(tool), PYTHONSAFEPATH='1', PYTHONDONTWRITEBYTECODE='1')
    profile = (presentation or {}).get('input_profile')
    key = hashlib.sha256(json.dumps(dict(selection=config_digest, presentation=presentation or {},
        input_profile=sha(profile) if profile else None, launcher=sha(Path(__file__))), sort_keys=True).encode()).hexdigest()
    plan, reused = cached_launch(key, lambda: verified_launch(tool, descriptor, Path(built['binary']), selected, environment, presentation))
    require(plan['tool'] == selected, 'Selected clean toolkit identity differs from its qualified receipt')
    validate_project_binding(built, plan['verification'])
    package = verify_package(built, built['binary'])
    require(package == qualified_package, 'Qualified desktop package changed')
    for name, digest in package['output_files'].items():
        bound(Path(package['binary']).parent / name, digest, graph)
    command = plan['command']
    require(command.count('--wall-seconds') == 1, 'Unexpected shared manual host wall-limit contract')
    position = command.index('--wall-seconds')
    del command[position:position + 2]
    forbidden = {'--dev-port', '--dev-start-paused', '--dev-memory-write', '--code-capture',
                 '--capture-limit', '--code-capture-start-frame', '--audio-out', '--audio-frames',
                 '--frame-out', '--window-capture', '--hidden', '--unthrottled'}
    require(not any(str(value).split('=', 1)[0] in forbidden for value in command),
            'Manual command unexpectedly requests development controls or output captures')
    module = (descriptor.parent / config['module']['source']['path']).resolve(strict=True)
    require(module.is_file(), 'Selected generated native module is missing')
    environment, isolation = packaged_environment(package['binary'], environment)
    environment.update(hd_extra)
    isolation['hd'] = hd_extra
    bound(qfile, qualification_digest)
    bound(receipt_path, qualification['evidence_sha256'][str(receipt_path)])
    bound(descriptor, descriptor_binding[1], graph)
    bound(built_path, build_binding[1], graph)
    recheck_inputs(plan)
    require(verify_package(built, built['binary']) == package,
            'Verified desktop package changed before launch')
    return selected, module, package, command, environment, isolation, dict(identity=plan.get('save_identity'), tool=str(tool))


def run_with_saves(command, cwd, environment, session, save_dir, namespace, save, record):
    """Run inside a toolkit BRAM session; publish the save only after a clean, orderly exit.

    A new slot starts from the toolkit's formatted first-run seed. The previous save envelope is
    copied to save_dir/backups/<timestamp>/ before a new one is published (last SAVE_BACKUPS kept).
    """
    import shutil
    if str(save['tool']) not in sys.path:
        sys.path.insert(0, save['tool'])
    from pcerecomp.saves import BramSession
    save_dir = Path(save_dir).resolve(strict=True)
    require(save_dir.is_dir(), 'Save folder must be an existing directory')
    with BramSession(save_dir, namespace, save['identity'], initial_bram='formatted') as bram:
        extra = (['--bram', str(bram.seed_path)] if bram.seed_path is not None else []) + ['--bram-out', str(bram.output_path)]
        with (session / 'stdout.log').open('xb') as out, (session / 'stderr.log').open('xb') as err:
            result = subprocess.run(command + extra, cwd=cwd, env=environment, stdout=out, stderr=err)
        record['save'] = dict(namespace=namespace, seed=str(bram.seed_path) if bram.seed_path else None, committed=False)
        if result.returncode == 0 and Path(bram.output_path).is_file():
            envelope = Path(bram.save_path)
            if envelope.is_file():
                backup = save_dir / 'backups' / session.name
                backup.mkdir(parents=True, exist_ok=False)
                shutil.copy2(envelope, backup / envelope.name)
                older = sorted((save_dir / 'backups').iterdir())
                for stale in older[:-SAVE_BACKUPS]:
                    shutil.rmtree(stale)
            record['save'].update(committed=True, metadata=bram.commit())
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--info', action='store_true', help='verify readiness and print paths without launching')
    mode.add_argument('--native-files', action='store_true', help='open the qualified generated-source folder')
    parser.add_argument('--settings', type=Path, help='launcher settings JSON (display/input options only)')
    parser.add_argument('--save-dir', type=Path, help='existing folder for persistent in-game saves (toolkit BRAM session)')
    parser.add_argument('--save-namespace', default='player-one', help='save slot name inside --save-dir')
    args = parser.parse_args()
    try:
        presentation = load_settings(args.settings) if args.settings else None
        if presentation is not None and not args.info and not args.native_files:
            # Choices made in the in-game menu last time (toolkit #172), saved beside the launcher's settings.
            menu_file = args.settings.resolve().parent / 'menu-settings.json'
            presentation = merge_menu(presentation, menu_file, menu_file.with_name('menu-base.json'))
            presentation['menu_settings'] = str(menu_file)
        selected, module, package, command, environment, isolation, save = prepare(presentation)
        print('Selected native runtime ABI:', selected['runtime_abi'])
        print('Native source folder:', module.parent)
        print('Executable:', package['binary'])
        print('Controls: Arrows move; Z = I; X = II; Shift = Select; Enter = Run;')
        print('          Space = Pause; F11 = Fullscreen; Esc = Exit.')
        print('Controller: D-pad/left stick = Move; A/Cross = Jump; B/Circle = Attack;')
        print('            Back/Select = Command menu; Start = Run. Connect before or during play.')
        print('            Keep the game window focused to receive controller input.')
        print('Guest saves are volatile; closing the game discards this session\'s save changes.')
        print('Direct manual host: visible, paced; guest step/tick limits remain; no 10-minute wall timeout.')
        if args.info:
            print('Readiness verified. No game or folder was opened.')
            return 0
        if args.native_files:
            os.startfile(module.parent)
            return 0
        session = ROOT / '.local/play-sessions' / (datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%SZ-') + uuid.uuid4().hex[:8])
        cwd = session / 'cwd'
        cwd.mkdir(parents=True, exist_ok=False)
        print('Private session logs:', session)
        record = {'kind': 'direct-manual-host', 'shared_project_run_used': False,
                  'tool': selected, 'command': command, 'package': package, 'environment': isolation,
                  'presentation': presentation or {},
                  'guest_saves': 'volatile', 'working_directory_initially_empty': not any(cwd.iterdir())}
        if args.save_dir:
            record['guest_saves'] = 'persistent'
            result = run_with_saves(command, cwd, environment, session, args.save_dir, args.save_namespace, save, record)
        else:
            with (session / 'stdout.log').open('xb') as out, (session / 'stderr.log').open('xb') as err:
                result = subprocess.run(command, cwd=cwd, env=environment, stdout=out, stderr=err)
        record['exit_code'] = result.returncode
        (session / 'session.json').write_text(json.dumps(record, indent=2) + '\n', encoding='utf-8')
        return result.returncode
    except (OSError, ValueError, KeyError, TypeError, subprocess.SubprocessError) as error:
        print('Preparation required:', error, file=sys.stderr)
        print('See docs/DEVELOPMENT.md for the qualified local build/input setup. Nothing was downloaded or built.', file=sys.stderr)
        return 1


if __name__ == '__main__':
    raise SystemExit(main())
