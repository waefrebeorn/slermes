'''twin for hermes_cli/models.py:normalize_opencode_model_id.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "normalize_opencode_model_id"
    C_FN = "ms33_normalize_opencode_model_id_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.models")
        _orig = getattr(mod, "normalize_provider", None)
        if _orig is not None:
            mod.normalize_provider = lambda n: fx.get("canonical") or n
        try:
            return mod.normalize_opencode_model_id(fx.get("provider_id"), fx.get("model_id"))
        finally:
            if _orig is not None:
                mod.normalize_provider = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
