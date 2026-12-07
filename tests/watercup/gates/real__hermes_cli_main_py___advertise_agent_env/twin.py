"""twin for hermes_cli/main.py:_advertise_agent_env."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main.py"
    PY_FN = "_advertise_agent_env"
    C_FN = "_advertise_agent_env"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import os as _os
        saved = {k: _os.environ.get(k) for k in ("AI_AGENT", "HERMES_AGENT")}
        try:
            for k in saved:
                _os.environ.pop(k, None)
            if fx.get("preset_ai_agent"):
                _os.environ["AI_AGENT"] = fx.get("preset_ai_agent")
            self._fn()
            return "%s|%s" % (_os.environ.get("AI_AGENT", "-"), _os.environ.get("HERMES_AGENT", "-"))
        finally:
            for k in saved:
                _os.environ.pop(k, None)
            for k, v in saved.items():
                if v is not None:
                    _os.environ[k] = v

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
