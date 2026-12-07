"""twin for agent/proxy_sources/iron_proxy.py:get_status."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/proxy_sources/iron_proxy.py"
    PY_FN = "get_status"
    C_FN = "get_status"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {}
        for _n in ("_probe_target", "find_iron_proxy", "_proxy_state_dir_ro", "_read_pid"):
            if hasattr(mod, _n):
                saved[_n] = getattr(mod, _n)
        try:
            if "_probe_target" in saved:
                mod._probe_target = lambda: ("127.0.0.1", 9999)
            if "find_iron_proxy" in saved:
                mod.find_iron_proxy = lambda install_if_missing=False: None
            if "_proxy_state_dir_ro" in saved:
                mod._proxy_state_dir_ro = lambda: Path(tempfile.mkdtemp())
            if "_read_pid" in saved:
                mod._read_pid = lambda: None
            r = self._fn()
            return "pid:%s" % (r.pid if r else "noclass")
        finally:
            for _n, _v in saved.items():
                setattr(mod, _n, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
