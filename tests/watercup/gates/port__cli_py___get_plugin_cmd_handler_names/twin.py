"""twin for cli.py:_get_plugin_cmd_handler_names."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cli.py"
    PY_FN = "_get_plugin_cmd_handler_names"
    C_FN = "_get_plugin_cmd_handler_names"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.plugins")
        stub.get_plugin_commands = lambda: fx.get("commands") or {"a": 1}
        saved_plug = sys.modules.get("hermes_cli.plugins")
        try:
            if saved_plug is not None:
                _saved_gpc = getattr(saved_plug, "get_plugin_commands", None)
                saved_plug.get_plugin_commands = stub.get_plugin_commands
            else:
                sys.modules["hermes_cli.plugins"] = stub
                _saved_gpc = None
            return ",".join(sorted(self._fn()))
        finally:
            if saved_plug is None:
                sys.modules.pop("hermes_cli.plugins", None)
            elif _saved_gpc is not None:
                saved_plug.get_plugin_commands = _saved_gpc

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
