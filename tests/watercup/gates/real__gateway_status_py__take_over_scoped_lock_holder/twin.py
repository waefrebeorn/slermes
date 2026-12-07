"""twin for gateway/status.py:take_over_scoped_lock_holder."""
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
    PY_FN = "take_over_scoped_lock_holder"
    C_FN = "take_over_scoped_lock_holder"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        from pathlib import Path as _P
        saved = {k: getattr(mod, k, None) for k in ("_validated_scoped_lock_gateway_owner", "_snapshot_gateway_children", "write_takeover_marker", "_terminate_verified_owner", "reap_gateway_children")}
        calls = []
        try:
            owner = (int(fx.get("owner_pid") or 4242), 111, _P("/home/u/.hermes")) if fx.get("has_owner") else None
            mod._validated_scoped_lock_gateway_owner = lambda record: owner
            def _snap(pid):
                calls.append("snapshot")
                return []
            mod._snapshot_gateway_children = _snap
            def _marker(pid, target_home=None, target_start_time=None):
                calls.append("marker")
                return bool(fx.get("marker_ok"))
            mod.write_takeover_marker = _marker
            def _term(pid, start, graceful_attempts=20, force_attempts=20):
                calls.append("terminate")
                return True
            mod._terminate_verified_owner = _term
            mod.reap_gateway_children = lambda children, parent_pid=None, timeout=5.0: 0
            r = self._fn({"pid": 1})
            return "%s|%s" % (r if r is not None else "none", ",".join(calls) or "validated")
        finally:
            for k, v in saved.items():
                if v is not None:
                    setattr(mod, k, v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
