'''twin for hermes_cli/default_soul.py:is_legacy_template_soul.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/default_soul.py"
    PY_FN = "is_legacy_template_soul"
    C_FN = "hermes_cli_default_soul_is_legacy"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.default_soul")
        return "true" if mod.is_legacy_template_soul(bytes.fromhex(fx.get("text_hex") or "").decode("utf-8")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
