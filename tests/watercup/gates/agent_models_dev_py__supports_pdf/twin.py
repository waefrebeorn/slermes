"""twin for agent/models_dev.py:ModelInfo.supports_pdf."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/models_dev.py"
    PY_FN = "ModelInfo.supports_pdf"
    C_FN = "models_dev_supports_pdf"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.models_dev")
        e = fx.get("entry") or {}
        o = mod.ModelInfo.__new__(mod.ModelInfo)
        mods = ((e.get("modalities") or {}).get("input")) or []
        object.__setattr__(o, "input_modalities", tuple(mods))
        return "true" if o.supports_pdf() else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
