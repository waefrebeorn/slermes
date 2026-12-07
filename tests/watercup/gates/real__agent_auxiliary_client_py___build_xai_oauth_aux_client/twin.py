"""twin for agent/auxiliary_client.py:_build_xai_oauth_aux_client."""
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
    PY_FN = "_build_xai_oauth_aux_client"
    C_FN = "_build_xai_oauth_aux_client"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        client, model = self._fn(fx.get("model") or "")
        return "%s|%s" % (client, model)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
