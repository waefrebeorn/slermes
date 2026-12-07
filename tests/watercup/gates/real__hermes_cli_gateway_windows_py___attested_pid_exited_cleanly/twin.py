"""twin for hermes_cli/gateway_windows.py:_attested_pid_exited_cleanly."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway_windows.py"
    PY_FN = "_attested_pid_exited_cleanly"
    C_FN = "_attested_pid_exited_cleanly"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("gateway.lifecycle_ledger")
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        stub.get_lifecycle_sentinel_path = lambda home: td / "missing-sentinel.json"
        saved_ll = sys.modules.get("gateway.lifecycle_ledger")
        try:
            sys.modules["gateway.lifecycle_ledger"] = stub
            return str(self._fn(int(fx.get("pid") or 4242), fx.get("create_time"), td))
        finally:
            if saved_ll is None:
                sys.modules.pop("gateway.lifecycle_ledger", None)
            else:
                sys.modules["gateway.lifecycle_ledger"] = saved_ll

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
