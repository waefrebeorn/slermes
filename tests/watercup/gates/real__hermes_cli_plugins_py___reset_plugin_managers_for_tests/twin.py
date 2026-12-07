"""twin for hermes_cli/plugins.py:_reset_plugin_managers_for_tests."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins.py"
    PY_FN = "_reset_plugin_managers_for_tests"
    C_FN = "_reset_plugin_managers_for_tests"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        class _FakeMgr:
            def unload(self):
                calls.append("unload")
        fake_mgr = _FakeMgr()
        saved_home = getattr(mod, "_plugin_managers_by_home", None)
        saved_global = getattr(mod, "_plugin_manager", None)
        saved_clear = getattr(mod, "_clear_plugin_submodules", None)
        reg_stub = types.ModuleType("hermes_cli.dashboard_auth.registry")
        reg_stub.clear_providers = lambda: calls.append("clear")
        saved_reg = sys.modules.get("hermes_cli.dashboard_auth.registry")
        try:
            sys.modules["hermes_cli.dashboard_auth.registry"] = reg_stub
            if saved_home is not None:
                mod._plugin_managers_by_home.clear()
                mod._plugin_managers_by_home["h1"] = fake_mgr
            if saved_clear is not None:
                mod._clear_plugin_submodules = lambda m: calls.append("clearmods")
            self._fn()
            return "%d|%d" % (len(calls), len(mod._plugin_managers_by_home) if saved_home is not None else -1)
        finally:
            if saved_reg is None:
                sys.modules.pop("hermes_cli.dashboard_auth.registry", None)
            else:
                sys.modules["hermes_cli.dashboard_auth.registry"] = saved_reg
            if saved_clear is not None:
                mod._clear_plugin_submodules = saved_clear
            if saved_home is not None:
                mod._plugin_managers_by_home.clear()
            if saved_global is not None or hasattr(mod, "_plugin_manager"):
                mod._plugin_manager = saved_global

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
