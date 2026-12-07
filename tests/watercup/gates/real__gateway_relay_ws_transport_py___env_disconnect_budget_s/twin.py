"""twin for gateway/relay/ws_transport.py:_env_disconnect_budget_s."""
import asyncio
import contextlib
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
    PY_MODULE = "gateway/relay/ws_transport.py"
    PY_FN = "_env_disconnect_budget_s"
    C_FN = "_env_disconnect_budget_s"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        os.environ.pop("HERMES_GATEWAY_ADAPTER_DISCONNECT_TIMEOUT", None)
        return str(self._fn())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
