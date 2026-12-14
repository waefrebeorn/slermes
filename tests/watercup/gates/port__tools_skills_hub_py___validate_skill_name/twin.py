'''twin for tools/skills_hub.py:_validate_skill_name.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/skills_hub_models.py'
    PY_FN = '_validate_skill_name'
    C_FN = 'sh45_validate_skill_name_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = _sys.modules.get('tools.skills_hub')
        def _nb(name, field_name=None, allow_nested=True):
            if fx.get("exc"):
                raise ValueError(fx.get("exc"))
            return fx.get("normalized")
        _g = mod._validate_skill_name.__globals__
        _o = _g.get("_normalize_bundle_path")
        if _o is not None:
            _g["_normalize_bundle_path"] = _nb
        try:
            r = mod._validate_skill_name(fx.get("name") or "")
        except Exception as e:
            return "exc:" + type(e).__name__ + ":" + str(e)
        finally:
            if _o is not None:
                _g["_normalize_bundle_path"] = _o
        return r if r is not None else "null"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
