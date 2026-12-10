'''twin for hermes_cli/projects_db.py:branch_name_for.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/projects_db.py"
    PY_FN = "branch_name_for"
    C_FN = "pdb36_branch_name_for_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import types as _types
        mod = _sys.modules.get("hermes_cli.projects_db")
        _orig = getattr(mod, "_slugify", None)
        if _orig is not None:
            mod._slugify = lambda n: fx.get("slugify") or ""
        try:
            _proj = _types.SimpleNamespace(slug=fx.get("slug") or "", name=fx.get("name") or "")
            return mod.branch_name_for(_proj, fx.get("task_id") or "", title=fx.get("title") or "")
        finally:
            if _orig is not None:
                mod._slugify = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
