'''twin for hermes_cli/kanban_decompose.py:_profile_author.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_decompose.py"
    PY_FN = "_profile_author"
    C_FN = "kd31_profile_author_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.profiles as _prof
        mod = _sys.modules.get("hermes_cli.kanban_decompose")
        _orig = getattr(_prof, "current_profile_name", None)
        if _orig is not None:
            _prof.current_profile_name = lambda default=None: fx.get("current")
        _orig_sa = getattr(mod, "_specify_author", None)
        if _orig_sa is not None:
            mod._specify_author = lambda dflt: fx.get("current") or dflt
        try:
            return mod._profile_author()
        finally:
            if _orig_sa is not None:
                mod._specify_author = _orig_sa
            if _orig is not None:
                _prof.current_profile_name = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
