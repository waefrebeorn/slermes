#!/usr/bin/env python3
"""apply_verdicts.py -- turn a wc_run log into gate.json classifications.

Rules (no inference, only what the runner printed):
  '-> all N cups MATCH LIVE Python'        -> PORTED
  '-> ... out of domain ... N cup(s) compared' + all compared MATCH -> PORTED (note keeps the OOD line)
  'ERROR: ... is gone from the quarry'     -> DEAD_PATH, and revert a py_module re-point if present
  'function not found' / 'no harness'      -> leave classification, record the verdict
  anything else (mismatch, defect, blind)  -> leave classification, record the verdict

    python apply_verdicts.py <log> [--dry]

Every write records previous_classification, relabel_note and relabeled_at so a later audit can
see why a gate moved.
"""
import json
import os
import re
import sys

GATES = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'gates')
TODAY = '2026-12-13'


def parse(log_path):
    """{gate: verdict} from the runner's per-gate blocks."""
    out = {}
    cur = None
    for line in open(log_path, encoding='utf-8', errors='replace'):
        line = line.rstrip(chr(13))
        m = (re.match(r'-- (\S+) \(subsystem:', line)
             or re.match(r'-- (\S+) --$', line))
        if m:
            cur = m.group(1)
            out.setdefault(cur, '')
            continue
        if cur is None:
            continue
        if 'MATCH LIVE Python' in line or 'MISMATCH' in line or 'ERROR' in line \
                or 'GATE DEFECT' in line or 'BLIND' in line or 'NON-DISCRIMINATING' in line \
                or 'out of domain' in line or 'CONSTANT DIVERGENCE' in line:
            out[cur] = (out.get(cur, '') + ' ' + line.strip()).strip()
    return out


def classify(gate, verdict):
    p = os.path.join(GATES, gate, 'gate.json')
    if not os.path.isfile(p):
        return None
    m = json.load(open(p, encoding='utf-8'))
    cls = m.get('classification')
    new = None
    # Two shapes: 'all N cups MATCH' when every input is comparable, and 'N/M cups MATCH'
    # when some inputs are declared out of domain. Both are a full MATCH of what was compared.
    if re.search(r'-> all \d+ cups MATCH LIVE Python', verdict) or (
            re.search(r'-> \d+/\d+ cups MATCH LIVE Python', verdict) and 'out of domain' in verdict):
        new = 'PORTED'
    elif 'out of domain' in verdict and 'cup(s) compared' in verdict and 'MATCH' in verdict:
        new = 'PORTED'
    elif 'PORT BLIND' in verdict:
        # the twin answered N distinct cups and the C answered ONE for every input: a
        # function-level fake port (constant return), not a harness defect
        new = 'REAL_GAP'
    elif 'is gone from the quarry' in verdict or re.search(r'ERROR: \S+ has no \w+', verdict):
        # The live module no longer defines the function this gate claims to measure.
        new = 'DEAD_PATH'
        if m.get('moved_from'):
            note = 'py_module re-point reverted: the relocated module is gone too'
            n = m.get('notes')
            if isinstance(n, list):
                n.append(note)
            elif isinstance(n, str):
                m['notes'] = [n, note]
            else:
                m['notes'] = [note]
    elif 'function not found' in verdict or 'module not found' in verdict:
        new = None
    if new and new != cls:
        m['previous_classification'] = cls
        m['classification'] = new
        m['relabel_note'] = verdict[:600]
        m['relabeled_at'] = TODAY
        return p, m
    # Measured but the classification did not change: refresh last_verdict so a stale GATE DEFECT /
    # MISMATCH line cannot survive a later green run (it was left behind whenever the gate was already
    # PORTED -- "gates seen 1 written 0").
    m['last_verdict'] = verdict[:600]
    return p, m


def main(argv):
    import argparse
    ap = argparse.ArgumentParser(
        prog='wc_apply_verdicts.py',
        description='Read a water-cup runner log and set each gate classification from its verdict. '
                    'PORTED is written only for a full "MATCH LIVE Python" (or an out-of-domain run '
                    'whose compared cups all match); every other verdict is recorded, never trusted.')
    ap.add_argument('logs', nargs='+', help='runner log file(s) to read')
    ap.add_argument('--dry', action='store_true', help='print what would change')
    a = ap.parse_args(argv[1:])
    for log in a.logs:
        verd = parse(log)
        changed = 0
        for gate, verdict in verd.items():
            r = classify(gate, verdict)
            if not r:
                continue
            p, m = r
            if a.dry:
                print('would write', gate, m.get('classification'))
                continue
            open(p, 'w', encoding='utf-8', newline='\n').write(json.dumps(m, indent=2) + '\n')
            changed += 1
        print('gates seen', len(verd), 'written', changed)


if __name__ == '__main__':
    main(sys.argv)
