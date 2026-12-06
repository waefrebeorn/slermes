#!/usr/bin/env python3
"""Oracle for the pure helpers of agent/provider_registry.py.

The harness supplies the two facts provided_provider_name's config read would
produce (the raw ``<section>.provider`` value), so the oracle calls the LIVE
``configured_provider_name`` with ``load_config_readonly`` answered for that
value: the strip / falsy / Nous-managed mapping is the function's own.
"""
import json
import logging
import os
import sys

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))
sys.stdin.reconfigure(encoding="utf-8")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

try:
    from agent import provider_registry as pr
    from hermes_cli import config as _hcfg
except ImportError:
    _venv = os.path.expanduser("~/hermes-agent/.venv/Scripts/python.exe")
    if not os.path.isfile(_venv):
        _venv = os.path.expanduser("~/hermes-agent/.venv/bin/python")
    if os.path.isfile(_venv) and \
            os.path.abspath(sys.executable) != os.path.abspath(_venv):
        os.execv(_venv, [_venv, os.path.abspath(__file__)] + sys.argv[1:])
    raise

_LOG = logging.getLogger("oracle_agent_provider")
_SECTION = "oracle_section"


def _configured(raw):
    saved = _hcfg.load_config_readonly
    _hcfg.load_config_readonly = lambda: {_SECTION: {"provider": raw}}
    try:
        return pr.configured_provider_name(_SECTION, _LOG)
    finally:
        _hcfg.load_config_readonly = saved


def main() -> int:
    total = mism = 0
    for line in sys.stdin.read().splitlines():
        line = line.strip()
        if not line:
            continue
        try:
            c = json.loads(line)
        except ValueError:
            continue
        total += 1
        fam = c.get("family")
        raw = c.get("in")
        try:
            if fam == "lk":
                # The C contract maps NULL to "" (Python would raise on None).
                want = pr.lower_key(raw if isinstance(raw, str) else "")
            elif fam == "cpn":
                want = _configured(raw)
            else:
                continue
        except Exception as exc:                       # noqa: BLE001
            print(f"MISMATCH {c.get('case')} ({fam}): python raised {exc!r}")
            mism += 1
            continue
        if c["out"] != want:
            mism += 1
            print(f"MISMATCH {c.get('case')} ({fam}): C={str(c['out'])[:240]} "
                  f"PY={want!r}"[:400])
    if total == 0:
        print("ORACLE agent_provider: 0 cases (link failure in disguise)")
        return 1
    print(f"ORACLE agent_provider: {total} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
