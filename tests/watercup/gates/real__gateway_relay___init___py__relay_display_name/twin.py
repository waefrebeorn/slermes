"""twin for gateway/relay/__init__.py:relay_display_name."""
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
    PY_FN = "relay_display_name"
    C_FN = "relay_display_name"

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
            saved_env = _saveenv(["GATEWAY_RELAY_DISPLAY_NAME"])
            saved_skin = sys.modules.get("hermes_cli.skin_engine")
            state = {"name": "Hermes Agent"}
            fake_skin = types.ModuleType("hermes_cli.skin_engine")
            fake_skin.get_active_skin = lambda: types.SimpleNamespace(get_branding=lambda k, d="": state["name"])
            try:
                sys.modules["hermes_cli.skin_engine"] = fake_skin
                os.environ["GATEWAY_RELAY_DISPLAY_NAME"] = "  My Agent  "
                a = mod.relay_display_name()
                os.environ.pop("GATEWAY_RELAY_DISPLAY_NAME", None)
                b = mod.relay_display_name()
                state["name"] = "Custom Name"
                c = mod.relay_display_name()
                return "%s|%s|%s" % (a, b, c)
            finally:
                _restenv(saved_env)
                if saved_skin is None:
                    sys.modules.pop("hermes_cli.skin_engine", None)
                else:
                    sys.modules["hermes_cli.skin_engine"] = saved_skin
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
