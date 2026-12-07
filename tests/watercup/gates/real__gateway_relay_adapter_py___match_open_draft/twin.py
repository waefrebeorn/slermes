"""twin for gateway/relay/adapter.py:_match_open_draft."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/relay/adapter.py"
    PY_FN = "_match_open_draft"
    C_FN = "_match_open_draft"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        R = object.__new__(_Sub)
        R._open_draft_by_chat = {k: {"x": 1} for k in (fx.get("open_keys") or [])}
        r = R._match_open_draft(fx.get("chat_id") or "", fx.get("metadata"))
        return r if r else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
