"""twin for cron/scheduler_provider.py:resolve_cron_scheduler."""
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
    PY_MODULE = "cron/scheduler_provider.py"
    PY_FN = "resolve_cron_scheduler"
    C_FN = "resolve_cron_scheduler"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved_cfg = sys.modules.get("hermes_cli.config")
            saved_plugins = sys.modules.get("plugins.cron_providers")
            fake_cfg = types.ModuleType("hermes_cli.config")
            def _cfg_get(cfg, *keys, default=None):
                cur = cfg
                for k in keys:
                    if not isinstance(cur, dict):
                        return default
                    cur = cur.get(k, default)
                return cur
            fake_cfg.cfg_get = _cfg_get
            state = {"provider": "builtin"}
            fake_cfg.load_config = lambda: {"cron": {"provider": state["provider"]}}
            try:
                sys.modules["hermes_cli.config"] = fake_cfg
                a = type(mod.resolve_cron_scheduler()).__name__
                state["provider"] = "missing-prov"
                plug = types.ModuleType("plugins.cron_providers")
                plug.load_cron_scheduler = lambda name: None
                sys.modules["plugins.cron_providers"] = plug
                b = type(mod.resolve_cron_scheduler()).__name__
                def _boom():
                    raise RuntimeError("cfg down")
                fake_cfg.load_config = _boom
                c = type(mod.resolve_cron_scheduler()).__name__
                return "%s|%s|%s" % (a, b, c)
            finally:
                for _k, _v in (("hermes_cli.config", saved_cfg), ("plugins.cron_providers", saved_plugins)):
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
