'''twin for hermes_cli/image_provenance.py:_invalid.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/image_provenance.py"
    PY_FN = "_invalid"
    C_FN = "ip29_invalid_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        from pathlib import Path as _P
        mod = _sys.modules.get("hermes_cli.image_provenance")
        return _json.dumps(mod._invalid(_P(fx.get("path") or ""), fx.get("reason") or "").to_dict())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
