'''twin for hermes_cli/completion.py:_clean.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/completion.py"
    PY_FN = "_clean"
    C_FN = "comp_clean_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.completion")
        _t = bytes.fromhex(fx["text_hex"]).decode("utf-8") if "text_hex" in fx else (fx.get("text") or "")
        if "maxlen" in fx and fx.get("maxlen") is not None:
            return mod._clean(_t, fx.get("maxlen"))
        return mod._clean(_t)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
