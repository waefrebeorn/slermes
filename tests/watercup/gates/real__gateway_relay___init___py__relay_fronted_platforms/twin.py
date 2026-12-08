"""twin for gateway/relay/__init__.py:relay_fronted_platforms."""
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
    PY_FN = "relay_fronted_platforms"
    C_FN = "relay_fronted_platforms"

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
            orig_dis = mod.relay_explicitly_disabled
            try:
                os.environ["GATEWAY_RELAY_PLATFORMS"] = "discord,relay,telegram"
                os.environ.pop("GATEWAY_RELAY_BOT_IDS", None)
                mod.relay_explicitly_disabled = lambda: False
                a = mod.relay_fronted_platforms()
                mod.relay_explicitly_disabled = lambda: True
                b = mod.relay_fronted_platforms()
                return "%d:%s:%d" % (len(a), "discord" in a, len(b))
            finally:
                mod.relay_explicitly_disabled = orig_dis
                _restenv(saved)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
