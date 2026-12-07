"""twin for hermes_cli/gateway.py:_run_systemctl."""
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
    PY_FN = "_run_systemctl"
    C_FN = "_run_systemctl"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import subprocess as _sp
        saved_cmd = mod._systemctl_cmd
        saved_run = _sp.run
        seen = {}
        try:
            mod._systemctl_cmd = lambda system=False: fx.get("cmd") or ["systemctl"]
            def _fake_run(argv, **kw):
                seen.update(argv=list(argv))
                if fx.get("raise_fnf"):
                    raise FileNotFoundError("systemctl")
                return types.SimpleNamespace(returncode=int(fx.get("returncode") or 0), stdout="", stderr="")
            _sp.run = _fake_run
            try:
                r = self._fn(list(fx.get("args") or ["is-active", "hermes-gateway"]), system=bool(fx.get("system")))
                return "rc:%s|%s" % (r.returncode, (seen.get("argv") or [""])[0])
            except Exception as e:
                return "raise:%s" % type(e).__name__
        finally:
            mod._systemctl_cmd = saved_cmd
            _sp.run = saved_run

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
