"""twin for hermes_cli/plugins.py:_resolve_block_from_details."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins.py"
    PY_FN = "_resolve_block_from_details"
    C_FN = "_resolve_block_from_details"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        details = types.SimpleNamespace(action=fx.get("action"), message=fx.get("message"), rule_key=fx.get("rule_key"))
        r = self._fn(details, fx.get("tool_name") or "mytool")
        return "None" if r is None else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
