"""twin for gateway/relay/adapter.py:_relay_slack_extra."""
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
    PY_FN = "_relay_slack_extra"
    C_FN = "_relay_slack_extra"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        R = object.__new__(_Sub)
        R.config = types.SimpleNamespace(extra=fx.get("extra"))
        r = R._relay_slack_extra()
        return ",".join("%s=%s" % (k, v) for k, v in r.items()) or "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
