"""twin for hermes_cli/main.py:_apply_user_config_bypass."""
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
    PY_FN = "_apply_user_config_bypass"
    C_FN = "_apply_user_config_bypass"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import os as _os
        saved = _os.environ.get("HERMES_IGNORE_USER_CONFIG")
        try:
            _os.environ.pop("HERMES_IGNORE_USER_CONFIG", None)
            args = types.SimpleNamespace(ignore_user_config=bool(fx.get("ignore_user_config")))
            self._fn(args)
            return _os.environ.get("HERMES_IGNORE_USER_CONFIG", "-")
        finally:
            _os.environ.pop("HERMES_IGNORE_USER_CONFIG", None)
            if saved is not None:
                _os.environ["HERMES_IGNORE_USER_CONFIG"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
