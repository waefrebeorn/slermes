'''twin for hermes_cli/env_loader.py:_format_offending_chars.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/env_loader.py"
    PY_FN = "_format_offending_chars"
    C_FN = "el_format_offending_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.env_loader")
        kw = {}
        if fx.get("limit") is not None:
            kw["limit"] = fx["limit"]
        return mod._format_offending_chars(fx.get("value") or "", **kw)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
