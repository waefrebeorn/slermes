"""twin for gateway/status.py:_write_json_file."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/status.py"
    PY_FN = "_write_json_file"
    C_FN = "_write_json_file"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod.atomic_json_write
        seen = {}
        def _fake_atomic(path, payload, indent=None, separators=None):
            seen.update(path=str(path), keys=list(payload.keys()), indent=indent, separators=separators)
        try:
            mod.atomic_json_write = _fake_atomic
            self._fn(Path("/x/state.json"), dict(fx.get("payload") or {}))
            return "%s|%s|%s|%s" % (Path(seen.get("path") or "").name, ",".join(seen.get("keys") or []), seen.get("indent"), ",".join(seen.get("separators") or []))
        finally:
            mod.atomic_json_write = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
