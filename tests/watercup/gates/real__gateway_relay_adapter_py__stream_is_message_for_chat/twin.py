"""twin for gateway/relay/adapter.py:stream_is_message_for_chat."""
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
    PY_FN = "stream_is_message_for_chat"
    C_FN = "stream_is_message_for_chat"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        R = object.__new__(_Sub)
        R._descriptor_for_chat = lambda chat_id: types.SimpleNamespace(platform=fx.get("platform"))
        return "1" if R.stream_is_message_for_chat(fx.get("chat_id") or "c1") else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
