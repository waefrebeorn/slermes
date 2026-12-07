"""twin for gateway/platforms/api_server.py:_publish_turn_process_ownership."""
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
    PY_FN = "_publish_turn_process_ownership"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import itertools as _it
        reg_stub = types.ModuleType("tools.process_registry")
        reg_stub.process_registry = types.SimpleNamespace(snapshot_running_ids=lambda tid: fx.get("baseline"))
        saved_mod = sys.modules.get("tools.process_registry")
        saved_epochs = dict(mod._TURN_PROCESS_EPOCHS)
        agent = types.SimpleNamespace()
        counter = _it.count(int(fx.get("epoch") or 0))
        saved_counter = mod._TURN_PROCESS_EPOCH_COUNTER
        try:
            sys.modules["tools.process_registry"] = reg_stub
            mod._TURN_PROCESS_EPOCH_COUNTER = counter
            self._fn(agent, fx.get("task_id") or "")
            base = agent._gateway_turn_process_baseline
            return "%d|%s|%s" % (agent._gateway_turn_process_epoch, agent._gateway_turn_process_task_id, ",".join(sorted(str(x) for x in base)) if base else "BASEEMPTY")
        finally:
            mod._TURN_PROCESS_EPOCH_COUNTER = saved_counter
            mod._TURN_PROCESS_EPOCHS.clear()
            mod._TURN_PROCESS_EPOCHS.update(saved_epochs)
            if saved_mod is None:
                sys.modules.pop("tools.process_registry", None)
            else:
                sys.modules["tools.process_registry"] = saved_mod

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
