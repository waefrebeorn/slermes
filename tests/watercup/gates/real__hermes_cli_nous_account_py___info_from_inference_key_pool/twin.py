"""twin for hermes_cli/nous_account.py:_info_from_inference_key_pool."""
import base64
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
    PY_MODULE = "hermes_cli/nous_account.py"
    PY_FN = "_info_from_inference_key_pool"
    C_FN = "_info_from_inference_key_pool"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        entry = types.SimpleNamespace(runtime_api_key="k", label="lab", portal_base_url=None, inference_base_url="https://i.example")
        self._mod._select_nous_pool_entry = lambda: entry
        r = self._fn("https://p.example")
        return "None" if r is None else "%s:%s:%s:%s" % (r.source, r.credential_source, r.inference_base_url, r.error)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
