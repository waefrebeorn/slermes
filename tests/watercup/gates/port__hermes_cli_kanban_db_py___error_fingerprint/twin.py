'''twin for hermes_cli/kanban_db_dispatch.py:_error_fingerprint.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db_dispatch.py"
    PY_FN = "_error_fingerprint"
    C_FN = "kbd29_error_fingerprint_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.kanban_db_dispatch")
        return mod._error_fingerprint(fx.get("error_text") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
