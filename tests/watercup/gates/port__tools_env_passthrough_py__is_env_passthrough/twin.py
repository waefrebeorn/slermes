'''twin for tools/env_passthrough.py:is_env_passthrough.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/env_passthrough.py"
    PY_FN = "is_env_passthrough"
    C_FN = "ep42_is_env_passthrough_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("tools.env_passthrough")
        _o1 = getattr(mod, "_get_allowed", None)
        _o2 = getattr(mod, "_load_config_passthrough", None)
        _o3 = getattr(mod, "_is_hermes_provider_credential", None)
        if _o1 is not None: mod._get_allowed = lambda: set(fx.get("allowed") or [])
        if _o2 is not None: mod._load_config_passthrough = lambda: set(fx.get("config_list") or [])
        if _o3 is not None: mod._is_hermes_provider_credential = lambda n: bool(fx.get("is_cred"))
        try:
            return "true" if mod.is_env_passthrough(fx.get("var_name") or "") else "false"
        finally:
            if _o1 is not None: mod._get_allowed = _o1
            if _o2 is not None: mod._load_config_passthrough = _o2
            if _o3 is not None: mod._is_hermes_provider_credential = _o3

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
