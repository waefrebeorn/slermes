"""twin for gateway/relay/adapter.py:_with_format_hints_for_chat."""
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
    PY_FN = "_with_format_hints_for_chat"
    C_FN = "_with_format_hints_for_chat"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        R = object.__new__(_Sub)
        R._descriptor_for_chat = lambda chat_id: types.SimpleNamespace(label=fx.get("desc_label"))
        R._chat_platform = lambda chat_id: fx.get("chat_platform")
        R._format_hints = lambda descriptor, platform: ({"rich_blocks": True} if fx.get("has_hints") else None)
        r = R._with_format_hints_for_chat(fx.get("chat_id") or "c1", fx.get("metadata"))
        if r and r.get("format_hints"):
            return "stamped"
        if r and "format_hints" in (fx.get("metadata") or {}):
            return "existing"
        return "plain"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
