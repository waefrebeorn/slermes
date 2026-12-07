"""twin for gateway/run.py:_looks_like_profile_conflict_from_cmdline."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_looks_like_profile_conflict_from_cmdline"
    C_FN = "gw_profile_conflict_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import gateway.status as _gs
        from pathlib import Path as _Path
        saved = _gs._profile_name_for_home
        try:
            _gs._profile_name_for_home = lambda home: fx.get("profile")
            return "1" if self._fn(fx.get("command") or "", _Path(fx.get("our_home") or "")) else "0"
        finally:
            _gs._profile_name_for_home = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
