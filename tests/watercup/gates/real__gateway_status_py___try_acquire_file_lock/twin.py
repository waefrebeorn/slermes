"""twin for gateway/status.py:_try_acquire_file_lock."""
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
    PY_FN = "_try_acquire_file_lock"
    C_FN = "_try_acquire_file_lock"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = types.ModuleType("msvcrt")
        def _locking(fd, mode, n):
            if not fx.get("lock_ok"):
                raise OSError("locked")
        stub.locking = _locking
        stub.LK_NBLCK = 1
        saved_msvcrt = sys.modules.get("msvcrt")
        class _Handle:
            def __init__(self):
                self._pos = 0
                self._data = ""
            def seek(self, pos, whence=0):
                self._pos = pos
            def tell(self):
                return len(self._data) if self._pos >= len(self._data) else self._pos
            def write(self, s):
                self._data += s
            def flush(self):
                pass
            def fileno(self):
                return 7
        try:
            sys.modules["msvcrt"] = stub
            if hasattr(mod, "msvcrt"):
                _saved_msvcrt_attr = mod.msvcrt
                mod.msvcrt = stub
            else:
                _saved_msvcrt_attr = None
            r = self._fn(_Handle())
            return "1" if r else "0"
        finally:
            if saved_msvcrt is None:
                sys.modules.pop("msvcrt", None)
            else:
                sys.modules["msvcrt"] = saved_msvcrt
            if _saved_msvcrt_attr is not None:
                mod.msvcrt = _saved_msvcrt_attr

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
