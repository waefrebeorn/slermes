'''twin for hermes_cli/console_engine.py:_clean_summary.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/console_engine.py"
    PY_FN = "_clean_summary"
    C_FN = "ce25_clean_summary_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import argparse as _ap
        mod = _sys.modules.get("hermes_cli.console_engine")
        _t = _ap.SUPPRESS if fx.get("suppress") else fx.get("text")
        return mod._clean_summary(_t)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
