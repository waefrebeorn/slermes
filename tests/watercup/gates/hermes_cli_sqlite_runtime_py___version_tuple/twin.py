'''twin for hermes_cli/sqlite_runtime.py:_version_tuple.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/sqlite_runtime.py"
    PY_FN = "_version_tuple"
    C_FN = "sqr_version_tuple_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.sqlite_runtime")
        try:
            return ".".join(str(x) for x in mod._version_tuple(fx.get("parts") or []))
        except Exception as e:
            return "exc:%s:%s" % (type(e).__name__, e)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
