'''twin for hermes_cli/status.py:_format_iso_timestamp.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/status.py"
    PY_FN = "_format_iso_timestamp"
    C_FN = "sa37_format_iso_timestamp_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.status_auth as _sa
        return _sa._format_iso_timestamp(fx.get("value"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
