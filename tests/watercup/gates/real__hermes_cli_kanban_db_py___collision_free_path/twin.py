'''twin for batch397:_collision_free_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/kanban_db.py'
    PY_FN = '_collision_free_path'
    C_FN = 'cc397_collision_free_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from pathlib import Path as _RealPath
        class _FakePath:
            def __init__(self, p=''):
                self._p = str(p)
            def __truediv__(self, other):
                return _FakePath(self._p + '/' + str(other))
            def exists(self):
                _name = self._p.replace('\\', '/').split('/')[-1]
                return _name in (fx.get('existing') or [])
            def __str__(self):
                return self._p
            def __fspath__(self):
                return self._p
        _o1 = getattr(mod, 'Path', None)
        if _o1 is not None:
            mod.Path = _FakePath
        try:
            return str(mod._collision_free_path(_FakePath(fx.get('dest_dir') or ''), fx.get('safe_name') or '')).replace('/', chr(92))
        finally:
            if _o1 is not None:
                mod.Path = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
