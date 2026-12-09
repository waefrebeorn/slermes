"""twin for agent/context_compressor.py:_template_visible_role."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_template_visible_role"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        msg = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        return str(mod._template_visible_role(msg))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
