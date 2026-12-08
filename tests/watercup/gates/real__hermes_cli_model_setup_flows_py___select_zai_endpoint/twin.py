"""twin: _select_zai_endpoint."""
import json as _j
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_setup_flows.py"; PY_FN = "_select_zai_endpoint"
    C_FN = "w16_modelsetup_5e0304_select_zai_endpoint"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        import hermes_cli.main_provider_setup as _MPS
        import hermes_cli.model_setup_flows as _F
        _sv = (_MPS._prompt_provider_choice, _F._ask)
        _MPS._prompt_provider_choice = lambda choices, default=None, title="": d.get("choice")
        _F._ask = lambda prompt, **k: d.get("override") or ""
        try:
            return self._fn(d.get("current_base", ""))
        finally:
            _MPS._prompt_provider_choice, _F._ask = _sv
    def norm(self, c, result):
        c.valstr(_j.dumps(result, ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run
