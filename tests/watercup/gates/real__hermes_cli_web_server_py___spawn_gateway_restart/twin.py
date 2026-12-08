"""twin for hermes_cli/web_server.py:_spawn_gateway_restart."""
import asyncio
import contextlib
import importlib
import io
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
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "_spawn_gateway_restart"
    C_FN = "_spawn_gateway_restart"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        gm = importlib.import_module("hermes_cli.web_server_gateway")
        gm._ACTION_PROCS.clear()
        gm._ACTION_COMMANDS.clear()
        self._mod._LAST_GATEWAY_RESTART = None
        class _Fake:
            pid = 4242
            def poll(self):
                return None
        gm._spawn_hermes_action = lambda cmd, key: _Fake()
        r = self._fn(None)
        return "%s:%s" % (getattr(r[0], "pid", ""), r[1])


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
