"""twin for agent/context_engine.py:on_turn_complete."""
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
    PY_MODULE = "agent/context_engine.py"
    PY_FN = "on_turn_complete"
    C_FN = "on_turn_complete"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("ContextEngine")
        if owner_cls is None:
            return "noclass"
        class _Impl(owner_cls):
            @property
            def name(self):
                return "impl"
            def update_from_response(self, usage):
                return None
            def should_compress(self, prompt_tokens=None):
                return False
            def compress(self, messages, **kw):
                return messages
        obj = object.__new__(_Impl)
        r = obj.on_turn_complete(fx.get("messages") or [])
        return str(r)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
