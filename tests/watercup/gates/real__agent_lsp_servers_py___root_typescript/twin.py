"""twin for agent/lsp/servers.py:_root_typescript."""
import importlib
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/lsp/servers.py"
    PY_FN = "_root_typescript"
    C_FN = "_root_typescript"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        root = Path(tempfile.mkdtemp(prefix="ve-ts-"))
        (root / "package.json").write_text("{}\n", encoding="utf-8")
        f = root / "a.ts"
        f.write_text("x=1\n", encoding="utf-8")
        r = self._fn(str(f), str(root))
        return str(r == str(root))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
