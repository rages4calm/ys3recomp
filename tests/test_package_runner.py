"""The private package runner's launcher-settings mapping (synthetic manifest, no game files)."""
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from scripts import package_runner as runner

DECLARED = {name: {'min': 0, 'max': hi, 'default': d} for name, hi, d in
            (('hd', 1, 1), ('smooth', 1, 1), ('dedither', 100, 0), ('present_rate', 1, 0), ('exp_boost', 4, 0), ('gold_boost', 4, 0))}


class PackageRunnerTests(unittest.TestCase):
    def manifest(self, pack):
        return {'titles': {'4,1': ['--title-mode', 'enhanced', '--title-settings', 'exp=4,gold=1']}, 'declared': DECLARED,
                'port_menu': 'MENU', 'hd_pack': pack}

    def test_widescreen_hd_and_boost(self):
        with tempfile.TemporaryDirectory() as d:
            (Path(d) / 'ys3-hd.pack').write_bytes(b'YS3HD001')
            with mock.patch.object(runner, 'ROOT', Path(d)):
                args = runner.arguments(self.manifest('ys3-hd.pack'), {'port_view': '16:9', 'hd': True, 'smooth': True,
                                                                         'dedither': 75, 'present_rate': 'display', 'shader': 'sharp',
                                                                         'exp_boost': 4})
        self.assertEqual(args[:4], ['--title-mode', 'enhanced', '--title-settings', 'exp=4,gold=1'])
        self.assertIn('dedither=75', args)
        self.assertIn('exp_boost=2', args)
        self.assertIn('hd=1', args)
        self.assertIn('present_rate=1', args)
        self.assertEqual(args[args.index('--shader-dedither') + 1], '0')     # the renderer dedithers, not the shader
        self.assertEqual(args[args.index('--present-rate') + 1], 'display')
        self.assertIn('--port-menu', args)

    def test_original_picture_and_no_boost(self):
        with tempfile.TemporaryDirectory() as d, mock.patch.object(runner, 'ROOT', Path(d)):
            args = runner.arguments(self.manifest(None), {'hd': True, 'smooth': True, 'present_rate': 'display'})
        self.assertEqual(args[:4], ['--title-mode', 'pristine', '--title-settings', 'exp=1,gold=1'])
        self.assertNotIn('--port-view', args)
        self.assertNotIn('--present-rate', args)    # display-paced presents need a port view

    def test_playtest_flags_only_when_the_build_supports_them(self):
        with tempfile.TemporaryDirectory() as d:
            marks = Path(d) / 'marks'
            marks.mkdir()
            p = {'marks_dir': str(marks), 'residual_log': str(Path(d) / 'residual.json'), 'mark_watch': [0x1F007C, 0x1F0D18]}
            with mock.patch.object(runner, 'ROOT', Path(d)):
                old = runner.arguments(self.manifest(None), dict(p))
                new = runner.arguments(dict(self.manifest(None), playtest=True), dict(p))
        self.assertNotIn('--marks-dir', old)
        self.assertEqual(new[new.index('--marks-dir') + 1], str(marks.resolve()))
        self.assertIn('--residual-log', new)
        self.assertEqual([new[i + 1] for i, a in enumerate(new) if a == '--mark-watch'], ['1F007C', '1F0D18'])

    def test_window_icon_only_when_the_build_supports_it(self):
        with tempfile.TemporaryDirectory() as d:
            (Path(d) / 'ys3-game.ico').write_bytes(b'\0\0\1\0')
            with mock.patch.object(runner, 'ROOT', Path(d)):
                old = runner.arguments(self.manifest(None), {})
                new = runner.arguments(dict(self.manifest(None), window_icon=True), {})
        self.assertNotIn('--window-icon', old)
        self.assertEqual(new[new.index('--window-icon') + 1], str(Path(d) / 'ys3-game.ico'))


if __name__ == '__main__':
    unittest.main()
