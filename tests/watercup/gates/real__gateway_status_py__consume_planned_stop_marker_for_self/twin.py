"""twin for gateway/status.py:consume_planned_stop_marker_for_self."""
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
    PY_FN = "consume_planned_stop_marker_for_self"
    C_FN = "consume_planned_stop_marker_for_self"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import contextlib as _cl
        stub = types.ModuleType("hermes_cli.update_pause_record")
        stub._accepted_path = lambda p: p
        stub._mutex = lambda wait_s: _cl.nullcontext()
        saved_up = sys.modules.get("hermes_cli.update_pause_record")
        saved_path = mod._get_planned_stop_marker_path
        saved_pause = mod._update_pause_on_disk
        saved_consume = mod._consume_pid_marker_for_self
        saved_unlink = mod._unlink_quietly
        saved_checkpoint = getattr(mod, "_checkpoint_planned_stop", None)
        try:
            sys.modules["hermes_cli.update_pause_record"] = stub
            mod._get_planned_stop_marker_path = lambda: Path("/x/.gateway-planned-stop.json")
            mod._update_pause_on_disk = lambda: bool(fx.get("paused"))
            mod._consume_pid_marker_for_self = lambda path, ttl_s=None, on_consume=None: bool(fx.get("consume_result"))
            mod._unlink_quietly = lambda p: None
            if saved_checkpoint is not None:
                mod._checkpoint_planned_stop = lambda: None
            r = self._fn()
            return str(r)
        finally:
            if saved_up is None:
                sys.modules.pop("hermes_cli.update_pause_record", None)
            else:
                sys.modules["hermes_cli.update_pause_record"] = saved_up
            mod._get_planned_stop_marker_path = saved_path
            mod._update_pause_on_disk = saved_pause
            mod._consume_pid_marker_for_self = saved_consume
            mod._unlink_quietly = saved_unlink
            if saved_checkpoint is not None:
                mod._checkpoint_planned_stop = saved_checkpoint

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
