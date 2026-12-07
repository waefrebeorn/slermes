"""twin for gateway/relay/adapter.py:supports_draft_streaming."""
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
    PY_FN = "supports_draft_streaming"
    C_FN = "supports_draft_streaming"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        R = object.__new__(_Sub)
        desc = types.SimpleNamespace(supports_draft_streaming=bool(fx.get("desc_supports_draft")), supported_ops=(["draft"] if fx.get("has_draft_op") else []), platform=fx.get("desc_platform"))
        R.descriptor = desc
        R._descriptor_for_chat = lambda chat_id: desc
        R._chat_platform = lambda chat_id: fx.get("chat_platform")
        R._slack_unfurl_hints = lambda platform: ({"unfurl_links": True} if fx.get("has_unfurl_hints") else None)
        return "1" if R.supports_draft_streaming(chat_id=fx.get("chat_id")) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
