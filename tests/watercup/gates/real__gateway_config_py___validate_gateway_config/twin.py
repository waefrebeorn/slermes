"""twin for gateway/config.py:_validate_gateway_config."""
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
    PY_MODULE = "gateway/config.py"
    PY_FN = "_validate_gateway_config"
    C_FN = "_validate_gateway_config"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cfg_cls = vars(self._mod).get("GatewayConfig")
        if cfg_cls is None:
            return "noclass"
        obj = object.__new__(cfg_cls)
        obj.platforms = {}
        try:
            r = self._fn(obj)
            return "returned" if r is None else "value"
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
