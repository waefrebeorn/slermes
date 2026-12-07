"""twin for agent/conversation_compression.py:_refresh_persisted_compression_guards."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_compression.py"
    PY_FN = "_refresh_persisted_compression_guards"
    C_FN = "_refresh_persisted_compression_guards"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        calls = []
        class _Comp:
            def get_active_compression_failure_cooldown(self, refresh=False):
                calls.append("cooldown:%s" % refresh)
            def _load_fallback_compression_streak(self):
                calls.append("streak")
            def _load_ineffective_compression_count(self):
                calls.append("ineffective")
        self._fn(_Comp(), include_cooldown=bool(fx.get("include_cooldown")))
        return ",".join(calls)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
