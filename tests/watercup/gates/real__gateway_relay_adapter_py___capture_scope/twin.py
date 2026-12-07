"""twin for gateway/relay/adapter.py:_capture_scope."""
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
    PY_FN = "_capture_scope"
    C_FN = "_capture_scope"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        R = object.__new__(_Sub)
        R._platform_by_chat = {}
        R._dm_user_by_chat = {}
        R._scope_by_chat = {}
        R._chat_type_by_chat = {}
        pre = fx.get("preexisting") or {}
        if pre.get("platform"):
            R._platform_by_chat["c1"] = pre["platform"]
        if pre.get("user_id"):
            R._dm_user_by_chat["c1"] = pre["user_id"]
        if pre.get("scope_id"):
            R._scope_by_chat["c1"] = pre["scope_id"]
        src = types.SimpleNamespace(chat_id=fx.get("chat_id"), platform=fx.get("platform"), user_id=fx.get("user_id"), scope_id=fx.get("scope_id"), chat_type=fx.get("chat_type"))
        event = types.SimpleNamespace(source=src)
        R._capture_scope(event, fill_only=bool(fx.get("fill_only")))
        parts = []
        if R._platform_by_chat.get("c1"):
            parts.append("platform=" + str(R._platform_by_chat["c1"]))
        if R._dm_user_by_chat.get("c1"):
            parts.append("user=" + str(R._dm_user_by_chat["c1"]))
        if R._scope_by_chat.get("c1"):
            parts.append("scope=" + str(R._scope_by_chat["c1"]))
        return ";".join(parts) if parts else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
