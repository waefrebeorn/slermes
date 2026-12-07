"""twin for gateway/relay/adapter.py:_consume_prompt_response."""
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
    PY_FN = "_consume_prompt_response"
    C_FN = "_consume_prompt_response"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import asyncio as _asyncio
        R = object.__new__(_Sub)
        R._minted_here = lambda pid: False
        event = types.SimpleNamespace(prompt_response=fx.get("prompt_response"))
        return "1" if _asyncio.run(R._consume_prompt_response(event)) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
