"""twin for agent/auxiliary_client.py:_build_call_kwargs."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase
import agent.anthropic_adapter as _aa


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_build_call_kwargs"
    C_FN = "auxc_build_call_kwargs_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_base = mod._current_custom_base_url
        saved_custom = mod._with_custom_endpoint_extra_body
        saved_forwards = mod._forwards_max_tokens
        saved_forbids = _aa._forbids_sampling_params
        saved_maxtok = mod.auxiliary_max_tokens_param
        saved_affinity = None
        try:
            import agent.opencode_affinity as _oa
            saved_affinity = _oa.merge_session_affinity_headers
        except Exception:
            _oa = None
        try:
            mod._current_custom_base_url = lambda: fx.get("custom_base") or ""
            mod._with_custom_endpoint_extra_body = lambda eb, prov, mdl, base: (
                {**(fx.get("custom_inherited") or {}), **(eb or {})} if fx.get("custom_inherited") else eb)
            mod._forwards_max_tokens = lambda *a, **kw: bool(fx.get("forwards"))
            _aa._forbids_sampling_params = lambda mdl: bool(fx.get("forbids"))
            _mv = fx.get("value", 0)
            mod.auxiliary_max_tokens_param = lambda value, model=None: {fx.get("max_key") or "max_tokens": value}
            if _oa is not None:
                _oa.merge_session_affinity_headers = lambda kwargs, prov, base, sess: kwargs
            r = self._fn(fx.get("provider") or "openai", fx.get("model") or "", fx.get("messages") or [], temperature=fx.get("temperature"), max_tokens=fx.get("max_tokens"), tools=fx.get("tools"), timeout=fx.get("timeout") or 30.0, extra_body=fx.get("extra_body"), reasoning_config=fx.get("reasoning_config"), base_url=fx.get("base_url"), task=fx.get("task"), no_progress_timeout=fx.get("no_progress_timeout"))
            return json.dumps(r)
        finally:
            mod._current_custom_base_url = saved_base
            mod._with_custom_endpoint_extra_body = saved_custom
            mod._forwards_max_tokens = saved_forwards
            _aa._forbids_sampling_params = saved_forbids
            mod.auxiliary_max_tokens_param = saved_maxtok
            if _oa is not None:
                _oa.merge_session_affinity_headers = saved_affinity

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
