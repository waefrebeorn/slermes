'''twin for hermes_cli/partial_compress.py:extract_compress_flags.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/partial_compress.py"
    PY_FN = "extract_compress_flags"
    C_FN = "pc_extract_compress_flags_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.partial_compress")
        r = mod.extract_compress_flags(fx.get("raw_args"))
        return "%s|%d|%d" % (r[0], 1 if r[1] else 0, 1 if r[2] else 0)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
