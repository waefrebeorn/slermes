"""twin for gateway/relay/adapter.py:_inbound_dedupe_key."""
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
    PY_FN = "_inbound_dedupe_key"
    C_FN = "_inbound_dedupe_key"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        plat = fx.get("platform")
        if fx.get("platform_is_enum"):
            plat = types.SimpleNamespace(value=fx.get("platform"))
        src = types.SimpleNamespace(platform=plat, chat_id=fx.get("chat_id"))
        event = types.SimpleNamespace(source=src, message_id=fx.get("message_id"))
        R = object.__new__(_Sub)
        r = R._inbound_dedupe_key(event)
        return r if r else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
