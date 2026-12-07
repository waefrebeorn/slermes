"""twin for hermes_cli/main.py:_guard_noninteractive_user_config."""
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
    PY_FN = "_guard_noninteractive_user_config"
    C_FN = "_guard_noninteractive_user_config"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        cfg_stub = types.ModuleType("hermes_cli.config")
        class _Invalid(Exception):
            pass
        cfg_stub.InvalidUserConfigError = _Invalid
        def _require(ignore_user_config=False):
            if not fx.get("config_ok"):
                raise _Invalid("bad config")
        cfg_stub.require_parseable_user_config = _require
        saved_c = sys.modules.get("hermes_cli.config")
        try:
            sys.modules["hermes_cli.config"] = cfg_stub
            args = types.SimpleNamespace(_noninteractive_config_validated=bool(fx.get("validated")), oneshot=fx.get("oneshot"), query=fx.get("query"), ignore_user_config=bool(fx.get("ignore_user_config")), safe_mode=False)
            try:
                self._fn(args)
                if fx.get("validated"):
                    return "ok|validated"
                if not fx.get("is_noninteractive"):
                    return "ok|interactive"
                return "ok|checked"
            except SystemExit as e:
                return "exit:%s" % e.code
        finally:
            if saved_c is None:
                sys.modules.pop("hermes_cli.config", None)
            else:
                sys.modules["hermes_cli.config"] = saved_c

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
