"""twin for gateway/run.py:_busy_profile_name_for_source."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run_config_loaders.py"
    PY_FN = "_busy_profile_name_for_source"
    C_FN = "gw_busy_profile_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        # the method lives on GatewayConfigLoadersMixin in gateway/run_config_loaders.py (the GatewayRunner
        # class is in gateway/run.py, which this module does not define -> AttributeError, blind gate)
        R = object.__new__(mod.GatewayConfigLoadersMixin)
        R.config = types.SimpleNamespace(multiplex_profiles=bool(fx.get("multiplex")))
        def _resolve(source):
            if fx.get("resolver_raises"):
                raise RuntimeError("boom")
            return fx.get("resolved")
        R._profile_name_for_source = _resolve
        source = types.SimpleNamespace(profile=fx.get("source_profile"))
        r = R._busy_profile_name_for_source(source)
        return "none" if r is None else r

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
