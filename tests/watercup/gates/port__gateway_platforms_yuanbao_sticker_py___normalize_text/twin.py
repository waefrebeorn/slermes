'''twin for agent/vault_login_classifier.py:_normalize_text.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/vault_login_classifier.py"
    PY_FN = "_normalize_text"
    C_FN = "vlc_normalize_text_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.vault_login_classifier")
        return mod._normalize_text(fx.get("value") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
