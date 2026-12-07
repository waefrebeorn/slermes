"""twin for hermes_cli/gateway_windows.py:_prompt_install_choices."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway_windows.py"
    PY_FN = "_prompt_install_choices"
    C_FN = "_prompt_install_choices"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_choice = getattr(mod, "_install_choice_from_env", None)
        try:
            if saved_choice is not None:
                mod._install_choice_from_env = lambda name: fx.get("env_choices", {}).get(name)
            a, b = self._fn()
            return "%s|%s" % (a, b)
        finally:
            if saved_choice is not None:
                mod._install_choice_from_env = saved_choice

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
