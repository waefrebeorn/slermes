'''twin for tools/skill_ledger.py:derive_actor.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/skill_ledger.py'
    PY_FN = 'derive_actor'
    C_FN = 'sl45_derive_actor_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = _sys.modules.get('tools.skill_ledger')
        import types as _types
        mod._actor_override = _types.SimpleNamespace(get=lambda: fx.get("override"))
        mod._VALID_ACTORS = set(fx.get("valid") or [])
        import tools.skill_provenance as _sp
        _o = getattr(_sp, "is_background_review", None)
        if _o is not None:
            _sp.is_background_review = lambda: bool(fx.get("bg_review"))
        try:
            return mod.derive_actor()
        finally:
            if _o is not None:
                _sp.is_background_review = _o

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
