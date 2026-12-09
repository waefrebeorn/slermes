"""twin for hermes_cli/sizefmt.py:format_bytes."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/sizefmt.py"
    PY_FN = "format_bytes"
    C_FN = "szf_format_bytes"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.sizefmt")
        return mod.format_bytes(fx.get("n"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
