'''twin for batch170:_resolve_for_skill_ownership.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/skill_utils.py'
    PY_FN = '_resolve_for_skill_ownership'
    C_FN = 'cc170_resolve_ownership_json'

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
        _o1 = mod.Path
        mod.Path = _FakePath
        try:
            _r = mod._resolve_for_skill_ownership(fx.get('path'))
            return str(_r)
        finally:
            mod.Path = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
