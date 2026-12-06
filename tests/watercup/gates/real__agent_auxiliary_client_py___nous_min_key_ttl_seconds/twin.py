"""twin for agent/auxiliary_client.py:_nous_min_key_ttl_seconds."""
import json
import sys
import tempfile
import time as _time_mod
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_nous_min_key_ttl_seconds"
    C_FN = "auxc_nous_min_key_ttl_seconds"

    def call(self, inp, inputs, idx=0):
        import os as _os
        saved = _os.environ.get("HERMES_NOUS_MIN_KEY_TTL_SECONDS")
        try:
            if inp:
                _os.environ["HERMES_NOUS_MIN_KEY_TTL_SECONDS"] = inp
            else:
                _os.environ.pop("HERMES_NOUS_MIN_KEY_TTL_SECONDS", None)
            return str(self._fn())
        finally:
            if saved is None:
                _os.environ.pop("HERMES_NOUS_MIN_KEY_TTL_SECONDS", None)
            else:
                _os.environ["HERMES_NOUS_MIN_KEY_TTL_SECONDS"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
