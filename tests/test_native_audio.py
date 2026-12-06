"""Authored path-bound native/audio evidence; never opens retail inputs."""
import copy
import json
from pathlib import Path
import tempfile
import unittest

from scripts.qualify_native_audio import qualify_native_audio, tiers, compare_capture_observations
from tests.test_dsp_qualification import DspEvidence, dump, sha


class NativeAudioEvidence:
    def __init__(self, root):
        graph = DspEvidence(root)
        graph.receipts[3] = copy.deepcopy(graph.receipts[2])
        graph.runs[3] = copy.deepcopy(graph.runs[2])
        for flag in ('--hidden', '--unthrottled'):
            command = graph.receipts[3]['command']
            index = command.index(flag)
            del command[index:index + 2]
        graph.package(3, graph.paths[3].parent, {'profile': 'filtered', 'sample_rate': 48000})
        self.paths = graph.paths[2:]
        self.receipts = graph.receipts[2:]
        self.runs = graph.runs[2:]
        self.prefix = 25
        self.root = root
        self.payload = root / 'authored-payload'
        self.payload.write_bytes(b'Authored synthetic payload')
        seed = root / 'authored-seed'
        seed.write_bytes(bytes(2048))
        historical = root / 'authored-historical'
        historical.write_bytes(b'Authored historical executable')
        images = []
        self.protected = {str(p): sha(p) for p in (self.payload, seed, historical)}
        for frame in range(1, 27):
            image = root / f'authored-image-{frame}.png'
            image.write_bytes(('Authored synthetic image ' + str(frame)).encode())
            images.append({'frame': frame, 'png_sha256': sha(image)})
            self.protected[str(image)] = sha(image)
        self.route_path = root / 'route.json'
        route = {'checkpoints': images, 'steps': [{'kind': 'authored-assist', 'expected': [1], 'data': [2]}],
                 'initial_command': ['authored-historical', 'authored-payload', '0', '0', 'mpr', '100', '100', 'hybrid'],
                 'binary_sha256': sha(historical), 'initial_bram_sha256': sha(seed)}
        dump(self.route_path, route)
        self.protected[str(self.route_path)] = sha(self.route_path)
        self.modules = []
        for side, (path, receipt, run) in enumerate(zip(self.paths, self.receipts, self.runs)):
            folder = path.parent
            receipt['audio_contract']['wav_path'] = str(folder / 'audio.wav')
            source = folder / 'module.cpp'
            source.write_text('// Authored synthetic module ' + str(side), encoding='utf-8')
            manifest = folder / 'module.json'
            dump(manifest, {'schema': 1, 'runtime_abi': 13, 'native_instructions_emitted': side + 1,
                            'translation_units': [{'file': 'module.cpp', 'sha256': sha(source)}], 'generated_headers': []})
            self.modules.append(source)
            receipt['source_route'] = str(self.route_path)
            receipt['source_route_sha256'] = sha(self.route_path)
            receipt['source_binary_anchor'] = str(historical)
            receipt['source_binary_sha256'] = sha(historical)
            receipt['initial_bram_sha256'] = sha(seed)
            receipt['command'][1] = str(self.payload)
            receipt['command'] += ['--bram', str(seed), '--dev-port', '0', '--audio-out', str(folder / 'audio.wav'), '--audio-frames', '24']
            receipt['source_command'] = ['authored-historical', 'authored-payload', '0', '0', 'mpr', '100', '100', 'hybrid']
            receipt['images'] = copy.deepcopy(images)
            receipt['input_sha256'] = dict(self.protected, **{receipt['command'][0]: receipt['binary_sha256']})
            state = copy.deepcopy(receipt['final_status'])
            receipt['checkpoint_status'] = []
            for frame in range(1, 27):
                current = copy.deepcopy(state)
                current.update(frame=frame, ticks=frame * 10)
                current['host'].update(native_steps=frame * (1 if side == 0 else 2),
                                       interpreter_steps=frame * (3 if side == 0 else 2), pc=16384)
                current['host']['cpu'].update(mpr=[255, 248, 128, 129, 130, 131, 132, 0],
                                             physical_pc=1048576, instruction_bytes=[234] * 7,
                                             instruction_physical=list(range(1048576, 1048583)),
                                             instruction_generations=[3] * 7)
                receipt['checkpoint_status'].append(current)
            for field in ('before_final_release', 'final_status', 'released_status'):
                receipt[field] = copy.deepcopy(receipt['checkpoint_status'][-1])
            run.update(native_steps=26 * (1 if side == 0 else 2), interpreter_steps=26 * (3 if side == 0 else 2),
                       native_block_steps=2 + side, interpreter_block_steps=3 - side,
                       ticks=260, pc=16384, mpr=[255, 248, 128, 129, 130, 131, 132, 0], instruction_bytes=[234] * 7)
            run['desktop'].update(presented=26, polls=60)
            receipt['desktop_contract']['presentation'] = copy.deepcopy(run['desktop'])
            descriptor = Path(receipt['project_descriptor'])
            with descriptor.open('a', encoding='utf-8') as stream:
                stream.write('\n[module.source]\npath = ' + json.dumps(str(source)) + '\nsha256 = "' + sha(source) + '"\n')
                stream.write('\n[module.manifest]\npath = ' + json.dumps(str(manifest)) + '\nsha256 = "' + sha(manifest) + '"\n')
                stream.write('\n[payload]\npath = ' + json.dumps(str(self.payload)) + '\nsha256 = "' + sha(self.payload) + '"\n')
            built_path = Path(receipt['project_build']) / 'build-receipt.json'
            built = json.loads(built_path.read_text())
            built['binding']['descriptor_sha256'] = sha(descriptor)
            built['binding']['files'] = {'module_source': sha(source), 'module_manifest': sha(manifest),
                                          'module_unit:module.cpp': sha(source), 'payload': sha(self.payload)}
            receipt['project_descriptor_sha256'] = sha(descriptor)
            receipt['project_build_receipt_sha256'] = dump(built_path, built)
            verification = {'schema': 1, 'verified': True, **copy.deepcopy(built['binding'])}
            receipt['project_verification_before'] = verification
            receipt['project_verification_after'] = copy.deepcopy(verification)
            receipt['project_binding'] = copy.deepcopy(built['binding'])
        self.write()

    def write(self):
        for path, receipt, run in zip(self.paths, self.receipts, self.runs):
            dump(path, receipt)
            dump(path.parent / 'run.stdout', run)

    def qualify(self, **kwargs):
        return qualify_native_audio(*self.paths, prefix_frame=self.prefix, **kwargs)


class NativeAudioTests(unittest.TestCase):
    def fixture(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        return NativeAudioEvidence(Path(folder.name))

    def test_hash_bound_native_gain_preserves_pcm_wav_all_states(self):
        result = self.fixture().qualify()
        self.assertTrue(result['passed'])
        self.assertEqual(result['images'], 26)
        self.assertEqual(result['endpoint_states'], 3)
        self.assertEqual(result['native_steps_gained'], 26)
        self.assertEqual(result['suffix_native_steps_gained'], 1)
        self.assertTrue(result['pcm_and_bounded_wav_exact'])

    def test_per_checkpoint_and_runner_retirement_conservation(self):
        for mutate in (lambda f: f.runs[1].update(interpreter_steps=53),
                       lambda f: f.runs[1].update(interpreter_block_steps=3),
                       lambda f: f.receipts[1]['checkpoint_status'][5]['host'].update(native_steps=0),
                       lambda f: f.receipts[1]['final_status']['host'].update(native_steps=0)):
            fixture = self.fixture()
            mutate(fixture)
            fixture.write()
            with self.assertRaises(ValueError):
                fixture.qualify()

    def test_guest_source_mpr_device_assist_and_capture_drift_fail(self):
        for mutate in (lambda f: f.runs[1]['device'].update(writes=7),
                       lambda f: f.runs[1]['source'].update(generations=[3, 5]),
                       lambda f: f.runs[1].update(mpr=[0] * 8),
                       lambda f: f.receipts[1]['checkpoint_status'][3]['host']['cpu'].update(instruction_generations=[9] * 7),
                       lambda f: f.receipts[1].update(memory_edits_replayed=3),
                       lambda f: f.runs[1].update(code_capture={'enabled': True}),
                       lambda f: f.receipts[1]['images'][0].update(png_sha256='e' * 64)):
            fixture = self.fixture()
            mutate(fixture)
            fixture.write()
            with self.assertRaises(ValueError):
                fixture.qualify()

    def test_actual_input_package_source_and_wave_tamper_fail(self):
        for role in ('input', 'module', 'binary', 'dll', 'wav', 'descriptor', 'build'):
            fixture = self.fixture()
            receipt = fixture.receipts[1]
            paths = {'input': fixture.payload, 'module': fixture.modules[1],
                     'binary': Path(receipt['command'][0]), 'dll': Path(receipt['command'][0]).with_name('SDL3.dll'),
                     'wav': fixture.paths[1].parent / 'audio.wav', 'descriptor': Path(receipt['project_descriptor']),
                     'build': Path(receipt['project_build']) / 'build-receipt.json'}
            with paths[role].open('ab') as stream:
                stream.write(b'tampered')
            with self.subTest(role=role), self.assertRaises((ValueError, KeyError)):
                fixture.qualify()

    def test_profile_dsp_pcm_and_wav_drift_fail(self):
        for mutate in (lambda f: f.runs[1]['audio_output'].update(pcm_hash=42),
                       lambda f: f.runs[1]['audio_output']['processing'].update(source_frames=99),
                       lambda f: f.runs[1]['audio_output']['processing'].update(profile='filtered-v2'),
                       lambda f: f.receipts[1].update(audio_selection={'profile': 'raw', 'sample_rate': 44100}),
                       lambda f: f.receipts[1]['checkpoint_status'][0]['host']['audio_output'].update(wav_frames=23)):
            fixture = self.fixture()
            mutate(fixture)
            fixture.write()
            with self.assertRaises(ValueError):
                fixture.qualify()

    def test_zero_gain_suffix_only_or_prefix_only_gains_fail(self):
        fixture = self.fixture()
        with self.assertRaises(ValueError):
            fixture.qualify(min_native_gain=2)
        for state in fixture.receipts[1]['checkpoint_status']:
            if state['frame'] == fixture.prefix:
                state['host'].update(native_steps=51, interpreter_steps=49)
        fixture.write()
        with self.assertRaisesRegex(ValueError, 'positive measured native gain'):
            fixture.qualify()

    def test_removed_checkpoint_missing_suffix_and_future_abi_fail(self):
        for mutate in (lambda f: f.receipts[1]['checkpoint_status'].pop(),
                       lambda f: setattr(f, 'prefix', 26),
                       lambda f: f.receipts[0]['tool_identity'].update(runtime_abi=14)):
            fixture = self.fixture()
            mutate(fixture)
            fixture.write()
            with self.assertRaises((ValueError, KeyError)):
                fixture.qualify()

    def test_strict_counters_and_complete_block_pairs(self):
        for value in (True, -1, 1.5, 1 << 64):
            with self.assertRaises(ValueError):
                tiers({'native_steps': value, 'interpreter_steps': 1}, 'malformed')
        for value in ({'native_steps': 2, 'interpreter_steps': 1, 'native_block_steps': 1},
                      {'native_steps': 2, 'interpreter_steps': 1, 'native_block_steps': 3, 'interpreter_block_steps': 0}):
            with self.assertRaises(ValueError):
                tiers(value, 'malformed')

    def test_malformed_source_identity_rejected_even_if_both_receipts_agree(self):
        for mutate in (lambda s: s['host'].update(pc=True),
                       lambda s: s['host']['cpu'].update(mpr=[0] * 7),
                       lambda s: s['host']['cpu'].update(instruction_bytes=[True] * 7),
                       lambda s: s['host']['cpu'].update(instruction_generations=[-1] * 7),
                       lambda s: s['host']['cpu'].update(physical_pc=0),
                       lambda s: s.update(paused=False)):
            fixture = self.fixture()
            for receipt in fixture.receipts:
                mutate(receipt['checkpoint_status'][1])
            fixture.write()
            with self.assertRaises(ValueError):
                fixture.qualify()

    def test_capture_flags_require_separate_review_even_when_equal(self):
        for flag in ('--code-capture', '--capture-start-frame'):
            fixture = self.fixture()
            for receipt in fixture.receipts:
                receipt['command'] += [flag, 'authored-capture']
            fixture.write()
            with self.assertRaisesRegex(ValueError, 'capture-bearing'):
                fixture.qualify()

    def test_recorded_build_binding_cannot_disagree_with_actual_build(self):
        fixture = self.fixture()
        fixture.receipts[1]['project_binding']['files']['module_source'] = 'e' * 64
        fixture.write()
        with self.assertRaisesRegex(ValueError, 'recorded_project_binding'):
            fixture.qualify()

    def test_nullable_guard_and_invented_block_telemetry_fail(self):
        with self.assertRaises(ValueError):
            tiers({'native_steps': 1, 'interpreter_steps': 1, 'guard_misses': None}, 'malformed')
        fixture = self.fixture()
        fixture.receipts[1]['checkpoint_status'][0]['host'].update(native_block_steps=0)
        fixture.write()
        with self.assertRaises(ValueError):
            fixture.qualify()


class CaptureProjectionTests(unittest.TestCase):
    def test_only_per_identity_tier_redistribution_is_projected(self):
        left = {'schema': 1, 'runtime_abi': 13, 'capacity': 2, 'retired_instructions': 5,
                'complete': True, 'dropped_instructions': 0, 'unreadable_instructions': 0,
                'observations': [{'pc': 1, 'mpr': [0] * 8, 'physical': [1], 'data': [234],
                                  'native_hits': 1, 'interpreted_hits': 4}]}
        right = copy.deepcopy(left)
        right['observations'][0].update(native_hits=4, interpreted_hits=1)
        compare_capture_observations(left, right)
        for mutate in (lambda c: c['observations'][0].update(native_hits=5),
                       lambda c: c['observations'][0].update(pc=2),
                       lambda c: c['observations'][0].update(mpr=[1] * 8),
                       lambda c: c['observations'][0].update(data=[128]),
                       lambda c: c.update(capacity=3)):
            changed = copy.deepcopy(right)
            mutate(changed)
            with self.assertRaises(ValueError):
                compare_capture_observations(left, changed)


if __name__ == '__main__':
    unittest.main()
