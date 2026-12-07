"""twin for tools/terminal_tool.py:_safe_parse_import_env."""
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
    PY_MODULE = "tools/terminal_tool.py"
    PY_FN = "_safe_parse_import_env"
    C_FN = "_safe_parse_import_env"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved = os.environ.pop("NOPE_XYZ_ENV", None)
        try:
            return str(self._fn("NOPE_XYZ_ENV", fx.get("default", 7), int, "int"))
        finally:
            if saved is not None:
                os.environ["NOPE_XYZ_ENV"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
