"""twin for hermes_cli/gateway.py:_get_restart_exit_wait_budget."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway.py"
    PY_FN = "_get_restart_exit_wait_budget"
    C_FN = "_get_restart_exit_wait_budget"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = (mod._get_restart_drain_timeout, mod._get_cron_drain_timeout, mod._agent_timeout_setting, mod.resolve_restart_exit_wait_budget)
        seen = {}
        try:
            mod._get_restart_drain_timeout = lambda: fx.get("drain")
            mod._get_cron_drain_timeout = lambda: fx.get("cron")
            def _fake_setting(env_key, cfg_key, parser):
                seen.update(env_key=env_key, cfg_key=cfg_key, parser=getattr(parser, "__name__", "?"))
                return fx.get("after_turn")
            mod._agent_timeout_setting = _fake_setting
            mod.resolve_restart_exit_wait_budget = lambda a, b, c: fx.get("combined")
            r = self._fn()
            return "%s|%s|%s|%s" % (seen.get("env_key"), seen.get("cfg_key"), fx.get("combined"), "")
        finally:
            mod._get_restart_drain_timeout, mod._get_cron_drain_timeout, mod._agent_timeout_setting, mod.resolve_restart_exit_wait_budget = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
