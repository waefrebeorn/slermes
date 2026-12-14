"""twin for agent/context_compressor.py:_is_synthetic_compression_user_turn."""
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
    PY_FN = "_is_synthetic_compression_user_turn"
    C_FN = "cc_is_synthetic_compression_user_turn"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        msg = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        return "true" if mod.ContextCompressor._is_synthetic_compression_user_turn(msg) else "false"


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
