'''twin for cli.py:_apply_backslash_line_continuation.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cli.py"
    PY_FN = "_apply_backslash_line_continuation"
    C_FN = "cli_apply_backslash_cont_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("cli")
        return mod._apply_backslash_line_continuation(bytes.fromhex(fx["text_hex"]).decode("utf-8") if "text_hex" in fx else fx.get("text"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
