"""twin for tools/file_tools.py:_patch_schema_overrides."""
import importlib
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
    PY_MODULE = "tools/file_tools.py"
    PY_FN = "_patch_schema_overrides"
    C_FN = "_patch_schema_overrides"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        self._mod._is_openai_family_main = lambda: False
        return str(self._fn())


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
