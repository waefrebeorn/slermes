"""generated twin (gen2 seam) for hermes_cli/auth.py:is_provider_explicitly_configured"""
import json as _j
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth.py"
    PY_FN = "is_provider_explicitly_configured"
    C_FN = "auth51_is_provider_explicitly_configured_json"
    def call(self, inp, inputs, idx=0):
        fx = _j.loads(inp)
        if not isinstance(fx, dict): return "null"
        mod = self._mod
        orig = mod._EXPLICIT_CONFIG_CHECKS
        built = []
        for c in fx.get("checks") or []:
            def _mk(c=c):
                def _f(pid):
                    if c.get("raises"):
                        raise RuntimeError("boom")
                    return bool(c.get("result"))
                return _f
            built.append((_mk(), bool(c.get("best_effort"))))
        mod._EXPLICIT_CONFIG_CHECKS = built
        try:
            r = mod.is_provider_explicitly_configured(fx.get("provider_id"))
        finally:
            mod._EXPLICIT_CONFIG_CHECKS = orig
        if isinstance(r, bool): return "True" if r else "False"
        if r is None: return "null"
        return str(r)
    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))
_t = _Twin()
trace = _t.trace
run = _t.run