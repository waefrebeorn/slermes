"""twin for hermes_cli/kanban_db.py:_assert_not_delegated_child_mutation."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db.py"
    PY_FN = "_assert_not_delegated_child_mutation"
    C_FN = "_assert_not_delegated_child_mutation"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("agent.delegation_context")
        stub.kanban_path_is_fenced = lambda path: bool(fx.get("fenced"))
        saved_dc = sys.modules.get("agent.delegation_context")
        try:
            sys.modules["agent.delegation_context"] = stub
            try:
                self._fn(fx.get("path") or "/tmp/board.db")
                return "ok"
            except PermissionError:
                return "raise:PermissionError"
        finally:
            if saved_dc is None:
                sys.modules.pop("agent.delegation_context", None)
            else:
                sys.modules["agent.delegation_context"] = saved_dc

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
