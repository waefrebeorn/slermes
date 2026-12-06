#!/usr/bin/env python3
"""Oracle for the pure core of agent/delegation_registry.py.

tests/t_port_delegation_registry.c ports two helpers:

  bd  dr_bundled_disabled(name, disabled_list)   <- agent.delegation_registry._bundled_disabled
  bs  dr_backend_status_reason(name, available, registered) <- backend_status(name)[1]

Neither live function takes the C signature. ``_bundled_disabled`` reads
``hermes_cli.plugins_discovery._get_disabled_plugins()`` (a config-derived set)
and ``backend_status`` reads the provider registry plus ``_usable``. The oracle
recomputed the answers by *injecting exactly the C-side inputs* into those two
seams (a disabled-list string -> the set ``{name, "delegation/" + name} & set``,
available/registered -> ``_usable`` / ``_registry.get_provider``), so the
comparison is still the live Python's own logic and message text, never a copy
of it in the oracle.
"""
import json
import sys

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))
sys.stdin.reconfigure(encoding="utf-8")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

from agent import delegation_registry as dr          # noqa: E402
import hermes_cli.plugins_discovery as _pd           # noqa: E402
import os

_SENTINEL = object()


def _disabled_set(disabled_list):
    """The C list is space/comma separated; that is the set the seam returns."""
    out = set()
    for tok in (disabled_list or "").replace(",", " ").split():
        out.add(tok)
    return out


def main() -> int:
    total = mism = 0
    orig_disabled = _pd._get_disabled_plugins
    orig_usable = dr._usable
    orig_get = dr._registry.get_provider
    try:
        for line in sys.stdin.read().splitlines():
            line = line.strip()
            if not line:
                continue
            try:
                c = json.loads(line)
            except ValueError:
                continue
            fam = c.get("family")
            if fam not in ("bd", "bs"):
                continue
            total += 1
            name = c.get("name") or ""
            try:
                if fam == "bd":
                    disabled = _disabled_set(c.get("list"))
                    _pd._get_disabled_plugins = lambda s=disabled: set(s)
                    want = dr._bundled_disabled(name)
                else:
                    available = bool(c.get("available"))
                    registered = bool(c.get("registered"))
                    dr._usable = (lambda n, a=available:
                                  _SENTINEL if a else None)
                    dr._registry.get_provider = (lambda n, r=registered:
                                                 _SENTINEL if r else None)
                    _provider, want = dr.backend_status(name)
            except Exception as exc:                    # noqa: BLE001
                print(f"MISMATCH {c.get('case')} ({fam}): python raised {exc!r}")
                mism += 1
                continue
            finally:
                _pd._get_disabled_plugins = orig_disabled
                dr._usable = orig_usable
                dr._registry.get_provider = orig_get
            if fam == "bd":
                want = bool(want)
            raw = c.get("out")
            if raw != want:
                mism += 1
                print(f"MISMATCH {c.get('case')} ({fam}): C={str(raw)[:200]} "
                      f"PY={want!r}"[:400])
    finally:
        _pd._get_disabled_plugins = orig_disabled
        dr._usable = orig_usable
        dr._registry.get_provider = orig_get
    if total == 0:
        print("ORACLE delegation_registry: 0 cases (link failure in disguise)")
        return 1
    print(f"ORACLE delegation_registry: {total} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
