"""twin for agent/auxiliary_client.py:_reset_aux_semaphores."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_reset_aux_semaphores"
    C_FN = "_reset_aux_semaphores"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_s = dict(mod._aux_sync_semaphores)
        saved_a = dict(mod._aux_async_semaphores)
        try:
            mod._aux_sync_semaphores["k"] = object()
            mod._aux_async_semaphores["k"] = object()
            self._fn()
            return "%d|%d" % (len(mod._aux_sync_semaphores), len(mod._aux_async_semaphores))
        finally:
            mod._aux_sync_semaphores.clear()
            mod._aux_sync_semaphores.update(saved_s)
            mod._aux_async_semaphores.clear()
            mod._aux_async_semaphores.update(saved_a)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
