"""twin for hermes_cli/gateway.py:_spawn_detached_gateway."""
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
    PY_FN = "_spawn_detached_gateway"
    C_FN = "_spawn_detached_gateway"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import subprocess as _sp
        import tempfile
        compat_stub = types.ModuleType("hermes_cli._subprocess_compat")
        compat_stub.windows_detach_popen_kwargs = lambda: {}
        local_stub = types.ModuleType("tools.environments.local")
        local_stub.gateway_child_env = lambda home: dict(fx.get("child_env") or {})
        saved_c = sys.modules.get("hermes_cli._subprocess_compat")
        saved_l = sys.modules.get("tools.environments.local")
        saved_home = mod.get_hermes_home
        saved_popen = _sp.Popen
        td = Path(tempfile.mkdtemp())
        seen = {}
        try:
            sys.modules["hermes_cli._subprocess_compat"] = compat_stub
            sys.modules["tools.environments.local"] = local_stub
            mod.get_hermes_home = lambda: td
            def _fake_popen(argv, stdin=None, stdout=None, stderr=None, env=None, **kw):
                seen.update(env=dict(env or {}))
                if fx.get("raise_os"):
                    raise OSError("boom")
                return types.SimpleNamespace(pid=4242)
            _sp.Popen = _fake_popen
            r = self._fn()
            return "%s|%s" % ("True" if r else "False", ",".join(sorted((seen.get("env") or {}).keys())))
        finally:
            if saved_c is None:
                sys.modules.pop("hermes_cli._subprocess_compat", None)
            else:
                sys.modules["hermes_cli._subprocess_compat"] = saved_c
            if saved_l is None:
                sys.modules.pop("tools.environments.local", None)
            else:
                sys.modules["tools.environments.local"] = saved_l
            mod.get_hermes_home = saved_home
            _sp.Popen = saved_popen

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
