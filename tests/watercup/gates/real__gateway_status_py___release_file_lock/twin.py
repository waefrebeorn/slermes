"""twin for gateway/status.py:_release_file_lock."""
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
    PY_FN = "_release_file_lock"
    C_FN = "_release_file_lock"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = types.ModuleType("msvcrt")
        calls = []
        stub.locking = lambda fd, mode, n: calls.append(mode)
        stub.LK_UNLCK = 2
        saved_msvcrt = sys.modules.get("msvcrt")
        class _Handle:
            def seek(self, pos, whence=0):
                pass
            def fileno(self):
                return 7
        _saved_attr = getattr(mod, "msvcrt", None)
        try:
            sys.modules["msvcrt"] = stub
            if _saved_attr is not None:
                mod.msvcrt = stub
            self._fn(_Handle())
            return "released" if calls else "none"
        finally:
            if saved_msvcrt is None:
                sys.modules.pop("msvcrt", None)
            else:
                sys.modules["msvcrt"] = saved_msvcrt
            if _saved_attr is not None:
                mod.msvcrt = _saved_attr

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
