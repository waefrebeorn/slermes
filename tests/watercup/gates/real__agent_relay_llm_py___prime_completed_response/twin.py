"""twin for agent/relay_llm.py:_prime_completed_response."""
import asyncio
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/relay_llm.py"
    PY_FN = "_prime_completed_response"
    C_FN = "_prime_completed_response"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("ManagedLlmStream")
        if owner_cls is None:
            for _v in vars(self._mod).values():
                if isinstance(_v, type) and "_prime_completed_response" in vars(_v):
                    owner_cls = _v
                    break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._closed = True
        obj._prefetched_chunks = []
        r = obj._prime_completed_response()
        return "returned" if r is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
