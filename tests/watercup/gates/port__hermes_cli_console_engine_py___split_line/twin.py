'''twin for hermes_cli/console_engine.py:_split_line.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/console_engine.py"
    PY_FN = "_split_line"
    C_FN = "ce25_split_line_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.console_engine")
        try:
            return ",".join(mod._split_line(bytes.fromhex(fx["line_hex"]).decode("utf-8") if "line_hex" in fx else (fx.get("line") or "")))
        except Exception as e:
            return "exc:%s:%s" % (type(e).__name__, e)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
