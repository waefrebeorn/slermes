"""twin for hermes_cli/main.py:cmd_chat."""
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
    PY_FN = "cmd_chat"
    C_FN = "cmd_chat"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        sj_stub = types.ModuleType("hermes_cli.stream_json")
        sj_stub.stream_json_requested = lambda args: bool(fx.get("stream_json"))
        gw_stub = types.ModuleType("hermes_cli.gateway_chat_startup")
        gw_stub.launch_gateway_chat = lambda args: fx.get("launch_rc")
        saved_sj = sys.modules.get("hermes_cli.stream_json")
        saved_gw = sys.modules.get("hermes_cli.gateway_chat_startup")
        try:
            sys.modules["hermes_cli.stream_json"] = sj_stub
            sys.modules["hermes_cli.gateway_chat_startup"] = gw_stub
            try:
                self._fn(types.SimpleNamespace(tag="a"))
                return "returned"
            except SystemExit as e:
                return "exit:%s" % e.code
        finally:
            if saved_sj is None:
                sys.modules.pop("hermes_cli.stream_json", None)
            else:
                sys.modules["hermes_cli.stream_json"] = saved_sj
            if saved_gw is None:
                sys.modules.pop("hermes_cli.gateway_chat_startup", None)
            else:
                sys.modules["hermes_cli.gateway_chat_startup"] = saved_gw

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
