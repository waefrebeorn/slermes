"""twin for agent/plugin_llm.py:_resolve_task_ownership."""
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
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/plugin_llm.py"
    PY_FN = "_resolve_task_ownership"
    C_FN = "_resolve_task_ownership"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved = {}
            for _k in ("hermes_cli.plugins", "hermes_cli.main_provider_setup"):
                saved[_k] = sys.modules.get(_k)
            _pm = types.ModuleType("hermes_cli.plugins")
            _pm.get_plugin_auxiliary_tasks = lambda: [{"key": "my-task", "plugin": "p1"}, {"key": "other-task", "plugin": "p2"}, {"key": "", "plugin": "p1"}, {"plugin": "p1"}]
            _sm = types.ModuleType("hermes_cli.main_provider_setup")
            _sm._AUX_TASKS = [("builtin-task", "Builtin", "desc")]
            try:
                sys.modules["hermes_cli.plugins"] = _pm
                sys.modules["hermes_cli.main_provider_setup"] = _sm
                owned, builtin = mod._resolve_task_ownership("p1")
                return "%s|%s" % (",".join(sorted(owned)), ",".join(sorted(builtin)))
            finally:
                for _k, _v in saved.items():
                    if _v is None:
                        sys.modules.pop(_k, None)
                    else:
                        sys.modules[_k] = _v
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
