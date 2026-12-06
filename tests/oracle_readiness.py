#!/usr/bin/env python3
"""Oracle for the pure probes of gateway/readiness.py.

t_port_readiness.c models each probe's IO half as plain facts (a store that
exists or not, a config that raises, a disk usage number, a runtime status
dict).  This oracle feeds those SAME facts to the LIVE functions, so what is
compared is the branch chain `_check(...)` builds -- not a copy of it.

The IO seams are replaced, not the logic:
  * ``persistence_assembly.storage_health(...).probe()`` is a ``StorageProbe``
    carrying the documented verdict for the fact triple (see
    persistence/core/health.py: "a store that does not exist yet is ok with
    'not initialized'; a latched store is degraded with 'corrupt'; other
    failures report their class name");
  * ``hermes_cli.config_backend`` (config_exists / read_config_doc_readonly /
    ConfigBackendUnavailable) is patched per case;
  * ``readiness.shutil.disk_usage`` is patched to return the requested usage.
The aggregate ``status`` is the one expression ``collect_runtime_readiness``
ends with (``"ok" if all(c.get("status") == "ok" ...)``), evaluated over the
same check objects the harness supplies.
"""
import json
import os
import sys
from pathlib import Path
import types

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))
sys.stdin.reconfigure(encoding="utf-8")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

try:
    from gateway import readiness as rd
    from persistence.core.health import StorageProbe
    import hermes_cli.config_backend as cb
except ImportError:
    _venv = os.path.expanduser("~/hermes-agent/.venv/Scripts/python.exe")
    if not os.path.isfile(_venv):
        _venv = os.path.expanduser("~/hermes-agent/.venv/bin/python")
    if os.path.isfile(_venv) and \
            os.path.abspath(sys.executable) != os.path.abspath(_venv):
        os.execv(_venv, [_venv, os.path.abspath(__file__)] + sys.argv[1:])
    raise


def _state_db_probe(exists, corrupt, error_name):
    """Call the LIVE _probe_state_db with the storage-health seam answered."""
    if not exists:
        probe = StorageProbe("ok", "not initialized")
    elif corrupt:
        probe = StorageProbe("degraded", "corrupt")
    elif error_name:
        probe = StorageProbe("degraded", error_name)
    else:
        probe = StorageProbe("ok", None)
    fake = types.ModuleType("persistence_assembly")
    fake.profile_scope = lambda home=None: home
    fake.storage_health = lambda scope: types.SimpleNamespace(probe=lambda: probe)
    saved = sys.modules.get("persistence_assembly")
    sys.modules["persistence_assembly"] = fake
    try:
        return rd._probe_state_db(None)
    finally:
        if saved is None:
            sys.modules.pop("persistence_assembly", None)
        else:
            sys.modules["persistence_assembly"] = saved


def _config_probe(exists, backend_unavailable, exc_name, raw_is_mapping):
    """Call the LIVE _probe_config with the config-backend seam answered."""
    saved = (cb.config_exists, cb.read_config_doc_readonly)
    if not exists:
        cb.config_exists = lambda path: False
        cb.read_config_doc_readonly = lambda path: {}
    else:
        cb.config_exists = lambda path: True
        if backend_unavailable:
            def _raise(path):
                raise cb.ConfigBackendUnavailable("unavailable")
        elif exc_name:
            err = type(exc_name, (Exception,), {})
            def _raise(path, _err=err):
                raise _err("boom")
        elif raw_is_mapping:
            def _raise(path):
                return {"model": "x"}
        else:
            def _raise(path):
                return ["not", "a", "mapping"]
        cb.read_config_doc_readonly = _raise
    # The live _probe_config now builds `path = home / "config.yaml"` before it reaches the patched
    # seam, so home=None raised TypeError("unsupported operand type(s) for /: 'NoneType' and 'str'")
    # for every cfg case. The path is never used -- config_exists/read_config_doc_readonly are the
    # seams -- so any real Path will do.
    try:
        return rd._probe_config(Path("C:/slermes-oracle-home"))
    finally:
        cb.config_exists, cb.read_config_doc_readonly = saved


def _disk_probe(used_percent, free_bytes, error_name):
    """Call the LIVE _probe_disk with shutil.disk_usage answered.

    total=10000 and used=used_percent*100 make round(used/total*100, 1) come
    back exactly as the requested percent, so the live rounding is exercised.
    """
    usage_t = type("usage", (), {})
    import collections
    usage_t = collections.namedtuple("usage_result", "total used free")
    if error_name:
        err = type(error_name, (Exception,), {})

        def _usage(home, _err=err):
            raise _err("boom")
    else:
        used = round(used_percent * 100)

        def _usage(home, _used=used):
            return usage_t(10000, _used, free_bytes)
    saved = rd.shutil
    rd.shutil = types.SimpleNamespace(disk_usage=_usage)
    try:
        return rd._probe_disk(None)
    finally:
        rd.shutil = saved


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
        try:
            if fam == "sdb":
                want = _state_db_probe(c["exists"], c["corrupt"], c.get("error"))
            elif fam == "cfg":
                want = _config_probe(c["exists"], c["backend"], c.get("exc"),
                                     c["mapping"])
            elif fam == "dsk":
                want = _disk_probe(c["used"], c["free"], c.get("error"))
            elif fam == "gw":
                platforms = c.get("platforms")
                want = rd._probe_gateway({
                    "gateway_state": c.get("state"),
                    "platforms": json.loads(platforms) if platforms else None,
                })
            elif fam == "ss":
                store = c.get("store") or ""
                runtime = ({"session_store": {"status": store}} if store else {})
                sdb = {"detail": c.get("db_detail") or "", "status": c.get("db_status") or ""}
                want = rd._probe_session_store(runtime, sdb)
            elif fam == "ov":
                checks = c["arr"]
                want = "ok" if all(isinstance(x, dict) and x.get("status") == "ok"
                                   for x in checks) else "degraded"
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
        print("ORACLE readiness: 0 cases (link failure in disguise)")
        return 1
    print(f"ORACLE readiness: {total} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
