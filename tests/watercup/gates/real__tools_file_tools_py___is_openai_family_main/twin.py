"""twin for tools/file_tools.py:_is_openai_family_main."""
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
    PY_FN = "_is_openai_family_main"
    C_FN = "_is_openai_family_main"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        ac = importlib.import_module("agent.auxiliary_client")
        ac._read_main_provider = lambda: "openai"
        ac._read_main_model = lambda: "gpt-x"
        return str(self._fn())


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
