"""twin for gateway/relay/__init__.py:relay_relevance_policy."""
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
    PY_FN = "relay_relevance_policy"
    C_FN = "relay_relevance_policy"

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
            saved_env = _saveenv(["DISCORD_ALLOW_BOTS"])
            orig_cfg = mod._load_cfg
            try:
                mod._load_cfg = lambda: {"discord": {"require_mention": False, "free_response_channels": ["general"]}}
                os.environ["DISCORD_ALLOW_BOTS"] = "all"
                a = mod.relay_relevance_policy("discord")
                mod._load_cfg = lambda: {}
                os.environ.pop("DISCORD_ALLOW_BOTS", None)
                b = mod.relay_relevance_policy("telegram")
                c = mod.relay_relevance_policy("relay")
                return "%s:%s:%s:%s:%s" % (a["requireAddress"], ",".join(a["freeResponseScopes"]), a["allowOtherBots"], a["platform"], str(b) + str(c))
            finally:
                mod._load_cfg = orig_cfg
                _restenv(saved_env)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
