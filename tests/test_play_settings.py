"""Launcher settings and verified-plan cache for scripts/play_local.py (synthetic, no game inputs)."""
import json
import os
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from scripts import play_local


class LauncherSettingsTests(unittest.TestCase):
    def write(self, directory, value):
        path = Path(directory) / 'settings.json'
        path.write_text(json.dumps(value), encoding='utf-8')
        return path

    def test_known_presentation_keys_pass_through(self):
        with tempfile.TemporaryDirectory() as d:
            profile = Path(d) / 'input.json'
            profile.write_text('{}', encoding='utf-8')
            value = {'schema': 1, 'presentation': {'mode': 'square', 'shader': 'crt', 'scanline': 40, 'dedither': 100, 'port_view': '16:9', 'exp_boost': 4, 'gold_boost': 2,
                                                   'hd': True, 'input_profile': str(profile.resolve())}}
            self.assertEqual(play_local.load_settings(self.write(d, value)), value['presentation'])

    def test_hd_moves_dedither_to_the_renderer_and_needs_view_and_pack(self):
        with tempfile.TemporaryDirectory() as d:
            pack = Path(d) / 'ys3-hd.pack'
            pack.write_bytes(b'YS3HD001')
            with mock.patch.object(play_local, 'HD_PACK', pack):
                presentation, extra = play_local.hd_environment({'hd': True, 'port_view': '16:9', 'dedither': 60})
                self.assertEqual(presentation, {'port_view': '16:9', 'dedither': 0})
                self.assertEqual(extra, {'YS3_HD': str(pack), 'YS3_HD_DEDITHER': '60'})
                self.assertEqual(play_local.hd_environment({'hd': True}), ({}, {}))
                self.assertEqual(play_local.hd_environment({'hd': False, 'port_view': 'auto'}), ({'port_view': 'auto'}, {}))
            with mock.patch.object(play_local, 'HD_PACK', Path(d) / 'missing.pack'):
                self.assertEqual(play_local.hd_environment({'hd': True, 'port_view': 'auto'}), ({'port_view': 'auto'}, {}))

    def test_declared_settings_replace_environment_variables(self):
        declared = {'hd': {}, 'dedither': {}, 'smooth': {}}
        with tempfile.TemporaryDirectory() as d:
            pack = Path(d) / 'ys3-hd.pack'
            pack.write_bytes(b'YS3HD001')
            with mock.patch.object(play_local, 'HD_PACK', pack):
                presentation, extra = play_local.hd_environment(
                    {'hd': True, 'smooth': True, 'port_view': 'auto', 'dedither': 70, 'present_rate': 'display'}, declared)
                self.assertEqual(extra, {})
                self.assertEqual(presentation, {'port_view': 'auto', 'dedither': 0, 'present_rate': 'display',
                                                'port_settings': {'smooth': 1, 'hd': 1, 'dedither': 70},
                                                'port_files': {'hd_pack': str(pack)}})
                # HD off still passes the pack, so the in-game menu can switch HD on.
                presentation, _ = play_local.hd_environment({'hd': False, 'smooth': False, 'port_view': '16:9'}, declared)
                self.assertEqual(presentation, {'port_view': '16:9', 'port_settings': {'smooth': 0, 'hd': 0, 'dedither': 0},
                                                'port_files': {'hd_pack': str(pack)}})
                self.assertEqual(play_local.hd_environment({'hd': True, 'smooth': True}, declared), ({}, {}))

    def test_menu_settings_are_passed_as_indexes(self):
        declared = {k: {} for k in ('hd', 'dedither', 'smooth', 'exp_boost', 'gold_boost', 'present_rate')}
        with mock.patch.object(play_local, 'HD_PACK', Path(tempfile.gettempdir()) / 'no-such.pack'):
            presentation, _ = play_local.hd_environment(
                {'port_view': '16:9', 'exp_boost': 8, 'gold_boost': 1, 'present_rate': 'display'}, declared)
        self.assertEqual(presentation['port_settings'],
                         {'smooth': 0, 'hd': 0, 'dedither': 0, 'exp_boost': 3, 'gold_boost': 0, 'present_rate': 1})

    def test_menu_choices_merge_key_by_key_whichever_changed_last(self):
        with tempfile.TemporaryDirectory() as d:
            menu, base = Path(d) / 'menu-settings.json', Path(d) / 'menu-base.json'
            launcher = {'port_view': '16:9', 'hd': True, 'exp_boost': 1, 'shader': 'sharp'}
            # First launch: nothing saved from the menu yet.
            self.assertEqual(play_local.merge_menu(launcher, menu, base), launcher)
            # In game: HD off, EXP 4x, widescreen off, shader off.
            menu.write_text(json.dumps({'schema': 1, 'port_settings': {'hd': 0, 'exp_boost': 2, 'smooth': 1},
                                        'presentation': {'port_view': 'guest', 'shader': 'off', 'fullscreen': False}}))
            merged = play_local.merge_menu(launcher, menu, base)
            self.assertEqual(merged, {'hd': False, 'exp_boost': 4, 'smooth': True, 'fullscreen': False})
            # Then EXP changed in the launcher: the launcher wins for that key only, and the menu forgets it.
            launcher2 = dict(launcher, exp_boost=16)
            merged = play_local.merge_menu(launcher2, menu, base)
            self.assertEqual(merged['exp_boost'], 16)
            self.assertFalse(merged['hd'])
            self.assertNotIn('exp_boost', json.loads(menu.read_text())['port_settings'])
            # And the older menu choice does not come back on the launch after.
            self.assertEqual(play_local.merge_menu(launcher2, menu, base)['exp_boost'], 16)

    def test_smooth_scrolling_needs_the_widescreen_view(self):
        with mock.patch.object(play_local, 'HD_PACK', Path(tempfile.gettempdir()) / 'no-such.pack'):
            self.assertEqual(play_local.hd_environment({'smooth': True, 'port_view': '16:9'}), ({'port_view': '16:9'}, {'YS3_SMOOTH': '1'}))
            self.assertEqual(play_local.hd_environment({'smooth': True}), ({}, {}))
            self.assertEqual(play_local.hd_environment({'smooth': False, 'port_view': 'auto'}), ({'port_view': 'auto'}, {}))

    def test_unknown_keys_and_layouts_are_refused(self):
        with tempfile.TemporaryDirectory() as d:
            for bad in ({'schema': 2}, {'schema': 1, 'extra': 1}, {'schema': 1, 'presentation': {'dev_port': 1}},
                        {'schema': 1, 'presentation': {'input_profile': 'relative.json'}}):
                with self.assertRaises(ValueError):
                    play_local.load_settings(self.write(d, bad))


class VerifiedPlanCacheTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        root = Path(self.temp.name)
        self.bound = root / 'bound.bin'
        self.bound.write_bytes(b'original')
        self.plan = {'command': ['game.exe'], 'raw_bindings': {str(self.bound): play_local.sha(self.bound)}, 'trees': {}}
        self.patch = mock.patch.object(play_local, 'PLAN_CACHE', root / 'cache' / 'plan.json')
        self.patch.start()
        self.calls = 0

    def tearDown(self):
        self.patch.stop()
        self.temp.cleanup()

    def compute(self):
        self.calls += 1
        return self.plan

    def test_first_call_verifies_then_unchanged_inputs_reuse(self):
        self.assertEqual(play_local.cached_launch('k', self.compute), (self.plan, False))
        self.assertEqual(play_local.cached_launch('k', self.compute), (self.plan, True))
        self.assertEqual(self.calls, 1)

    def test_changed_byte_or_key_forces_full_verification(self):
        play_local.cached_launch('k', self.compute)
        self.bound.write_bytes(b'tampered')
        _, reused = play_local.cached_launch('k', self.compute)
        self.assertFalse(reused)
        self.assertEqual(self.calls, 2)
        _, reused = play_local.cached_launch('other', self.compute)
        self.assertFalse(reused)
        self.assertEqual(self.calls, 3)




class PersistentSaveTests(unittest.TestCase):
    """run_with_saves with a fake host: publish only after a clean exit; reuse; back up the previous save."""

    FAKE = ("import sys;a=sys.argv;o=a[a.index('--bram-out')+1];"
            "s=open(a[a.index('--bram')+1],'rb').read() if '--bram' in a else bytes(2048);"
            "open(o,'wb').write(bytes([s[0]^1])+s[1:]);sys.exit(int(a[1]))")

    def setUp(self):
        root = Path(__file__).resolve().parents[1]
        self.tool = root / json.loads((root / 'toolchain.json').read_text(encoding='utf-8'))['tool']['checkout']
        if not (self.tool / 'pcerecomp/saves.py').is_file():
            self.skipTest('The pinned upstream checkout is required for BramSession')
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        (self.root / 'saves').mkdir()
        self.save = {'identity': 'a' * 64, 'tool': str(self.tool)}
        self.runs = 0

    def tearDown(self):
        self.temp.cleanup()

    def run_game(self, code):
        self.runs += 1
        session = self.root / f'session{self.runs}'
        (session / 'cwd').mkdir(parents=True)
        record = {}
        result = play_local.run_with_saves([sys.executable, '-c', self.FAKE, str(code)], session / 'cwd', dict(os.environ),
                                           session, self.root / 'saves', 'player-one', self.save, record)
        return result.returncode, record['save']

    def test_clean_exit_publishes_and_next_run_reuses_with_backup(self):
        code, first = self.run_game(0)
        self.assertEqual((code, first['committed'], first['metadata']['seed_origin']), (0, True, 'formatted'))
        code, second = self.run_game(0)
        self.assertEqual(second['metadata']['seed_origin'], 'saved')
        self.assertEqual(second['metadata']['previous_payload_sha256'], first['metadata']['payload_sha256'])
        self.assertEqual(len(list((self.root / 'saves' / 'backups').iterdir())), 1)

    def test_failed_exit_never_publishes(self):
        code, record = self.run_game(3)
        self.assertEqual((code, record['committed']), (3, False))
        self.assertFalse((self.root / 'saves' / 'player-one.bram.json').exists())


class PlaytestModeTests(unittest.TestCase):
    """Owner playtest mode (toolkit #197): local only, off unless diagnostics/on.txt exists."""

    def setUp(self):
        from scripts import launch_settings
        self.ls = launch_settings
        self.tmp = Path(tempfile.mkdtemp())
        self.profile = self.tmp / 'input.json'
        self.profile.write_text(json.dumps({'format': 'pce-desktop-input-1', 'schema': 1,
                                            'slots': [{'port': 0, 'keyboard': {'i': ['Z'], 'ii': ['X']}}],
                                            'hotkeys': {'keyboard': {'menu': ['Escape']}}}), encoding='utf-8')

    def test_off_without_switch_file(self):
        p = {'input_profile': str(self.profile)}
        self.assertIsNone(self.ls.playtest(p, self.tmp, 'T'))
        self.assertEqual(p, {'input_profile': str(self.profile)})

    def test_on_sets_keys_and_binds_b_in_a_copy(self):
        (self.tmp / 'diagnostics').mkdir()
        (self.tmp / 'diagnostics' / 'on.txt').write_text('', encoding='utf-8')
        p = {'input_profile': str(self.profile)}
        self.assertEqual(self.ls.playtest(p, self.tmp, 'T'), self.tmp / 'diagnostics')
        self.assertTrue(Path(p['marks_dir']).is_dir())
        self.assertEqual(Path(p['residual_log']).name, 'residual-T.json')
        self.assertEqual(p['mark_watch'], list(self.ls.MARK_WATCH))
        copy = json.loads(Path(p['input_profile']).read_text(encoding='utf-8'))
        self.assertEqual(copy['hotkeys']['keyboard']['mark'], ['B'])
        self.assertEqual(copy['hotkeys']['keyboard']['menu'], ['Escape'])
        self.assertNotIn('mark', json.loads(self.profile.read_text(encoding='utf-8'))['hotkeys']['keyboard'])

    def test_b_already_bound_is_left_alone(self):
        (self.tmp / 'diagnostics').mkdir()
        (self.tmp / 'diagnostics' / 'on.txt').write_text('', encoding='utf-8')
        profile = json.loads(self.profile.read_text(encoding='utf-8'))
        profile['slots'][0]['keyboard']['select'] = ['B']
        self.profile.write_text(json.dumps(profile), encoding='utf-8')
        p = {'input_profile': str(self.profile)}
        self.ls.playtest(p, self.tmp, 'T')
        self.assertEqual(p['input_profile'], str(self.profile))
        self.assertIn('marks_dir', p)


if __name__ == '__main__':
    unittest.main()
