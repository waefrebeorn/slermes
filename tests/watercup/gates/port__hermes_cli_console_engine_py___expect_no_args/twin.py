'''twin for hermes_cli/console_engine.py:_expect_no_args.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/console_engine.py"
    PY_FN = "_expect_no_args"
    C_FN = "ce25_expect_no_args_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.console_engine")
        try:
            mod._expect_no_args(fx.get("args") or [], fx.get("usage") or "")
            return "ok"
        except Exception as e:
            return "exc:%s:%s" % (type(e).__name__, e)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
