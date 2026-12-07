"""twin for hermes_cli/kanban.py:_is_delegated_child_cli_mutation."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban.py"
    PY_FN = "_is_delegated_child_cli_mutation"
    C_FN = "_is_delegated_child_cli_mutation"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        args = types.SimpleNamespace(kanban_action=fx.get("action") or "list", boards_action=None)
        return str(self._fn(args))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
