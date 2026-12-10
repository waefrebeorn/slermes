'''twin for batch167:normalize_skill_lookup_name.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/skill_utils.py'
    PY_FN = 'normalize_skill_lookup_name'
    C_FN = 'cc167_normalize_lookup_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _real_path = mod.Path
        _trusted = _copy.deepcopy(fx.get('trusted_map') or {})
        class _FakePath:
            def __init__(self, p=''):
                self._p = str(p)
            def __str__(self):
                return self._p
            def expanduser(self):
                return self
            def is_absolute(self):
                return bool(fx.get('is_absolute'))
            def is_relative_to(self, root):
                return str(root) in _trusted
            def relative_to(self, root):
                if str(root) in _trusted:
                    return _FakePath(_trusted[str(root)])
                raise ValueError('not relative')
            def resolve(self):
                if fx.get('resolve_raises'):
                    raise OSError('boom')
                _rr = fx.get('resolved_rel')
                class _Res(_FakePath):
                    def relative_to(self, root):
                        if _rr is None:
                            raise ValueError('outside')
                        return _FakePath(_rr)
                return _Res(self._p)
        mod.Path = _FakePath
        _o1 = mod.get_skills_dir
        _o2 = mod.get_project_skills_dirs
        _o3 = mod.get_external_skills_dirs
        mod.get_skills_dir = lambda: _FakePath('/home/u/.hermes/skills')
        mod.get_project_skills_dirs = lambda: []
        mod.get_external_skills_dirs = lambda: []
        import tools.skills_tool as _st
        _o4 = _st._skills_dir
        _st._skills_dir = lambda: _FakePath('/home/u/.hermes/skills')
        try:
            return mod.normalize_skill_lookup_name(fx.get('identifier'))
        finally:
            mod.Path = _real_path
            mod.get_skills_dir = _o1
            mod.get_project_skills_dirs = _o2
            mod.get_external_skills_dirs = _o3
            _st._skills_dir = _o4

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
