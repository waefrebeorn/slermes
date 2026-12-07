"""twin for gateway/relay/adapter.py:_with_status_thread_anchor."""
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
    PY_FN = "_with_status_thread_anchor"
    C_FN = "_with_status_thread_anchor"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        R = object.__new__(_Sub)
        R._platform_by_chat = dict(fx.get("platform_by_chat") or {})
        R._chat_type_by_chat = dict(fx.get("chat_type_by_chat") or {})
        R._last_inbound_ts_by_chat = dict(fx.get("last_ts_by_chat") or {})
        r = R._with_status_thread_anchor(fx.get("chat_id") or "c1", fx.get("metadata"), fx.get("anchor"))
        return str(r.get("thread_id") or r.get("thread_ts") or "none")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
