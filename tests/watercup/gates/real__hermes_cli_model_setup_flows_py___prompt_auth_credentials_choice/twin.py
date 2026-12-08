"""twin: _prompt_auth_credentials_choice."""
import json as _j
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_setup_flows_common.py"; PY_FN = "_prompt_auth_credentials_choice"
    C_FN = "msf_prompt_auth_credentials_choice"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        import hermes_cli.model_setup_flows_common as _FC
        _sv = (_FC._curses_choice, _FC._ask, _FC._print_numbered)
        _FC._curses_choice = lambda title, choices, default_idx=0: d.get("curses")
        _FC._ask = lambda prompt, **k: (k.get("on_cancel") if d.get("ask") is None else d.get("ask"))
        _FC._print_numbered = lambda *a, **k: None
        try:
            return self._fn("Anthropic credentials:")
        finally:
            _FC._curses_choice, _FC._ask, _FC._print_numbered = _sv
    def norm(self, c, result):
        c.valstr(str(result))
_t = _Twin(); trace = _t.trace; run = _t.run
