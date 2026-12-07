"""twin for agent/auxiliary_client.py:__getattr__."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "__getattr__"
    C_FN = "auxc_probe_stub_getattr_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = mod._AuxProbeClientStub()
        try:
            getattr(stub, fx.get("attr") or "")
            return "ok"
        except RuntimeError:
            return "raise:" + (fx.get("attr") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
