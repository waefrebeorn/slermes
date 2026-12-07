"""twin for hermes_cli/gateway_windows.py:_launch_elevated_install."""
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
    PY_FN = "_launch_elevated_install"
    C_FN = "_launch_elevated_install"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        snapshot = {}
        def _fake_launch(command, extra_args=None):
            calls.append((command, list(extra_args or [])))
            snapshot["handoff"] = os.environ.get("HERMES_GATEWAY_ELEVATED_HANDOFF")
            snapshot["start_now"] = os.environ.get("HERMES_GATEWAY_INSTALL_START_NOW")
            return True
        saved_launch = getattr(mod, "_launch_elevated_gateway_command", None)
        try:
            if saved_launch is not None:
                mod._launch_elevated_gateway_command = _fake_launch
            r = self._fn(start_now=bool(fx.get("start_now")))
            return "%s|%s|%s" % (r, snapshot.get("handoff"), snapshot.get("start_now"))
        finally:
            if saved_launch is not None:
                mod._launch_elevated_gateway_command = saved_launch

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
