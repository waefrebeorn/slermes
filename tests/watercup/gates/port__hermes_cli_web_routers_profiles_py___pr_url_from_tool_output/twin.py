"""twin for hermes_cli/web_routers/profiles.py:_pr_url_from_tool_output."""
import json
import os
import sys
import tempfile
import threading
import types
from collections import OrderedDict
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_routers/profiles.py"
    PY_FN = "_pr_url_from_tool_output"
    C_FN = "_pr_url_from_tool_output"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return "None" if self._fn(fx.get("content") or "") is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
