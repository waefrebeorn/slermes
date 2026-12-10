'''twin for batch172:display_skill_create_dir.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/skill_utils.py'
    PY_FN = 'display_skill_create_dir'
    C_FN = 'cc172_display_create_dir_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_constants as _hc
        _o1 = mod.get_skill_create_dir
        _o2 = _hc.display_hermes_home
        _o3 = mod.Path
        class _FakePath:
            def __init__(self, p=''):
                self._p = str(p)
            def __str__(self):
                return self._p
            def as_posix(self):
                return self._p.replace(chr(92), '/')
            @staticmethod
            def home():
                return _FakePath(fx.get('home_str') or '')
            def is_relative_to(self, root):
                _r = str(root)
                return self._p == _r or self._p.startswith(_r + '/')
            def relative_to(self, root):
                _r = str(root)
                _rel = fx.get('rel')
                if _rel is None:
                    raise ValueError('outside')
                return _FakePath(_rel)
        mod.get_skill_create_dir = lambda: _FakePath(fx.get('create_dir')) if fx.get('create_dir') is not None else None
        _hc.display_hermes_home = lambda: fx.get('home_display') or ''
        mod.Path = _FakePath
        try:
            return mod.display_skill_create_dir()
        finally:
            mod.get_skill_create_dir = _o1
            _hc.display_hermes_home = _o2
            mod.Path = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
