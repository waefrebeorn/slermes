"""twin for gateway/run.py:_record_hygiene_cooldown."""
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
    PY_FN = "_record_hygiene_cooldown"
    C_FN = "gw_record_cooldown_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import time as _time_mod
        calls = []
        class _Coord:
            pass
        class _Messages:
            def record_compression_cooldown(self, session_id, until, error):
                calls.append((session_id, until, error))
                if fx.get("raises"):
                    raise RuntimeError("boom")
        gw = types.SimpleNamespace()
        if fx.get("has_store"):
            gw.persistence = types.SimpleNamespace(messages=_Messages(), coordination=_Coord())
        saved_time = _time_mod.time
        try:
            _time_mod.time = lambda: fx.get("now") or 0.0
            self._fn(gw, fx.get("session_id") or "", fx.get("cooldown") or 0.0, fx.get("error"))
            if not fx.get("has_store"):
                return "none"
            if fx.get("raises"):
                return "swallowed"
            sid, until, err = calls[0]
            return "%s|%g|%s" % (sid, until, err if err is not None else "none")
        finally:
            _time_mod.time = saved_time

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
