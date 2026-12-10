'''twin for hermes_cli/kanban_db_dispatch.py:derive_default_max_in_progress.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db_dispatch.py"
    PY_FN = "derive_default_max_in_progress"
    C_FN = "kbd30_derive_max_in_progress_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.kanban_db_dispatch")
        r = mod.derive_default_max_in_progress(fx.get("sample"))
        return "null" if r is None else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
