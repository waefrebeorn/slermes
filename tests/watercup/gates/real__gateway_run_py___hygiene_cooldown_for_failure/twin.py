"""twin for gateway/run.py:_hygiene_cooldown_for_failure."""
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
    PY_FN = "_hygiene_cooldown_for_failure"
    C_FN = "gw_hygiene_cooldown_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        class _State:
            hygiene_failure_streak = 0
        class _Coord:
            def increment_hygiene_failure_streak(self, session_key=None):
                if fx.get("store_raises"):
                    raise RuntimeError("boom")
                return fx.get("store_return")
        class _Store:
            coordination = _Coord()
        class _Pers:
            def __init__(self):
                self.hygiene_failure_streak = fx.get("state_streak") or 0
        class _GW:
            def _session_state(self, key):
                if fx.get("state_streak") is None:
                    raise RuntimeError("no state")
                return types.SimpleNamespace(persistent=_Pers())
        gw = _GW()
        if fx.get("has_store"):
            gw.persistence = _Store()
        return "%g" % self._fn(gw, fx.get("key") or "k", fx.get("base") or 0.0)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
