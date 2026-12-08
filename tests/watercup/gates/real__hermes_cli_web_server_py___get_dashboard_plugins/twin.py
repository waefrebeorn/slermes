"""twin for hermes_cli/web_server.py:_get_dashboard_plugins."""
import asyncio
import contextlib
import importlib
import io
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
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "_get_dashboard_plugins"
    C_FN = "_get_dashboard_plugins"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        pp = importlib.import_module("hermes_cli.web_server_plugin_profiles")
        pp.secondary_profile_home = lambda: None
        self._mod._discover_dashboard_plugins = lambda: [{"_dir": "x", "name": "fake"}]
        self._mod._dashboard_plugins_cache = None
        r = self._fn(False)
        return "%d:%s" % (len(r), r[0].get("name") if r else "")


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
