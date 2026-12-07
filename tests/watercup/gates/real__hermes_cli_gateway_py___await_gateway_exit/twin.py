"""twin for hermes_cli/gateway.py:_await_gateway_exit."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway.py"
    PY_FN = "_await_gateway_exit"
    C_FN = "_await_gateway_exit"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        seqs = {int(k): list(v) for k, v in (fx.get("exists_seqs") or {}).items()}
        calls = {"sleep": 0}
        def _exists(pid):
            s = seqs.get(pid) or []
            return s.pop(0) if s else False
        def _sleep(s):
            calls["sleep"] += 1
        r = self._fn(list(fx.get("pids") or []), pid_exists=_exists, sleep=_sleep, grace_s=float(fx.get("grace_s") or 3.0), poll_s=float(fx.get("poll_s") or 1.0))
        return "%s|sleeps:%d" % (",".join(str(p) for p in r), calls["sleep"])

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
