'''twin for hermes_cli/linux_desktop_entry.py:_quote_exec_arg.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/linux_desktop_entry.py"
    PY_FN = "_quote_exec_arg"
    C_FN = "lde32_quote_exec_arg_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(bytes.fromhex(_json.loads(inp)["fx_hex"]).decode("utf-8")) if "fx_hex" in inp else _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.linux_desktop_entry")
        return mod._quote_exec_arg(fx.get("arg") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
