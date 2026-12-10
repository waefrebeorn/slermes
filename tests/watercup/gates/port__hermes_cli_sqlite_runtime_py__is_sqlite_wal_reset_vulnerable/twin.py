'''twin for hermes_cli/sqlite_runtime.py:is_sqlite_wal_reset_vulnerable.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/sqlite_runtime.py"
    PY_FN = "is_sqlite_wal_reset_vulnerable"
    C_FN = "sr37_is_wal_reset_vulnerable_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.sqlite_runtime")
        return "true" if mod.is_sqlite_wal_reset_vulnerable(tuple(fx.get("parts") or [])) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
