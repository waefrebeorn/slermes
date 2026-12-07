"""twin for hermes_cli/main.py:main."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main.py"
    PY_FN = "main"
    C_FN = "main"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import sys as _sys
        calls = []
        saved = {k: getattr(mod, k, None) for k in ("_set_process_title", "_warn_if_unsupervised_pid1", "_print_version_info")}
        stdio_stub = types.ModuleType("hermes_cli.stdio")
        stdio_stub.configure_windows_stdio = lambda: calls.append("stdio")
        ssl_stub = types.ModuleType("agent.ssl_verify")
        ssl_stub.install_truststore = lambda: calls.append("truststore")
        saved_stdio_mod = sys.modules.get("hermes_cli.stdio")
        saved_ssl_mod = sys.modules.get("agent.ssl_verify")
        saved_argv = _sys.argv
        try:
            sys.modules["hermes_cli.stdio"] = stdio_stub
            sys.modules["agent.ssl_verify"] = ssl_stub
            _sys.argv = ["hermes"] + list(fx.get("argv") or [])
            if saved.get("_set_process_title") is not None:
                mod._set_process_title = lambda: calls.append("title")
            if saved.get("_warn_if_unsupervised_pid1") is not None:
                mod._warn_if_unsupervised_pid1 = lambda: calls.append("warn")
            if saved.get("_print_version_info") is not None:
                mod._print_version_info = lambda check_updates=True: calls.append("version")
            try:
                self._fn()
                return "returned"
            except SystemExit as e:
                order = [c for c in ("title", "warn", "stdio", "truststore", "version") if c in calls]
                return "exit:%s|%s" % (e.code, ",".join(order))
        finally:
            if saved_stdio_mod is None:
                sys.modules.pop("hermes_cli.stdio", None)
            else:
                sys.modules["hermes_cli.stdio"] = saved_stdio_mod
            if saved_ssl_mod is None:
                sys.modules.pop("agent.ssl_verify", None)
            else:
                sys.modules["agent.ssl_verify"] = saved_ssl_mod
            _sys.argv = saved_argv
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
