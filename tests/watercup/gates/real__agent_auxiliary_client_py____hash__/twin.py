"""twin for agent/auxiliary_client.py:__hash__."""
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
    PY_FN = "__hash__"
    C_FN = "auxc_discriminator_hash_eq_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        def cb1():
            pass
        def cb2():
            pass
        a = mod._CallableCacheDiscriminator(cb1)
        b = mod._CallableCacheDiscriminator(cb1 if fx.get("same") else cb2)
        return "1" if hash(a) == hash(b) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
