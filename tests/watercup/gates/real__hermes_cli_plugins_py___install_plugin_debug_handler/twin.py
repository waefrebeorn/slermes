"""twin for hermes_cli/plugins.py:_install_plugin_debug_handler."""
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
    PY_FN = "_install_plugin_debug_handler"
    C_FN = "_install_plugin_debug_handler"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = (mod._PLUGINS_DEBUG, mod._DEBUG_HANDLER_INSTALLED)
        try:
            mod._PLUGINS_DEBUG = False
            mod._DEBUG_HANDLER_INSTALLED = False
            self._fn()
            return str(mod._DEBUG_HANDLER_INSTALLED)
        finally:
            mod._PLUGINS_DEBUG, mod._DEBUG_HANDLER_INSTALLED = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
