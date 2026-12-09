'''twin for hermes_cli/console_engine.py:_strip_console_status_footer.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/console_engine.py"
    PY_FN = "_strip_console_status_footer"
    C_FN = "ce25_strip_footer_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.console_engine")
        return mod._strip_console_status_footer(fx.get("text") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
