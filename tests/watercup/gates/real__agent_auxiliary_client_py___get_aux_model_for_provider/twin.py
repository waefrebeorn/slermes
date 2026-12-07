"""twin for agent/auxiliary_client.py:_get_aux_model_for_provider."""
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
    PY_FN = "_get_aux_model_for_provider"
    C_FN = "*auxc_get_aux_model_for_provider_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import providers as _providers
        saved_prof = _providers.get_provider_profile
        saved_fast = mod._fast_model_from_catalog
        class _Prof:
            default_aux_model = fx.get("default") or ""
            def resolve_aux_model(self):
                return fx.get("resolve") or ""
        try:
            _providers.get_provider_profile = lambda pid: _Prof()
            import hermes_cli.models_pricing as _mp
            _saved_allowed = _mp.nous_policy_allowed_ids
            _saved_restrict = _mp.restrict_to_nous_policy
            _mp.nous_policy_allowed_ids = lambda: set() if not fx.get("blocked") else {"other-model"}
            _mp.restrict_to_nous_policy = lambda ids, allowed: [i for i in ids if i in allowed]
            mod._fast_model_from_catalog = lambda pid: fx.get("fast") or ""
            return self._fn(fx.get("p") or "", prefer_fast=bool(fx.get("prefer_fast")))
        finally:
            _providers.get_provider_profile = saved_prof
            _mp.nous_policy_allowed_ids = _saved_allowed
            _mp.restrict_to_nous_policy = _saved_restrict
            mod._fast_model_from_catalog = saved_fast

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
