"""twin for gateway/run.py:_reset_hygiene_failure_streak."""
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
    PY_FN = "_reset_hygiene_failure_streak"
    C_FN = "gw_reset_streak_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        class _Pers:
            hygiene_failure_streak = 5
        store_calls = []
        class _Coord:
            def reset_hygiene_failure_streak(self, session_key=None):
                store_calls.append(session_key)
                if fx.get("store_raises"):
                    raise RuntimeError("boom")
        class _GW:
            def _peek_session_state(self, key):
                if fx.get("state_raises"):
                    raise RuntimeError("boom")
                if not fx.get("has_state"):
                    return None
                return types.SimpleNamespace(persistent=_Pers())
        gw = _GW()
        if fx.get("has_store"):
            gw.persistence = types.SimpleNamespace(coordination=_Coord())
        self._fn(gw, fx.get("key") or "k1")
        st = "swallowed" if fx.get("state_raises") else ("reset" if fx.get("has_state") else "none")
        if not fx.get("has_store"):
            sto = "none"
        elif fx.get("store_raises"):
            sto = "swallowed"
        else:
            sto = "reset"
        return "%s|%s|%s" % (st, sto, fx.get("key") or "k1")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
