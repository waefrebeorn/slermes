'''twin for batch400:_stable_service_working_dir.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway.py'
    PY_FN = '_stable_service_working_dir'
    C_FN = 'cc400_stable_workdir_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from pathlib import Path as _RealPath
        class _FakePath:
            def __init__(self, p=''):
                self._p = str(p)
            def is_dir(self):
                return bool(fx.get('is_dir'))
            def resolve(self):
                return _RealPath(fx.get('resolved') or '')
            def __str__(self):
                return self._p
        _o1 = getattr(mod, 'get_hermes_home', None)
        _o2 = getattr(mod, 'Path', None)
        _o3 = getattr(mod, 'PROJECT_ROOT', None)
        if _o1 is not None:
            def _home():
                if fx.get('raises'):
                    raise RuntimeError('x')
                return fx.get('home') or ''
            mod.get_hermes_home = _home
        if _o2 is not None:
            mod.Path = _FakePath
        if _o3 is not None:
            mod.PROJECT_ROOT = _RealPath(fx.get('project_root') or '')
        try:
            return mod._stable_service_working_dir()
        finally:
            if _o1 is not None:
                mod.get_hermes_home = _o1
            if _o2 is not None:
                mod.Path = _o2
            if _o3 is not None:
                mod.PROJECT_ROOT = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
