"""twin for gateway/relay/adapter.py:_format_hints."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/relay/adapter.py"
    PY_FN = "_format_hints"
    C_FN = "_format_hints"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        R = object.__new__(_Sub)
        desc = None
        if fx.get("descriptor") is not None:
            desc = types.SimpleNamespace(supports_block_formatting=bool(fx["descriptor"].get("supports_block_formatting")))
        R._relay_platform_extra = lambda platform: dict(fx.get("extra") or {})
        r = R._format_hints(desc, fx.get("platform"))
        if not r:
            return "none"
        return ",".join("%s=%s" % (k, v) for k, v in r.items())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
