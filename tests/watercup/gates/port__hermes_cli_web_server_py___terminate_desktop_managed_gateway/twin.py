"""twin for hermes_cli/web_server.py:_terminate_desktop_managed_gateway."""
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
    PY_FN = "_terminate_desktop_managed_gateway"
    C_FN = "_terminate_desktop_managed_gateway"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        gm = importlib.import_module("hermes_cli.web_server_gateway")
        gm._ACTION_PROCS.clear()
        class _Fake:
            terminated = False
            def poll(self):
                return None
            def terminate(self):
                type(self).terminated = True
        fake = _Fake()
        gm._ACTION_PROCS["gateway-restart"] = fake
        fn = self._fn or gm._terminate_desktop_managed_gateway
        fn()
        return str(fake.terminated)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
