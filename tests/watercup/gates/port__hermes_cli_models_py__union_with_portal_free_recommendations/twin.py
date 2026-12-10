'''twin for hermes_cli/models.py:union_with_portal_free_recommendations.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "union_with_portal_free_recommendations"
    C_FN = "ms34_union_portal_free_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.models")
        _orig = getattr(mod, "_union_with_portal_recommendations", None)
        if _orig is not None:
            mod._union_with_portal_recommendations = lambda *a, **k: (fx.get("ids") or [], fx.get("pricing") or {})
        try:
            _ids, _pr = mod.union_with_portal_free_recommendations([], {})
            return ",".join(_ids) + "|" + _json.dumps(_pr)
        finally:
            if _orig is not None:
                mod._union_with_portal_recommendations = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
