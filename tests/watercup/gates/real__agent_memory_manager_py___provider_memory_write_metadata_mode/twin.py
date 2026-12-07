"""twin for agent/memory_manager.py:_provider_memory_write_metadata_mode."""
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
    PY_MODULE = "agent/memory_manager.py"
    PY_FN = "_provider_memory_write_metadata_mode"
    C_FN = "_provider_memory_write_metadata_mode"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("MemoryManager")
        if owner_cls is None:
            for _v in vars(self._mod).values():
                if isinstance(_v, type) and "_provider_memory_write_metadata_mode" in vars(_v):
                    owner_cls = _v
                    break
        if owner_cls is None:
            return "noclass"
        provider = types.SimpleNamespace(on_memory_write=lambda a, b, c, metadata=None: None)
        return str(owner_cls._provider_memory_write_metadata_mode(provider))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
