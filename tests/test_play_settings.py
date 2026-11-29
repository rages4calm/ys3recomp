"""Launcher settings and verified-plan cache for scripts/play_local.py (synthetic, no game inputs)."""
import json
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
            value = {'schema': 1, 'presentation': {'mode': 'square', 'shader': 'crt', 'scanline': 40,
                                                   'input_profile': str(profile.resolve())}}
            self.assertEqual(play_local.load_settings(self.write(d, value)), value['presentation'])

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


if __name__ == '__main__':
    unittest.main()
