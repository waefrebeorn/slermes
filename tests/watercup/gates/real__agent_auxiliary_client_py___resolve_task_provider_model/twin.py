"""twin for agent/auxiliary_client.py:_resolve_task_provider_model."""
import json
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_resolve_task_provider_model"
    C_FN = "auxc_resolve_task_provider_model_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import hermes_cli.runtime_provider_custom as _rpc
        saved_cfg = mod._get_auxiliary_task_config
        saved_scoped = mod._scoped_key_env
        saved_moa = mod._unwrap_moa_provider
        saved_expand = _rpc.expand_direct_api_alias
        saved_preserve = mod._preserve_provider_with_base_url
        try:
            mod._get_auxiliary_task_config = lambda task, _seen=frozenset(): (fx.get("task_cfg") or {})
            mod._scoped_key_env = lambda name: fx.get("scoped_key") or ""
            def _unwrap(prov, mdl):
                if fx.get("moa_provider"):
                    return fx["moa_provider"], fx.get("moa_model")
                return prov, mdl
            mod._unwrap_moa_provider = _unwrap
            def _expand(provider, existing_base):
                if not provider:
                    return provider, existing_base
                named = fx.get("prov_named") if provider == fx.get("provider") else fx.get("cfg_named")
                if (provider or "").strip().lower() != "openai" or named:
                    return provider, existing_base
                return "custom", (existing_base or "").strip() or fx.get("openai_base_env") or "https://api.openai.com/v1"
            _rpc.expand_direct_api_alias = _expand
            # _preserve_provider_with_base_url reads registries; seam via mod attr patch on the fn itself is not possible (same-module call): fixtures use builtin/named flags through real registries being empty -- providers in fixtures are chosen so real lookup agrees (openai builtin True, custom False)
            r = self._fn(fx.get("task"), fx.get("provider"), fx.get("model"), fx.get("base_url"), fx.get("api_key"))
            return "|".join(str(x or "") for x in r)
        finally:
            mod._get_auxiliary_task_config = saved_cfg
            mod._scoped_key_env = saved_scoped
            mod._unwrap_moa_provider = saved_moa
            _rpc.expand_direct_api_alias = saved_expand

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
