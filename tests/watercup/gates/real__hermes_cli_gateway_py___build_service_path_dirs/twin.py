"""twin for hermes_cli/gateway.py:_build_service_path_dirs."""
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
    PY_FN = "_build_service_path_dirs"
    C_FN = "_build_service_path_dirs"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile
        td = tempfile.mkdtemp()
        proj = Path(td) / "proj"
        home = Path(td) / "home"
        rels = ["node_modules/.bin", "node/bin", "node_modules/.bin"]
        bases = [proj, home, home]
        for base, rel, ex in zip(bases, rels, fx.get("exists") or []):
            if ex:
                (base / rel).mkdir(parents=True, exist_ok=True)
        saved_home = mod.get_hermes_home
        try:
            mod.get_hermes_home = lambda: home
            r = self._fn(proj)
            out = []
            for p in r:
                pp = Path(p)
                if str(pp).startswith(str(proj)):
                    out.append("proj/" + str(pp.relative_to(proj)).replace("\\", "/"))
                else:
                    out.append("home/" + str(pp.relative_to(home)).replace("\\", "/"))
            return ",".join(out)
        finally:
            mod.get_hermes_home = saved_home

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
