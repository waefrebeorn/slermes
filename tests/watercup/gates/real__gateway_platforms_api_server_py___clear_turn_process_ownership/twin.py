"""twin for gateway/platforms/api_server.py:_clear_turn_process_ownership."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/api_server.py"
    PY_FN = "_clear_turn_process_ownership"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        agent = types.SimpleNamespace(_gateway_turn_process_task_id=fx.get("task_id") or "", _gateway_turn_process_epoch=fx.get("epoch"), _gateway_turn_process_baseline=frozenset({1, 2}))
        saved = dict(mod._TURN_PROCESS_EPOCHS)
        try:
            mod._TURN_PROCESS_EPOCHS.clear()
            mod._TURN_PROCESS_EPOCHS.update({k: v for k, v in (fx.get("epochs") or {}).items()})
            self._fn(agent)
            remaining = ",".join(sorted(mod._TURN_PROCESS_EPOCHS.keys()))
            return "%s|%r|%r" % (remaining, agent._gateway_turn_process_task_id, agent._gateway_turn_process_epoch)
        finally:
            mod._TURN_PROCESS_EPOCHS.clear()
            mod._TURN_PROCESS_EPOCHS.update(saved)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
