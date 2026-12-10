'''twin for hermes_cli/projects_db.py:_unique_slug.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/projects_db.py"
    PY_FN = "_unique_slug"
    C_FN = "pdb36_unique_slug_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import types as _types
        mod = _sys.modules.get("hermes_cli.projects_db")
        _taken = set(fx.get("taken") or [])
        class _Conn:
            def execute(self, sql, params):
                return _types.SimpleNamespace(fetchone=lambda: (1,) if params[0] in _taken else None)
        return mod._unique_slug(_Conn(), fx.get("candidate") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
