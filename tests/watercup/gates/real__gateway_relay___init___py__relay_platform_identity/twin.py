"""twin for gateway/relay/__init__.py:relay_platform_identity."""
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
    PY_FN = "relay_platform_identity"
    C_FN = "relay_platform_identity"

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
            saved = _saveenv(["GATEWAY_RELAY_PLATFORMS", "GATEWAY_RELAY_BOT_IDS"])
            try:
                os.environ["GATEWAY_RELAY_PLATFORMS"] = "discord"
                os.environ["GATEWAY_RELAY_BOT_IDS"] = json.dumps({"discord": {"botId": "b1"}})
                a = mod.relay_platform_identity()
                return "%s:%s" % (a[0], a[1])
            finally:
                _restenv(saved)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
