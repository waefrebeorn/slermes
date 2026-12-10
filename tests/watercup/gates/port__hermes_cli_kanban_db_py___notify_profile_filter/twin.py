'''twin for hermes_cli/kanban_db_notify.py:_notify_profile_filter.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db_notify.py"
    PY_FN = "_notify_profile_filter"
    C_FN = "kb30n_notify_profile_filter_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.kanban_db_notify")
        _clause, _params = mod._notify_profile_filter(fx.get("profiles"), include_unowned=bool(fx.get("include_unowned")))
        return _clause + "|" + ",".join(_params)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
