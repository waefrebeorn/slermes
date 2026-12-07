"""twin for hermes_cli/plugins.py:set_gateway_message_injector."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins.py"
    PY_FN = "set_gateway_message_injector"
    C_FN = "set_gateway_message_injector"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "set_gateway_message_injector" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        obj._gateway_message_injector = None
        owner = object()
        obj.set_gateway_message_injector(owner, lambda **kw: True)
        return str(obj.has_gateway_message_injector)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
