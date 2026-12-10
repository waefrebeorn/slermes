'''twin for batch174:iter_project_skill_files.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/skill_utils.py'
    PY_FN = 'iter_project_skill_files'
    C_FN = 'cc174_iter_project_files_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _o1 = mod.iter_skill_index_files
        _o2 = mod.is_quarantined_project_skill
        mod.iter_skill_index_files = lambda d, name: iter(list(fx.get('files') or []))
        mod.is_quarantined_project_skill = lambda p: bool((fx.get('quarantined') or {}).get(str(p), False))
        try:
            _r = list(mod.iter_project_skill_files('/p'))
            return _j.dumps([str(p) for p in _r], sort_keys=True)
        finally:
            mod.iter_skill_index_files = _o1
            mod.is_quarantined_project_skill = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
