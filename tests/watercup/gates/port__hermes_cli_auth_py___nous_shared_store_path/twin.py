'''twin for batch377:_nous_shared_store_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth_nous.py'
    PY_FN = '_nous_shared_store_path'
    C_FN = 'cc377_nous_shared_path_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from pathlib import Path as _Path
        import hermes_constants as _hc
        import hermes_cli.auth_nous as _nousmod
        import os as _os
        _saved_pytest = _os.environ.get('PYTEST_CURRENT_TEST')
        if fx.get('pytest'):
            _os.environ['PYTEST_CURRENT_TEST'] = '1'
        else:
            _os.environ.pop('PYTEST_CURRENT_TEST', None)
        _o1 = getattr(_nousmod, '_nous_shared_auth_dir', None)
        _o2 = getattr(_nousmod, 'NOUS_SHARED_STORE_FILENAME', None)
        _o3 = getattr(_hc, 'get_default_hermes_root', None)
        _orig_resolve = _Path.resolve
        if _o1 is not None:
            _nousmod._nous_shared_auth_dir = lambda: _Path(fx.get('shared_dir') or '')
        if _o2 is not None:
            _nousmod.NOUS_SHARED_STORE_FILENAME = fx.get('filename') or ''
        if _o3 is not None:
            _hc.get_default_hermes_root = lambda: _Path(fx.get('root') or '')
        def _resolve(self, strict=False):
            if fx.get('resolve_raises'):
                raise RuntimeError('x')
            return _Path(fx.get('resolved') or str(self))
        _Path.resolve = _resolve
        try:
            return str(_nousmod._nous_shared_store_path())
        except RuntimeError as _e:
            return f"RAISED:{_e}"
        finally:
            _Path.resolve = _orig_resolve
            if _saved_pytest is None:
                _os.environ.pop('PYTEST_CURRENT_TEST', None)
            else:
                _os.environ['PYTEST_CURRENT_TEST'] = _saved_pytest
            if _o1 is not None:
                _nousmod._nous_shared_auth_dir = _o1
            if _o2 is not None:
                _nousmod.NOUS_SHARED_STORE_FILENAME = _o2
            if _o3 is not None:
                _hc.get_default_hermes_root = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
