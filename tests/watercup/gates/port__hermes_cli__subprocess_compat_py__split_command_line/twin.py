'''twin for hermes_cli/_subprocess_compat.py:split_command_line.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/_subprocess_compat.py"
    PY_FN = "split_command_line"
    C_FN = "spc_split_command_line_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli._subprocess_compat")
        try:
            return ",".join(mod.split_command_line(bytes.fromhex(fx["line_hex"]).decode("utf-8") if "line_hex" in fx else (fx.get("line") or "")))
        except Exception as e:
            return "exc:%s:%s" % (type(e).__name__, e)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
