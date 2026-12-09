"""twin for agent/verification_evidence.py:_split_shell_segments."""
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
    PY_MODULE = "agent/verification_evidence.py"
    PY_FN = "_split_shell_segments"
    C_FN = "_split_shell_segments"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        # Strengthened: pass the fixture command (and posix when
        # present) instead of forcing "" for every input.
        # command_hex carries byte-exact commands whose JSON
        # encoding would desync wc_fast argv quoting.
        if "command_hex" in fx:
            cmd = bytes.fromhex(str(fx.get("command_hex"))).decode("utf-8")
        else:
            cmd = fx.get("command")
        if "posix" in fx:
            return str(self._fn(cmd, posix=bool(fx.get("posix"))))
        return str(self._fn(cmd))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
