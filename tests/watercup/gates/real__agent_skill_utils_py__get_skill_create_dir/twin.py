'''twin for batch171:get_skill_create_dir.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/skill_utils.py'
    PY_FN = 'get_skill_create_dir'
    C_FN = 'cc171_create_dir_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        class _FakePath:
            def __init__(self, p=''):
                self._p = str(p)
            def __str__(self):
                return self._p
            def __eq__(self, other):
                return str(self) == str(other)
            def __hash__(self):
                return hash(self._p)
            def __truediv__(self, other):
                return _FakePath(self._p.rstrip('/' + chr(92)) + '/' + str(other))
            @property
            def parent(self):
                _idx = max(self._p.rfind('/'), self._p.rfind(chr(92)))
                return _FakePath(self._p[:_idx] if _idx > 0 else self._p)
            def resolve(self):
                if fx.get('resolve_raises'):
                    raise OSError('boom')
                if fx.get('resolved') is not None and self._p == str(fx.get('path')):
                    return _FakePath(fx.get('resolved'))
                if fx.get('resolved_dir') is not None and self._p == fx.get('parent_str'):
                    return _FakePath(fx.get('resolved_dir'))
                return _FakePath(self._p)
            def exists(self):
                return self._p in (fx.get('git_paths') or [])
            def is_absolute(self):
                return self._p.startswith('/') or (len(self._p) > 1 and self._p[1] == ':')
            def expanduser(self):
                return self
            def absolute(self):
                return self
        _o1 = mod._skills_cfg_get
        _o2 = mod._expand_path
        _o3 = mod._home_relative
        _o4 = mod.get_skills_dir
        _o5 = mod.Path
        mod._skills_cfg_get = lambda key: fx.get('raw')
        mod._expand_path = lambda entry: _FakePath(fx.get('expanded') or entry)
        mod._home_relative = lambda p: _FakePath(fx.get('resolved') if fx.get('resolve_raises') else (fx.get('home_rel') or str(p)))
        mod.get_skills_dir = lambda: _FakePath(fx.get('skills_dir_resolved') or '')
        mod.Path = _FakePath
        try:
            _r = mod.get_skill_create_dir()
            return str(_r) if _r is not None else 'None'
        finally:
            mod._skills_cfg_get = _o1
            mod._expand_path = _o2
            mod._home_relative = _o3
            mod.get_skills_dir = _o4
            mod.Path = _o5

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
