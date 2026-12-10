'''twin for hermes_cli/models.py:resolve_fast_mode_overrides.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "resolve_fast_mode_overrides"
    C_FN = "ms34_resolve_fast_mode_overrides_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.models")
        _o1 = getattr(mod, "normalize_provider", None)
        _o2 = getattr(mod, "bedrock_fast_mode_overrides", None)
        _o3 = getattr(mod, "model_supports_fast_mode", None)
        _o4 = getattr(mod, "_fast_mode_route_supported", None)
        _o5 = getattr(mod, "model_supports_ultrafast", None)
        _o6 = getattr(mod, "_is_anthropic_fast_model", None)
        if _o1 is not None: mod.normalize_provider = lambda p = None: fx.get("norm_provider") or ""
        if _o2 is not None: mod.bedrock_fast_mode_overrides = lambda *a, **k: fx.get("bedrock_result")
        if _o3 is not None: mod.model_supports_fast_mode = lambda m: bool(fx.get("supports_fast"))
        if _o4 is not None: mod._fast_mode_route_supported = lambda *a, **k: bool(fx.get("route_supported"))
        if _o5 is not None: mod.model_supports_ultrafast = lambda m: bool(fx.get("supports_ultrafast"))
        if _o6 is not None: mod._is_anthropic_fast_model = lambda m: bool(fx.get("is_anthropic_fast"))
        try:
            r = mod.resolve_fast_mode_overrides(fx.get("model_id"), provider=fx.get("provider"), base_url=fx.get("base_url"), tier=fx.get("tier"))
            return "null" if r is None else _json.dumps(r)
        finally:
            if _o1 is not None: mod.normalize_provider = _o1
            if _o2 is not None: mod.bedrock_fast_mode_overrides = _o2
            if _o3 is not None: mod.model_supports_fast_mode = _o3
            if _o4 is not None: mod._fast_mode_route_supported = _o4
            if _o5 is not None: mod.model_supports_ultrafast = _o5
            if _o6 is not None: mod._is_anthropic_fast_model = _o6

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
