'''twin for hermes_cli/models.py:opencode_provider_family.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "opencode_provider_family"
    C_FN = "ms33_opencode_provider_family_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.models")
        _orig = getattr(mod, "normalize_provider", None)
        if _orig is not None:
            mod.normalize_provider = lambda n: fx.get("canonical") or n
        try:
            r = mod.opencode_provider_family(fx.get("provider_id"))
            return "null" if r is None else r
        finally:
            if _orig is not None:
                mod.normalize_provider = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
