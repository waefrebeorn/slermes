"""twin for tools/vision_tools.py:_should_use_native_vision_fast_path."""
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
    PY_MODULE = "tools/vision_tools.py"
    PY_FN = "_should_use_native_vision_fast_path"
    C_FN = "_should_use_native_vision_fast_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        ac = importlib.import_module("agent.auxiliary_client")
        ac._read_main_provider = lambda: "anthropic"
        ac._read_main_model = lambda: "claude-x"
        cc = importlib.import_module("hermes_cli.config")
        cc.load_config = lambda: {}
        return str(self._fn())


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
