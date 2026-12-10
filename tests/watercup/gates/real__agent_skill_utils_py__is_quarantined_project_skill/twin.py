'''twin for batch171:is_quarantined_project_skill.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/skill_utils.py'
    PY_FN = 'is_quarantined_project_skill'
    C_FN = 'cc171_quarantined_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        import types as _types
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
        _o1 = mod.Path
        _o2 = mod._PROJECT_QUARANTINE_CACHE
        mod.Path = _FakePath
        mod._PROJECT_QUARANTINE_CACHE = _copy.deepcopy(fx.get('cache') or {})
        import tools.skills_guard as _sg
        import hermes_constants as _hc
        _o3 = _sg.scan_skill_cached
        _o4 = _hc.get_hermes_home
        def _scan(skill_dir, source=None, cache_dir=None):
            if fx.get('scan_raises'):
                raise RuntimeError('boom')
            return (_types.SimpleNamespace(verdict=fx.get('verdict'), summary=fx.get('summary') or ''), None)
        _sg.scan_skill_cached = _scan
        _hc.get_hermes_home = lambda: _FakePath('/home/u/.hermes')
        try:
            _r = mod.is_quarantined_project_skill(fx.get('skill_md'))
            return f"{_r}|{_j.dumps(mod._PROJECT_QUARANTINE_CACHE, sort_keys=True)}"
        finally:
            mod.Path = _o1
            mod._PROJECT_QUARANTINE_CACHE = _o2
            _sg.scan_skill_cached = _o3
            _hc.get_hermes_home = _o4

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
