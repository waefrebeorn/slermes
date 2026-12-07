"""twin for agent/auxiliary_client.py:_validate_proxy_env_urls."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_validate_proxy_env_urls"
    C_FN = "*auxc_validate_proxy_env_urls_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        keys = ("HTTPS_PROXY", "HTTP_PROXY", "ALL_PROXY", "https_proxy", "http_proxy", "all_proxy", "NO_PROXY", "no_proxy")
        saved = {k: os.environ.get(k) for k in keys}
        try:
            for k in keys:
                os.environ.pop(k, None)
            for k, v in (fx.get("env") or {}).items():
                os.environ[k] = v
            try:
                self._fn()
                return "ok"
            except RuntimeError as exc:
                import re as _re
                m = _re.search(r"variable ([A-Z_]+)=", str(exc))
                return "raise:" + (m.group(1) if m else "?")
        finally:
            for k, v in saved.items():
                if v is None:
                    os.environ.pop(k, None)
                else:
                    os.environ[k] = v

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
