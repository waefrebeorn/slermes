"""twin for gateway/status.py:consume_takeover_marker_for_self."""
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
    PY_FN = "consume_takeover_marker_for_self"
    C_FN = "consume_takeover_marker_for_self"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_path = mod._get_takeover_marker_path
        saved_consume = mod._consume_pid_marker_for_self
        seen = {}
        try:
            mod._get_takeover_marker_path = lambda home=None: Path(fx.get("path_used") or "/x/.gateway-takeover.json")
            def _fake_consume(path, ttl_s=None, on_consume=None, keep=False):
                seen.update(path=str(path), ttl=ttl_s)
                return bool(fx.get("consume_result"))
            mod._consume_pid_marker_for_self = _fake_consume
            r = self._fn()
            return "%s|%s" % (r, str(seen.get("path") or "").replace("\\", "/"))
        finally:
            mod._get_takeover_marker_path = saved_path
            mod._consume_pid_marker_for_self = saved_consume

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
