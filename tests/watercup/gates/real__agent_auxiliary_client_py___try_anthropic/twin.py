"""twin for agent/auxiliary_client.py:_try_anthropic."""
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
    PY_FN = "_try_anthropic"
    C_FN = "_try_anthropic"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        ad_stub = types.ModuleType("agent.anthropic_adapter")
        ad_stub.build_anthropic_client = lambda token, base_url: ("client", token)
        cr_stub = types.ModuleType("agent.anthropic_credentials")
        cr_stub.resolve_anthropic_token = lambda model=None, **kw: ""
        saved_ad = sys.modules.get("agent.anthropic_adapter")
        saved_cr = sys.modules.get("agent.anthropic_credentials")
        saved_sel = getattr(mod, "_select_pool_entry", None)
        saved_model = getattr(mod, "_get_aux_model_for_provider", None)
        try:
            sys.modules["agent.anthropic_adapter"] = ad_stub
            sys.modules["agent.anthropic_credentials"] = cr_stub
            if saved_sel is not None:
                mod._select_pool_entry = lambda provider, model=None, **kw: (False, None)
            if saved_model is not None:
                mod._get_aux_model_for_provider = lambda provider: "m1"
            client, model = self._fn()
            return "%s|%s" % (client, model)
        finally:
            if saved_ad is None:
                sys.modules.pop("agent.anthropic_adapter", None)
            else:
                sys.modules["agent.anthropic_adapter"] = saved_ad
            if saved_cr is None:
                sys.modules.pop("agent.anthropic_credentials", None)
            else:
                sys.modules["agent.anthropic_credentials"] = saved_cr
            if saved_sel is not None:
                mod._select_pool_entry = saved_sel
            if saved_model is not None:
                mod._get_aux_model_for_provider = saved_model

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
