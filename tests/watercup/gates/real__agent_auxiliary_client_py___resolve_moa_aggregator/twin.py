"""twin for agent/auxiliary_client.py:_resolve_moa_aggregator."""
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
    PY_FN = "_resolve_moa_aggregator"
    C_FN = "*auxc_resolve_moa_aggregator_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import hermes_cli.config as _cfg
        saved = _cfg.load_config
        saved_home = os.environ.get("HERMES_HOME")
        tmp_home = tempfile.mkdtemp(prefix="wc_moa_")
        Path(tmp_home, "config.yaml").write_text(json.dumps({"moa": fx.get("cfg") or {}}), encoding="utf-8")
        try:
            os.environ["HERMES_HOME"] = tmp_home
            _cfg.load_config = lambda: {"moa": fx.get("cfg") or {}}
            r = self._fn(fx.get("preset"))
            return "none" if r[0] is None else r[0] + "|" + r[1]
        finally:
            _cfg.load_config = saved
            if saved_home is None:
                os.environ.pop("HERMES_HOME", None)
            else:
                os.environ["HERMES_HOME"] = saved_home

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
