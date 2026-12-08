"""twin for hermes_cli/web_server.py:_apply_ssh_owner_nonce."""
import asyncio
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
    PY_FN = "_apply_ssh_owner_nonce"
    C_FN = "_apply_ssh_owner_nonce"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        self._fn(None)
        return "%s:%s" % (self._mod._SSH_OWNER_NONCE, self._mod._SSH_RUNTIME_MARKER)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
