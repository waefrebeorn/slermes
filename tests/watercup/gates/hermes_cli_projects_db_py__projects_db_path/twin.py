'''twin for hermes_cli/projects_db.py:projects_db_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/projects_db.py"
    PY_FN = "projects_db_path"
    C_FN = "pdb_projects_db_path_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.projects_db")
        from pathlib import Path as _P
        orig = getattr(mod, "get_hermes_home", None)
        if orig is not None:
            mod.get_hermes_home = lambda: _P(fx.get("home") or "")
        try:
            return str(mod.projects_db_path()).replace(chr(92), "/")
        finally:
            if orig is not None:
                mod.get_hermes_home = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
