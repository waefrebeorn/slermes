'''twin for batch172:get_all_skills_dirs.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/skill_utils.py'
    PY_FN = 'get_all_skills_dirs'
    C_FN = 'cc172_all_skills_dirs_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _o1 = mod.get_skill_search_roots
        mod.get_skill_search_roots = lambda include_project=True: [(t, d) for t, d in (fx.get('roots') or [])]
        try:
            _r = mod.get_all_skills_dirs()
            return _j.dumps([str(d) for d in _r], sort_keys=True)
        finally:
            mod.get_skill_search_roots = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
