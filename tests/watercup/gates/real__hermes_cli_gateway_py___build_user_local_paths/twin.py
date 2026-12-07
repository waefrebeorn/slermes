"""twin for hermes_cli/gateway.py:_build_user_local_paths."""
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
    PY_FN = "_build_user_local_paths"
    C_FN = "_build_user_local_paths"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile
        td = tempfile.mkdtemp()
        home = Path(td)
        rels = [".local/bin", ".cargo/bin", "go/bin", ".npm-global/bin"]
        for rel, ex in zip(rels, fx.get("exists") or []):
            if ex:
                (home / rel).mkdir(parents=True, exist_ok=True)
        entries = [str(home / e) for e in (fx.get("path_entries") or [])]
        r = self._fn(home, entries)
        out = []
        for p in r:
            out.append(str(Path(p).relative_to(home)).replace("\\", "/"))
        return ",".join(out)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
