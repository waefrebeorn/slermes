"""twin for gateway/status.py:_record_matches_live_gateway_pid."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/status.py"
    PY_FN = "_record_matches_live_gateway_pid"
    C_FN = "_record_matches_live_gateway_pid"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_cmd = mod._read_process_cmdline
        saved_host = mod._host_gateway_serves_home
        saved_belong = mod._command_line_belongs_to_profile
        rec = {"kind": "hermes-gateway", "argv": ["python", "-m", "hermes_cli.main", "gateway", "run"]} if fx.get("record_looks") else {"kind": "other", "argv": []}
        try:
            mod._read_process_cmdline = lambda pid: fx.get("live_cmdline")
            mod._host_gateway_serves_home = lambda pid, home: bool(fx.get("host_serves"))
            mod._command_line_belongs_to_profile = lambda cmd, home: bool(fx.get("belongs"))
            kw = {}
            if fx.get("has_expected_home"):
                kw["expected_home"] = Path("/home/u/.hermes")
            return "1" if self._fn(rec, int(fx.get("pid") or 4242), **kw) else "0"
        finally:
            mod._read_process_cmdline = saved_cmd
            mod._host_gateway_serves_home = saved_host
            mod._command_line_belongs_to_profile = saved_belong

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
