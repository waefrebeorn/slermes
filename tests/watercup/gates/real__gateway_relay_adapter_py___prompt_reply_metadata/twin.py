"""twin for gateway/relay/adapter.py:_prompt_reply_metadata."""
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
    PY_FN = "_prompt_reply_metadata"
    C_FN = "_prompt_reply_metadata"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        R = object.__new__(_Sub)
        event = types.SimpleNamespace(source=types.SimpleNamespace(thread_id=fx.get("thread_id")))
        r = R._prompt_reply_metadata(event)
        return "|".join("%s=%s" % (k, v) for k, v in r.items())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
