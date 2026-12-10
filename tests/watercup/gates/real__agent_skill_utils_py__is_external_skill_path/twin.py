'''twin for batch170:is_external_skill_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/skill_utils.py'
    PY_FN = 'is_external_skill_path'
    C_FN = 'cc170_external_path_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = mod._resolve_for_skill_ownership
        _o2 = mod.get_external_skills_dirs
        _o3 = mod.get_project_skills_dirs
        class _FakePath:
            def __init__(self, p=''):
                self._p = str(p)
            def __str__(self):
                return self._p
            def __eq__(self, other):
                return str(self) == str(other)
            def __hash__(self):
                return hash(self._p)
            def expanduser(self):
                return self
            def absolute(self):
                return _FakePath((fx.get('abs_result') if fx.get('resolve_raises') else self._p))
            def resolve(self):
                if fx.get('resolve_raises'):
                    raise OSError('boom')
                return _FakePath(fx.get('resolved') if fx.get('resolved') is not None else self._p)
            def is_relative_to(self, root):
                _r = str(root)
                return self._p == _r or self._p.startswith(_r + '/') or self._p.startswith(_r + chr(92))
        def _resolve(p):
            return _FakePath((fx.get('resolve_map') or {}).get(str(p), str(p)))
        mod._resolve_for_skill_ownership = _resolve
        mod.get_external_skills_dirs = lambda: [_FakePath(r) for r in (fx.get('external_roots') or [])]
        def _proj():
            if fx.get('project_raises'):
                raise RuntimeError('boom')
            return [_FakePath(r) for r in (fx.get('project_roots') or [])]
        mod.get_project_skills_dirs = _proj
        try:
            return str(mod.is_external_skill_path(fx.get('path')))
        finally:
            mod._resolve_for_skill_ownership = _o1
            mod.get_external_skills_dirs = _o2
            mod.get_project_skills_dirs = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
