'''twin for hermes_cli/providers.py:nous_api_mode.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/providers.py"
    PY_FN = "nous_api_mode"
    C_FN = "pv_nous_api_mode_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.providers")
        orig = getattr(mod, "_nous_anthropic_wire", None)
        if orig is not None:
            mod._nous_anthropic_wire = lambda: (fx.get("wire") or "chat")
        try:
            return mod.nous_api_mode(fx.get("model") or "")
        finally:
            if orig is not None:
                mod._nous_anthropic_wire = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
