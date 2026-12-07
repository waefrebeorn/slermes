"""twin for agent/auxiliary_client.py:__eq__."""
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
    PY_FN = "__eq__"
    C_FN = "auxc_discriminator_eq_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        def cb1():
            pass
        def cb2():
            pass
        disc = mod._CallableCacheDiscriminator(cb1)
        if not fx.get("is_disc"):
            return "1" if disc == object() else "0"
        other = mod._CallableCacheDiscriminator(cb1 if fx.get("same") else cb2)
        return "1" if disc == other else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
