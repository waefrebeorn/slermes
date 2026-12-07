"""twin for hermes_cli/main.py:cmd_config."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main.py"
    PY_FN = "cmd_config"
    C_FN = "mn_cmd_config"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.config")
        calls = []
        def _cfg(args):
            calls.append(getattr(args, "subcommand", None))
            if fx.get("raise_runtime"):
                raise RuntimeError("bad config")
        stub.config_command = _cfg
        saved_c = sys.modules.get("hermes_cli.config")
        try:
            sys.modules["hermes_cli.config"] = stub
            args = types.SimpleNamespace(subcommand=fx.get("subcommand"))
            try:
                self._fn(args)
                return "called:%s" % (calls[0] if calls else "")
            except SystemExit as e:
                return "exit:%s" % e.code
        finally:
            if saved_c is None:
                sys.modules.pop("hermes_cli.config", None)
            else:
                sys.modules["hermes_cli.config"] = saved_c

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
