"""twin for hermes_cli/gateway.py:_legacy_unit_search_paths."""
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
    PY_FN = "_legacy_unit_search_paths"
    C_FN = "_legacy_unit_search_paths"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_user = mod.user_systemd_unit_dir
        saved_dir = getattr(mod, "_SYSTEM_UNIT_DIR", None)
        try:
            mod.user_systemd_unit_dir = lambda: Path("/user/unit")
            if saved_dir is not None:
                mod._SYSTEM_UNIT_DIR = Path("/etc/systemd/system")
            r = self._fn()
            return ";".join("%s:%s" % (s, str(p).replace("\\", "/")) for s, p in r)
        finally:
            mod.user_systemd_unit_dir = saved_user
            if saved_dir is not None:
                mod._SYSTEM_UNIT_DIR = saved_dir

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
