"""twin for agent/auxiliary_client.py:begin_timeout_cleanup."""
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
    PY_FN = "begin_timeout_cleanup"
    C_FN = "auxc_cancel_decision_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        results = list(fx.get("source") or [])
        def _src():
            r = results.pop(0) if results else {"result": False}
            if isinstance(r, dict) and r.get("raises"):
                raise RuntimeError("boom")
            return r.get("result") if isinstance(r, dict) else r
        dec = mod._AuxiliaryCancellationDecision(_src)
        out = []
        for op in fx.get("ops") or []:
            if op == "call":
                out.append("1" if dec() else "0")
            elif op == "begin":
                out.append("1" if dec.begin_timeout_cleanup() else "0")
        return ",".join(out)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
