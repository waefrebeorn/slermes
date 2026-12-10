'''twin for hermes_cli/moa_config.py:exact_moa_preset_name.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/moa_config.py"
    PY_FN = "exact_moa_preset_name"
    C_FN = "mc33_exact_preset_name_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.moa_config")
        _orig = getattr(mod, "normalize_moa_config", None)
        if _orig is not None:
            mod.normalize_moa_config = lambda cfg: {"presets": fx.get("presets") or {}}
        try:
            r = mod.exact_moa_preset_name(fx.get("config"), fx.get("text") or "")
            return "null" if r is None else r
        finally:
            if _orig is not None:
                mod.normalize_moa_config = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
