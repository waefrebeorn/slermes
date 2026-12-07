"""twin for gateway/platforms/api_server.py:_reap_disconnected_agent_processes."""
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
    PY_FN = "_reap_disconnected_agent_processes"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import gateway.run as _grun
        import threading as _th
        import time as _time
        agent = types.SimpleNamespace(_gateway_turn_process_task_id=fx.get("task_id") or "", _gateway_turn_process_baseline=(frozenset(fx.get("baseline") or []) if fx.get("has_task") else None), _gateway_turn_process_epoch=fx.get("epoch"))
        seen = {}
        def _reap(task_id, baseline, source=None, is_still_current=None):
            seen.update(task_id=task_id, baseline=sorted(baseline or []), source=source, still=is_still_current() if callable(is_still_current) else None)
        saved = _grun._reap_gateway_turn_processes
        saved_epochs = dict(mod._TURN_PROCESS_EPOCHS)
        try:
            _grun._reap_gateway_turn_processes = _reap
            mod._TURN_PROCESS_EPOCHS.clear()
            mod._TURN_PROCESS_EPOCHS.update(dict(fx.get("epochs") or {}))
            self._fn(agent)
            for _i in range(100):
                if seen:
                    break
                _time.sleep(0.01)
            if not seen:
                return "none"
            return "reaped|%s|%s|%s|%s" % (seen.get("task_id"), ",".join(seen.get("baseline") or []), seen.get("source"), seen.get("still"))
        finally:
            _grun._reap_gateway_turn_processes = saved
            mod._TURN_PROCESS_EPOCHS.clear()
            mod._TURN_PROCESS_EPOCHS.update(saved_epochs)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
