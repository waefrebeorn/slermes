"""twin for hermes_cli/models.py:_deepinfra_catalog_url."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "_deepinfra_catalog_url"
    C_FN = "_deepinfra_catalog_url"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved_env = {k: os.environ.get(k) for k in ("DEEPINFRA_BASE_URL", "DEEPINFRA_API_KEY")}
        try:
            os.environ.pop("DEEPINFRA_BASE_URL", None)
            os.environ.pop("DEEPINFRA_API_KEY", None)
            r = self._fn()
            return "|".join(str(x) for x in r) if isinstance(r, tuple) else str(r)
        finally:
            for _k, _v in saved_env.items():
                if _v is None:
                    os.environ.pop(_k, None)
                else:
                    os.environ[_k] = _v

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
