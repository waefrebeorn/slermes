'''twin for hermes_cli/fallback_config.py:resolve_entry_api_key.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/fallback_config.py"
    PY_FN = "resolve_entry_api_key"
    C_FN = "fc_resolve_entry_api_key_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.fallback_config")
        import importlib as _il
        smod = _il.import_module("agent.secret_scope")
        orig = getattr(smod, "get_secret", None)
        secrets = fx.get("secrets") or {}
        if orig is not None:
            smod.get_secret = lambda name: secrets.get(name)
        try:
            r = mod.resolve_entry_api_key(fx.get("entry"))
            return "null" if r is None else r
        finally:
            if orig is not None:
                smod.get_secret = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
