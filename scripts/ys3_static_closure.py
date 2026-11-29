"""Evidence-led static closure of already-native code for offline CD-load roots.

Starting from every identity the current module already emits, walk direct
control flow through authenticated disc bytes and report statically reachable
instructions that are not emitted yet. The result feeds the toolkit's
``declare-cd-loads`` as single-instruction roots, so every candidate byte is
re-derived and authenticated from the original disc by the toolkit itself.

Precision rules (each one exists because a looser rule produced data-as-code):

* Conditional branches contribute both sides; BRA/JMP abs/JSR contribute targets.
* A JSR continuation is followed only when executed evidence proves that callee
  returns normally (some emitted call to it has its +3 continuation emitted).
  Games that place inline data after a call otherwise yield garbage.
* Configured bank-call thunks (``JSR thunk; <skip>; .dw target``) contribute the
  inline target under every bank value the thunk was *observed* to map, plus the
  caller continuation.
* New code is only explored under MPR contexts already seen in emitted code.
* New nodes that can reach neither a return nor known code (they only run into
  BRK, unsupported opcodes or unloaded bytes) are pruned as probable data.

Numeric layout (disc LBAs, destinations, thunk addresses) lives in a private
JSON config; this public file contains no game bytes or layout. The closure
never runs a guest and never claims execution: candidates are declared-only
until a fresh run executes them, and runtime source guards stay mandatory.
"""
from __future__ import annotations

import argparse
import collections
import hashlib
import json
import os
import pickle
import sys
from pathlib import Path

NATIVE_STOPS = ('RTS', 'RTI')


def physical(pc, mpr):
    return (mpr[(pc & 0xFFFF) >> 13] << 13) | (pc & 0x1FFF)


class Closure:
    """Pure engine. ``isa`` is the toolkit's isa module (decode/physical/NATIVE)."""

    def __init__(self, isa, emitted, *, thunks=None, executed=None):
        """``emitted`` is excluded from the result; ``executed`` (default: emitted)
        is the only evidence used to start walks, prove returns and observe banks.
        Pass executed identities only, so unwitnessed static candidates never
        seed further static candidates."""
        self.isa = isa
        norm = lambda rows: [(r[0], tuple(r[1]), tuple(r[2]), tuple(r[3])) for r in rows]
        self.emitted = set(norm(emitted))
        self.rows = norm(emitted if executed is None else executed)
        self.by_pc_mpr = {(r[0], r[1]) for r in self.rows}
        self.contexts = {r[1] for r in self.rows}
        self.thunks = dict(thunks or {})   # pc -> dict(target_offset, continuation, mpr_slot)
        self.returns = set()
        for pc, mpr, _, data in self.rows:
            if data[0] == 0x20 and ((pc + 3) & 0xFFFF, mpr) in self.by_pc_mpr:
                self.returns.add(data[1] | data[2] << 8)
        self.returns -= set(self.thunks)
        self.thunk_banks = collections.defaultdict(set)

    def observe_thunk_banks(self, image, loaded):
        """Record which bank values each thunk was seen to map (from emitted code)."""
        for pc, mpr, phys, data in self.rows:
            if data[0] != 0x20:
                continue
            thunk = data[1] | data[2] << 8
            spec = self.thunks.get(thunk)
            if spec is None or not all(loaded(a) and image[a] == b for a, b in zip(phys, data)):
                continue
            target = self._word(image, pc + spec['target_offset'], mpr)
            slot = spec['mpr_slot']
            for bank in range(256):
                if (target, mpr[:slot] + (bank,) + mpr[slot + 1:]) in self.by_pc_mpr:
                    self.thunk_banks[thunk].add(bank)

    @staticmethod
    def _word(image, pc, mpr):
        return image[physical(pc & 0xFFFF, mpr)] | image[physical((pc + 1) & 0xFFFF, mpr)] << 8

    def _successors(self, ins, mpr, image):
        m = ins.mnemonic
        if m in NATIVE_STOPS:
            return [], 'ret'
        if m == 'BRK' or not ins.native:
            return [], 'bad'
        if m == 'JMP':
            return ([(ins.target, mpr)], None) if ins.target is not None else ([], 'ret')
        if m == 'TAM':
            return [], 'ret'
        out = []
        if m == 'JSR':
            spec = self.thunks.get(ins.target)
            if spec is not None:
                target = self._word(image, ins.pc + spec['target_offset'], mpr)
                slot = spec['mpr_slot']
                for bank in sorted(self.thunk_banks[ins.target]):
                    out.append((target, mpr[:slot] + (bank,) + mpr[slot + 1:]))
                out.append(((ins.pc + spec['continuation']) & 0xFFFF, mpr))
                return out, None
            out.append((ins.target, mpr))
            if ins.target in self.returns:
                out.append((ins.next_pc, mpr))
                return out, None
            return out, 'ret'
        if ins.target is not None:
            out.append((ins.target, mpr))
        if m != 'BRA':
            out.append((ins.next_pc, mpr))
        return out, None

    def run(self, image, loaded):
        """Return (new identities, report) for one authenticated image variant."""
        isa = self.isa
        reader = lambda mpr: (lambda a: image[isa.physical(a, mpr)])
        base = [r for r in self.rows if all(loaded(a) and image[a] == b for a, b in zip(r[2], r[3]))]
        # Already-emitted code matching this variant is a boundary: known, never expanded.
        known = {(r[0], r[1]) for r in base} | {(r[0], r[1]) for r in self.emitted
                                                 if all(loaded(a) and image[a] == b for a, b in zip(r[2], r[3]))}
        nodes, succ, bad = {}, {}, set()
        work = []
        for pc, mpr, _, _ in base:
            s, _ = self._successors(isa.decode(reader(mpr), pc, mpr), mpr, image)
            work.extend(s)
        while work:
            pc, mpr = work.pop()
            key = (pc, mpr)
            if key in known or key in nodes or mpr not in self.contexts:
                continue
            ins = isa.decode(reader(mpr), pc, mpr)
            if not all(loaded(a) for a in ins.physical):
                nodes[key] = None
                bad.add(key)
                continue
            nodes[key] = ins
            s, why = self._successors(ins, mpr, image)
            succ[key] = s
            if why == 'bad':
                bad.add(key)
            work.extend(s)
        good = set()
        changed = True
        while changed:
            changed = False
            for key, ins in nodes.items():
                if ins is None or key in good or key in bad:
                    continue
                s = succ[key]
                if not s or any(x in known or x in good for x in s):
                    good.add(key)
                    changed = True
        new = []
        for key in good:
            ins = nodes[key]
            ident = (ins.pc, key[1], tuple(ins.physical), tuple(ins.data))
            if ident not in self.emitted:
                new.append(ident)
        return new, dict(attributed=len(base), explored=len(nodes), pruned=len(nodes) - len(good), new=len(new))


def _read_disc(config, toolkit):
    sys.path.insert(0, str(toolkit))
    from pcerecomp.media import Chd, ChdReader
    disc = Chd(config['disc'])
    handle = os.add_dll_directory(os.path.dirname(config['libchdr'])) if os.name == 'nt' else None
    loads = {}
    try:
        with ChdReader(disc, config['libchdr']) as reader:
            for load in config['resident'] + [v for group in config['variants'] for v in group['loads']]:
                raw = b''.join(reader.lba(load['lba'] + i) for i in range(load['sectors']))[:load['length']]
                if 'sha256' in load and hashlib.sha256(raw).hexdigest() != load['sha256']:
                    raise ValueError('Disc payload differs for load ' + load['id'])
                loads[load['id']] = raw
    finally:
        if handle:
            handle.close()
    return loads


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    p.add_argument('config', type=Path, help='Private numeric layout JSON (never published)')
    p.add_argument('--emitted', type=Path, required=True, help='Private pickle of emitted identities')
    p.add_argument('--executed', type=Path, help='Private pickle of executed identities (default: emitted)')
    p.add_argument('--toolkit', type=Path, required=True)
    p.add_argument('--out', type=Path, required=True)
    a = p.parse_args(argv)
    config = json.loads(a.config.read_text())
    sys.path.insert(0, str(a.toolkit))
    from pcerecomp import isa
    emitted = pickle.load(open(a.emitted, 'rb'))['emitted']
    thunks = {int(k, 0): v for k, v in config.get('thunks', {}).items()}
    executed = pickle.load(open(a.executed, 'rb'))['emitted'] if a.executed else None
    engine = Closure(isa, emitted, thunks=thunks, executed=executed)
    payloads = _read_disc(config, a.toolkit)
    lo, hi = config['loaded_range']
    loaded = lambda addr: lo <= addr < hi
    images = {}
    for group in config['variants']:
        image = bytearray(0x200000)
        for load in config['resident'] + group['loads']:
            raw = payloads[load['id']]
            image[load['destination']:load['destination'] + len(raw)] = raw
        images[group['id']] = image
        engine.observe_thunk_banks(image, loaded)
    result, report = {}, {}
    for name, image in images.items():
        result[name], report[name] = engine.run(image, loaded)
    distinct = set().union(*map(set, result.values())) if result else set()
    pickle.dump(result, open(a.out.with_suffix('.pkl'), 'xb'))
    a.out.write_text(json.dumps(dict(variants=report, distinct_new=len(distinct), returning_callees=len(engine.returns),
                                     thunk_banks={hex(k): sorted(v) for k, v in engine.thunk_banks.items()},
                                     execution_evidence=False), indent=1))
    print(json.dumps(dict(distinct_new=len(distinct))))


if __name__ == '__main__':
    main()
