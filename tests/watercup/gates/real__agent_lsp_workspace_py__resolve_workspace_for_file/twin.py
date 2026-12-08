"""twin for agent/lsp/workspace.py:resolve_workspace_for_file."""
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
    PY_MODULE = "agent/lsp/workspace.py"
    PY_FN = "resolve_workspace_for_file"
    C_FN = "resolve_workspace_for_file"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        root = Path(tempfile.mkdtemp(prefix="ve-res-"))
        (root / ".git").mkdir()
        f = root / "sub" / "f.py"
        f.parent.mkdir()
        f.write_text("x=1\n", encoding="utf-8")
        r = self._fn(str(f), cwd=str(root))
        return "%s:%s" % (r[0] == str(root), r[1])


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
