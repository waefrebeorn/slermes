"""twin for gateway/relay/__init__.py:_relay_bot_ids_map."""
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
    PY_FN = "_relay_bot_ids_map"
    C_FN = "_relay_bot_ids_map"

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
            saved = _saveenv(["GATEWAY_RELAY_BOT_IDS"])
            try:
                os.environ["GATEWAY_RELAY_BOT_IDS"] = "{\"discord\": {\"botId\": \"b1\"}}"
                a = mod._relay_bot_ids_map()
                os.environ["GATEWAY_RELAY_BOT_IDS"] = "{bad json"
                b = mod._relay_bot_ids_map()
                os.environ["GATEWAY_RELAY_BOT_IDS"] = "[1, 2]"
                c = mod._relay_bot_ids_map()
                return "%s:%d:%d" % (a.get("discord", {}).get("botId"), len(b), len(c))
            finally:
                _restenv(saved)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
