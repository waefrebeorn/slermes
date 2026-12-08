"""twin for agent/context_engine.py:get_tool_schemas."""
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
    PY_FN = "get_tool_schemas"
    C_FN = "get_tool_schemas"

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
        return str(obj.get_tool_schemas())


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
