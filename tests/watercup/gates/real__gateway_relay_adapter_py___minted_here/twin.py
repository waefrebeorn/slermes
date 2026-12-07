"""twin for gateway/relay/adapter.py:_minted_here."""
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
    PY_FN = "_minted_here"
    C_FN = "_minted_here"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        R = object.__new__(_Sub)
        R._prompt_owner_nonce = fx.get("nonce")
        return "1" if R._minted_here(fx.get("prompt_id") or "") else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
