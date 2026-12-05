"""twin for hermes_cli/browser_connect.py:_processes_holding_profile.

The reference is a GENERATOR over psutil, so a value cup cannot see it -- that is why this gate sat as
ERROR. The twin injects a fake psutil whose process_iter yields the fixture's synthetic records, then
materialises the generator and reports which ids survived. The enumeration of REAL processes stays
untested (and is stated as such); the DECISION -- which process counts as holding this profile -- is
measured against the live code.
"""
import json
import os
import sys
import types

from watercup_twin_runtime import TwinBase


class _Proc:
    def __init__(self, pid, info):
        self.pid = pid
        self.info = info


def _fake_psutil(records):
    mod = types.ModuleType("psutil")

    class NoSuchProcess(Exception):
        pass

    class AccessDenied(Exception):
        pass

    def process_iter(attrs=None):
        for r in records:
            info = {"name": r.get("name"), "cmdline": (r.get("cmdline") or "").split(" ")}
            yield _Proc(r.get("id"), info)

    mod.process_iter = process_iter
    mod.NoSuchProcess = NoSuchProcess
    mod.AccessDenied = AccessDenied
    return mod


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/browser_connect.py"
    PY_FN = "_processes_holding_profile"

    def call(self, inp, inputs, idx=0):
        obj = json.loads(inp)
        fake = _fake_psutil(obj.get("procs") or [])
        saved = sys.modules.get("psutil")
        sys.modules["psutil"] = fake
        try:
            procs = list(self._fn(obj.get("src", "")))
        finally:
            if saved is None:
                sys.modules.pop("psutil", None)
            else:
                sys.modules["psutil"] = saved
        return [str(p.pid) for p in procs]

    def norm(self, c, result):
        c.valstr(",".join(result) if result else "")


_t = _Twin()
trace = _t.trace
run = _t.run
