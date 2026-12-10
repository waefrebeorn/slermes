'''twin for batch377:_auth_file_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth.py'
    PY_FN = '_auth_file_path'
    C_FN = 'cc377_auth_file_path_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from pathlib import Path as _Path
        import os as _os
        _saved_pytest = _os.environ.get('PYTEST_CURRENT_TEST')
        if fx.get('pytest'):
            _os.environ['PYTEST_CURRENT_TEST'] = '1'
        else:
            _os.environ.pop('PYTEST_CURRENT_TEST', None)
        _o1 = getattr(mod, 'get_hermes_home', None)
        _o2 = getattr(mod, '_same_path', None)
        if _o1 is not None:
            mod.get_hermes_home = lambda: _Path(fx.get('home') or '')
        if _o2 is not None:
            mod._same_path = lambda a, b: bool(fx.get('same'))
        try:
            return str(mod._auth_file_path())
        except RuntimeError as _e:
            return f"RAISED:{_e}"
        finally:
            if _saved_pytest is None:
                _os.environ.pop('PYTEST_CURRENT_TEST', None)
            else:
                _os.environ['PYTEST_CURRENT_TEST'] = _saved_pytest
            if _o1 is not None:
                mod.get_hermes_home = _o1
            if _o2 is not None:
                mod._same_path = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
