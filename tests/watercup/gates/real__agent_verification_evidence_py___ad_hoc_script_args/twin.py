"""twin for agent/verification_evidence.py:_ad_hoc_script_args."""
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
    PY_MODULE = "agent/verification_evidence.py"
    PY_FN = "_ad_hoc_script_args"
    C_FN = "_ad_hoc_script_args"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        # Strengthened: "$SCRIPT" tokens materialize under the
        # real tempdir (both runners share TMPDIR env), so the
        # _is_temp_script_path arm is exercised for real.
        script = os.path.join(tempfile.gettempdir(), fx.get("script_name") or "hermes-verify-x.py")
        toks = [script if t == "$SCRIPT" else t for t in (fx.get("tokens") or [])]
        return str(self._fn(toks, fx.get("root") or "."))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
