"""twin for hermes_cli/gateway.py:_find_legacy_hermes_units."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway.py"
    PY_FN = "_find_legacy_hermes_units"
    C_FN = "_find_legacy_hermes_units"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile
        td = Path(tempfile.mkdtemp())
        user_dir = td / "user"
        sys_dir = td / "sys"
        user_dir.mkdir(parents=True)
        sys_dir.mkdir(parents=True)
        if fx.get("user_marker"):
            (user_dir / "hermes.service").write_text("ExecStart=/usr/bin/hermes_cli.main gateway run")
        if fx.get("system_marker"):
            (sys_dir / "hermes.service").write_text("ExecStart=/x hermes gateway run --replace")
        saved = mod._legacy_unit_search_paths
        try:
            mod._legacy_unit_search_paths = lambda: [(False, user_dir), (True, sys_dir)]
            r = self._fn()
            return "|".join("%s:%s" % (name, s) for name, _p, s in r)
        finally:
            mod._legacy_unit_search_paths = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
