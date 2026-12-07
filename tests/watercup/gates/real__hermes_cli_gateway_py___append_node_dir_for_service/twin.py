"""twin for hermes_cli/gateway.py:_append_node_dir_for_service."""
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
    PY_FN = "_append_node_dir_for_service"
    C_FN = "_append_node_dir_for_service"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._pm_managed_node_dirs
        try:
            mod._pm_managed_node_dirs = lambda home: list(fx.get("managed_dirs") or [])
            entries = list(fx.get("path_entries") or [])
            self._fn(entries, Path("/hermes/root"))
            return ",".join(entries)
        finally:
            mod._pm_managed_node_dirs = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
