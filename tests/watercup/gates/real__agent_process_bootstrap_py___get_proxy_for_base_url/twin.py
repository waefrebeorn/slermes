"""twin for agent/process_bootstrap.py:_get_proxy_for_base_url."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/process_bootstrap.py"
    PY_FN = "_get_proxy_for_base_url"
    C_FN = "_get_proxy_for_base_url"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        for _k in ("HTTPS_PROXY", "HTTP_PROXY", "ALL_PROXY", "https_proxy", "http_proxy", "all_proxy"):
            os.environ.pop(_k, None)
        return "None" if self._fn(fx.get("base_url") if "base_url" in fx else None) is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
