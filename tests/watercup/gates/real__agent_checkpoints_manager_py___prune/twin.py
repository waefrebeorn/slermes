"""twin for agent/checkpoints/manager.py:_prune."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/checkpoints/manager.py"
    PY_FN = "_prune"
    C_FN = "_prune"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_prune" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        stub = types.ModuleType("agent.checkpoints.pruning")
        class _Pruner:
            def __init__(self, *a):
                pass
            def trim(self, ref, max_snapshots):
                pass
            def drop_one_round(self, cap):
                return False
        stub.Pruner = _Pruner
        stub.PruneError = type("PruneError", (Exception,), {})
        saved = sys.modules.get("agent.checkpoints.pruning")
        obj = object.__new__(owner_cls)
        obj.max_snapshots = 10
        obj.max_total_size_mb = 100
        base = Path(tempfile.mkdtemp())
        try:
            sys.modules["agent.checkpoints.pruning"] = stub
            r = obj._prune(base / "store", str(base), "HEAD")
            return "returned" if r is None else "value"
        finally:
            if saved is None:
                sys.modules.pop("agent.checkpoints.pruning", None)
            else:
                sys.modules["agent.checkpoints.pruning"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
