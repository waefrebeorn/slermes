"""twin for gateway/relay/adapter.py:prefers_fresh_final_streaming."""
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
    PY_FN = "prefers_fresh_final_streaming"
    C_FN = "prefers_fresh_final_streaming"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        R = object.__new__(_Sub)
        R._platform_by_chat = dict(fx.get("platform_by_chat") or {})
        R.descriptor = types.SimpleNamespace(platform=fx.get("desc_platform"))
        R._slack_unfurl_hints = lambda platform: ({"unfurl_links": True} if fx.get("hint_true") else ({"unfurl_links": False} if fx.get("has_hints") else None))
        return "1" if R.prefers_fresh_final_streaming(fx.get("content") or "", fx.get("metadata"), fx.get("chat_id")) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
