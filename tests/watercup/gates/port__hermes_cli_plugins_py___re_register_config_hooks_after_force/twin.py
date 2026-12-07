"""twin for hermes_cli/plugins.py:_re_register_config_hooks_after_force."""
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
    PY_FN = "_re_register_config_hooks_after_force"
    C_FN = "_re_register_config_hooks_after_force"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_re_register_config_hooks_after_force" in vars(_v):
                owner_cls = _v
                break
        calls = []
        sh_stub = types.ModuleType("agent.shell_hooks")
        sh_stub.re_register_config_hooks = lambda: calls.append("shell-hook")
        wh_stub = types.ModuleType("agent.outbound_webhooks")
        wh_stub.re_register_config_hooks = lambda: calls.append("outbound-webhook")
        saved_sh = sys.modules.get("agent.shell_hooks")
        saved_wh = sys.modules.get("agent.outbound_webhooks")
        obj = object.__new__(owner_cls)
        try:
            sys.modules["agent.shell_hooks"] = sh_stub
            sys.modules["agent.outbound_webhooks"] = wh_stub
            obj._re_register_config_hooks_after_force()
            return ",".join(calls)
        finally:
            if saved_sh is None:
                sys.modules.pop("agent.shell_hooks", None)
            else:
                sys.modules["agent.shell_hooks"] = saved_sh
            if saved_wh is None:
                sys.modules.pop("agent.outbound_webhooks", None)
            else:
                sys.modules["agent.outbound_webhooks"] = saved_wh

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
