"""twin for agent/auxiliary_client.py:_runtime_cache_discriminator."""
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
    PY_FN = "_runtime_cache_discriminator"
    C_FN = '_runtime_cache_discriminator'

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        v = fx.get("value")
        if fx.get("callable"):
            v = lambda: "tok"
        r = self._fn(fx.get("field") or "", v)
        if isinstance(r, tuple) and len(r) == 2 and r[0] == "api-key-digest":
            return "digest"
        if type(r).__name__ == "_CallableCacheDiscriminator":
            return "callable"
        # the port renders the RAW value: a plain string is the string itself, not its JSON
        # encoding (json.dumps added the quotes and every non-digest fixture diffed by two chars)
        if r is None:
            return ""
        if isinstance(r, str):
            return r
        if r is True:
            return "True"
        if r is False:
            return "False"
        return json.dumps(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
