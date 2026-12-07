"""twin for gateway/relay/adapter.py:_resolve_reply_to_for_send."""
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
    PY_FN = "_resolve_reply_to_for_send"
    C_FN = "_resolve_reply_to_for_send"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        R = object.__new__(_Sub)
        R._platform_by_chat = dict(fx.get("platform_by_chat") or {})
        R._chat_type_by_chat = dict(fx.get("chat_type_by_chat") or {})
        R._effective_reply_in_thread = lambda: bool(fx.get("reply_in_thread"))
        r = R._resolve_reply_to_for_send(fx.get("chat_id") or "c1", fx.get("reply_to"), fx.get("metadata"))
        return r if r else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
