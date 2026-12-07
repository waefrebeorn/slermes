"""twin for hermes_cli/plugins_cmd.py:ensure_basic_auth_plugin_enabled_in_config."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins_cmd.py"
    PY_FN = "ensure_basic_auth_plugin_enabled_in_config"
    C_FN = "ensure_basic_auth_plugin_enabled_in_config"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("cfg") or {}))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
