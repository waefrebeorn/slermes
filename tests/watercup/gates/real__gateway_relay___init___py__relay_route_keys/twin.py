"""twin for gateway/relay/__init__.py:relay_route_keys."""
import io
import json
import logging
import os
import queue
import re
import sqlite3
import sys
import tempfile
import threading
import time
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/relay/__init__.py"
    PY_FN = "relay_route_keys"
    C_FN = "relay_route_keys"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            def _saveenv(keys):
                return {k: os.environ.get(k) for k in keys}
            def _restenv(saved):
                for _k, _v in saved.items():
                    if _v is None:
                        os.environ.pop(_k, None)
                    else:
                        os.environ[_k] = _v
            mod = self._mod
            saved = _saveenv(["GATEWAY_RELAY_ROUTE_KEYS"])
            orig_gw = mod._gateway_cfg
            try:
                os.environ.pop("GATEWAY_RELAY_ROUTE_KEYS", None)
                mod._gateway_cfg = lambda: {"relay_route_keys": [" a ", "b", ""]}
                a = mod.relay_route_keys()
                os.environ["GATEWAY_RELAY_ROUTE_KEYS"] = "x, y"
                b = mod.relay_route_keys()
                return "%s|%s" % (",".join(a), ",".join(b))
            finally:
                mod._gateway_cfg = orig_gw
                _restenv(saved)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
