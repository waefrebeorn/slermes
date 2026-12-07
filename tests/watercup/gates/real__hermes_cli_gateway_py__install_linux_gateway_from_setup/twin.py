"""twin for hermes_cli/gateway.py:install_linux_gateway_from_setup."""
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
    PY_FN = "install_linux_gateway_from_setup"
    C_FN = "install_linux_gateway_from_setup"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_scope = mod.prompt_linux_gateway_install_scope
        saved_install = mod.systemd_install
        saved_refuses = mod.refuses_container_user_scope_install
        calls = []
        try:
            mod.prompt_linux_gateway_install_scope = lambda: fx.get("scope")
            mod.systemd_install = lambda force=False, system=False, **kw: calls.append(system)
            mod.refuses_container_user_scope_install = lambda system=False: bool(fx.get("refuses"))
            r = self._fn()
            return "%s|%s" % (r[0] if r[0] else "none", r[1])
        finally:
            mod.prompt_linux_gateway_install_scope = saved_scope
            mod.systemd_install = saved_install
            mod.refuses_container_user_scope_install = saved_refuses

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
