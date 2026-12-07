"""twin for gateway/relay/adapter.py:_descriptor_for_chat."""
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
    PY_FN = "_descriptor_for_chat"
    C_FN = "_descriptor_for_chat"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        R = object.__new__(_Sub)
        R._platform_by_chat = dict(fx.get("platform_by_chat") or {})
        R.descriptor = types.SimpleNamespace(label=fx.get("primary_label"))
        per = fx.get("per_platform_label")
        R._negotiated_descriptor = lambda platform: types.SimpleNamespace(label=per) if per is not None else None
        r = R._descriptor_for_chat(fx.get("chat_id") or "")
        return r.label

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
