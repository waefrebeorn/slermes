"""twin for agent/relay_llm.py:_preserve_pending_provider_chunks."""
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
    PY_FN = "_preserve_pending_provider_chunks"
    C_FN = "_preserve_pending_provider_chunks"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("ManagedLlmStream")
        if owner_cls is None:
            for _v in vars(self._mod).values():
                if isinstance(_v, type) and "_preserve_pending_provider_chunks" in vars(_v):
                    owner_cls = _v
                    break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._raw_chunks = [("enc", "raw1")]
        obj._loop = None
        obj._stream = None
        obj._raw_stream_resource = None
        obj._accept_chunk = None
        obj._defer_logical_completion = False
        obj._prefetched_chunks = []
        obj._closed = False
        obj._logical = None
        obj._logical_model_name = None
        obj._logical_provider_name = None
        obj._preserve_pending_provider_chunks()
        return str(next(obj._stream))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
