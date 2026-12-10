'''twin for hermes_cli/partial_compress.py:parse_partial_compress_args.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/partial_compress.py"
    PY_FN = "parse_partial_compress_args"
    C_FN = "pc35_parse_args_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.partial_compress")
        _p, _k, _f = mod.parse_partial_compress_args(fx.get("raw_args"))
        return "%s|%s|%s" % (str(_p).lower(), _k, _f if _f is not None else "null")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
