'''twin for batch173:get_project_skills_dirs.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/skill_utils.py'
    PY_FN = 'get_project_skills_dirs'
    C_FN = 'cc173_project_dirs_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _o1 = mod._current_project_root
        _o2 = mod._candidate_project_skills_dirs
        _cap = {}
        def _cur(trusted=False):
            _cap['trusted'] = trusted
            return fx.get('root')
        mod._current_project_root = _cur
        mod._candidate_project_skills_dirs = lambda root: list(fx.get('candidates') or [])
        try:
            _r = mod.get_project_skills_dirs()
            return f"{_cap.get('trusted')}|{_j.dumps([str(d) for d in _r], sort_keys=True)}"
        finally:
            mod._current_project_root = _o1
            mod._candidate_project_skills_dirs = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
