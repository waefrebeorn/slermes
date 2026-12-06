"""twin for agent/auxiliary_client.py:_provider_requires_stream."""
import json
import os
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_provider_requires_stream"
    C_FN = "auxc_provider_requires_stream_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import hermes_cli.config as _cfg
        saved_cfg = _cfg.load_config
        saved_managed = getattr(mod, "_is_managed_local_endpoint", None)
        try:
            _cfg.load_config = lambda: {"auxiliary": {"stream_only_base_urls": fx.get("markers") or []}}
            if saved_managed is not None:
                mod._is_managed_local_endpoint = lambda url: False
            return "1" if self._fn(fx.get("p") or "", fx.get("u")) else "0"
        finally:
            _cfg.load_config = saved_cfg
            if saved_managed is not None:
                mod._is_managed_local_endpoint = saved_managed

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
