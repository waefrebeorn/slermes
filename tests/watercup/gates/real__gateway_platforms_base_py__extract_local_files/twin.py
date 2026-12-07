"""twin for gateway/platforms/base.py:extract_local_files."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/base.py"
    PY_FN = "extract_local_files"
    C_FN = "gw_extract_local_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        root = Path(r"C:/Users/eman5/AppData/Local/hermes/cache/scratch/wc_extract_root")
        (root / "outside").mkdir(parents=True, exist_ok=True)
        for rel in fx.get("files") or []:
            p = root / rel
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_text("x", encoding="utf-8")
        r = mod.BasePlatformAdapter.extract_local_files(fx.get("content") or "")
        return ";".join(r[0]).replace("\\", "/") + "|" + r[1]

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
