'''twin for batch172:get_untrusted_project_skills_root.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/skill_utils.py'
    PY_FN = 'get_untrusted_project_skills_root'
    C_FN = 'cc172_untrusted_root_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = mod._current_project_root
        _o2 = mod._candidate_project_skills_dirs
        _o3 = mod.iter_skill_index_files
        mod._current_project_root = lambda trusted=False: fx.get('root')
        mod._candidate_project_skills_dirs = lambda root: list(fx.get('candidate_dirs') or [])
        def _iter(d, name):
            if str(d) in (fx.get('iter_raises') or []):
                raise OSError('boom')
            return iter([None] * int((fx.get('counts') or {}).get(str(d), 0)))
        mod.iter_skill_index_files = _iter
        try:
            _r = mod.get_untrusted_project_skills_root()
            return 'None' if _r is None else f"{_r[0]}|{_r[1]}"
        finally:
            mod._current_project_root = _o1
            mod._candidate_project_skills_dirs = _o2
            mod.iter_skill_index_files = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
