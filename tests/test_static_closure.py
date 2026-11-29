"""Synthetic checks for the evidence-led static closure (no game bytes)."""
import json
import sys
import unittest

from scripts.ys3_static_closure import Closure, physical
from scripts.merge_observations import ROOT

TOOL = ROOT / json.loads((ROOT / 'toolchain.json').read_text(encoding='utf-8'))['tool']['checkout']

M0 = (0xFF, 0xF8, 0x80, 0x81, 0x82, 0x83, 0x84, 0x00)
M85 = M0[:3] + (0x85,) + M0[4:]
M86 = M0[:3] + (0x86,) + M0[4:]


def program():
    image = bytearray(0x200000)
    def put(pc, mpr, *data):
        for i, b in enumerate(data):
            image[physical(pc + i, mpr)] = b
    put(0x4000, M0, 0x20, 0x10, 0x40)   # JSR $4010            (executed)
    put(0x4003, M0, 0xEA)               # NOP: proves $4010 returns
    put(0x4004, M0, 0xF0, 0x03)         # BEQ $4009            (executed, taken)
    put(0x4006, M0, 0x20, 0x10, 0x40)   # JSR $4010            (never executed: expected new)
    put(0x4009, M0, 0x20, 0x30, 0x40)   # JSR $4030            (callee never proven to return)
    put(0x400C, M0, 0x00, 0x00)         # inline data after an unproven call
    put(0x4010, M0, 0x60)               # RTS
    put(0x4030, M0, 0xEA, 0x60)         # NOP; RTS
    put(0x4040, M0, 0xD0, 0x02)         # BNE $4044            (executed)
    put(0x4042, M0, 0xEA, 0x00)         # NOP; BRK -> probable data, pruned
    put(0x4044, M0, 0x60)               # RTS
    put(0x4050, M0, 0x20, 0x00, 0x50)   # JSR thunk $5000      (executed)
    put(0x4053, M0, 0x80, 0x02)         # BRA +2 over inline target (expected new)
    put(0x4055, M0, 0x00, 0x60)         # .dw $6000
    put(0x4057, M0, 0x60)               # RTS
    put(0x6000, M85, 0xEA)              # thunk target, executed under bank $85
    put(0x6001, M85, 0xF0, 0x01)        # BEQ $6004            (executed, taken)
    put(0x6003, M85, 0xEA)              # expected new under $85 only
    put(0x6004, M85, 0x60)              # RTS
    return image


class StaticClosureTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not (TOOL / 'pcerecomp/isa.py').is_file():
            raise unittest.SkipTest('The pinned upstream checkout is required for the shared decoder')
        sys.path.insert(0, str(TOOL))
        from pcerecomp import isa
        cls.isa = isa

    def ident(self, image, pc, mpr):
        ins = self.isa.decode(lambda a: image[self.isa.physical(a, mpr)], pc, mpr)
        return (pc, mpr, tuple(ins.physical), tuple(ins.data))

    def run_closure(self):
        image = program()
        executed = [(0x4000, M0), (0x4003, M0), (0x4004, M0), (0x4009, M0), (0x4010, M0), (0x4030, M0),
                    (0x4031, M0), (0x4040, M0), (0x4044, M0), (0x4050, M0), (0x4057, M0),
                    (0x6000, M85), (0x6001, M85), (0x6004, M85)]
        emitted = [self.ident(image, pc, m) for pc, m in executed]
        emitted.append(self.ident(image, 0x4010, M86))   # RTS: makes M86 a known context, never a thunk bank
        engine = Closure(self.isa, emitted, thunks={0x5000: dict(target_offset=5, continuation=3, mpr_slot=3)})
        loaded = lambda a: 0x100000 <= a < 0x110000
        engine.observe_thunk_banks(image, loaded)
        new, report = engine.run(image, loaded)
        return engine, {(k[0], k[1]) for k in new}, report

    def test_branch_side_and_proven_return_continuation(self):
        _, new, _ = self.run_closure()
        self.assertIn((0x4006, M0), new)

    def test_unproven_call_does_not_decode_inline_data(self):
        _, new, _ = self.run_closure()
        self.assertNotIn((0x400C, M0), new)

    def test_paths_into_brk_are_pruned(self):
        _, new, report = self.run_closure()
        self.assertNotIn((0x4042, M0), new)
        self.assertGreaterEqual(report['pruned'], 1)

    def test_thunk_uses_only_observed_banks(self):
        engine, new, _ = self.run_closure()
        self.assertEqual(engine.thunk_banks[0x5000], {0x85})
        self.assertIn((0x4053, M0), new)
        self.assertIn((0x6003, M85), new)
        self.assertNotIn((0x6003, M86), new)

    def test_unexecuted_candidates_are_a_boundary_not_a_seed(self):
        image = program()
        executed = [self.ident(image, pc, M0) for pc in (0x4000, 0x4003, 0x4004, 0x4009, 0x4010, 0x4030, 0x4031)]
        declared = self.ident(image, 0x4006, M0)          # emitted earlier, never executed
        engine = Closure(self.isa, executed + [declared], executed=executed)
        loaded = lambda a: 0x100000 <= a < 0x110000
        new, _ = engine.run(image, loaded)
        self.assertNotIn((0x4006, M0), {(k[0], k[1]) for k in new})
        self.assertNotIn(declared, engine.rows)

    def test_exact_expected_set(self):
        _, new, _ = self.run_closure()
        self.assertEqual(new, {(0x4006, M0), (0x4053, M0), (0x6003, M85)})


if __name__ == '__main__':
    unittest.main()
