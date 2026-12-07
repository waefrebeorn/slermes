"""twin for gateway/relay/adapter.py:message_len_fn_for_chat."""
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
    PY_FN = "message_len_fn_for_chat"
    C_FN = "message_len_fn_for_chat"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        R = object.__new__(_Sub)
        R._descriptor_for_chat = lambda chat_id: types.SimpleNamespace(len_unit=fx.get("len_unit"))
        fn = R.message_len_fn_for_chat(fx.get("chat_id") or "")
        return str(fn(fx.get("text") or ""))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
