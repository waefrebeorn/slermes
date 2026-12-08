"""twin for agent/lsp/workspace.py:find_git_worktree."""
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
    PY_FN = "find_git_worktree"
    C_FN = "find_git_worktree"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        root = Path(tempfile.mkdtemp(prefix="ve-git-"))
        (root / ".git").mkdir()
        sub = root / "sub"
        sub.mkdir()
        r = self._fn(str(sub))
        return str(r == str(root))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
