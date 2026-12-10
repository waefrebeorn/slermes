'''twin for batch330:_collect_protected_skill_names.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_collect_protected_skill_names'
    C_FN = 'cc330_protected_skills_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _o1 = getattr(mod, '_skill_view_call_sites', None)
        _o2 = getattr(mod, '_SKILL_PRUNE_RECENT_WINDOW', None)
        if _o1 is not None:
            mod._skill_view_call_sites = lambda msgs: [tuple(s) for s in _copy.deepcopy(fx.get('sites') or [])]
        if _o2 is not None:
            mod._SKILL_PRUNE_RECENT_WINDOW = int(fx.get('window') or 0)
        try:
            _r = mod._collect_protected_skill_names(_copy.deepcopy(fx.get('messages') or []), int(fx.get('prune_boundary') or 0))
            return _j.dumps(sorted(_r), sort_keys=True)
        finally:
            if _o1 is not None:
                mod._skill_view_call_sites = _o1
            if _o2 is not None:
                mod._SKILL_PRUNE_RECENT_WINDOW = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
