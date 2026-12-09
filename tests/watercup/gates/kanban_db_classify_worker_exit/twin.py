'''twin for hermes_cli/kanban_db_dispatch.py:_classify_worker_exit.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db_dispatch.py"
    PY_FN = "_classify_worker_exit"
    C_FN = "kd_classify_worker_exit_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.kanban_db_dispatch")
        orig = getattr(mod, "_recent_worker_exits", None)
        if orig is not None:
            mod._recent_worker_exits = {} if fx.get("raw") is None else {int(fx.get("pid") or 0): (fx.get("raw"), None)}
        try:
            kind, code = mod._classify_worker_exit(int(fx.get("pid") or 0))
            return "%s|%s" % (kind, "null" if code is None else code)
        finally:
            if orig is not None:
                mod._recent_worker_exits = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
