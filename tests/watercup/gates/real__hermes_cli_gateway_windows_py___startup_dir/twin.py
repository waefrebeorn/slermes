'''twin for batch375:_startup_dir.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway_windows.py'
    PY_FN = '_startup_dir'
    C_FN = 'cc375_startup_dir_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import os as _os
        _saved = {}
        _vals = {'APPDATA': fx.get('appdata'), 'USERPROFILE': fx.get('userprofile'), 'HOME': fx.get('home')}
        for _k in ('APPDATA', 'USERPROFILE', 'HOME'):
            _saved[_k] = _os.environ.get(_k)
            if _vals[_k] is None:
                _os.environ.pop(_k, None)
            else:
                _os.environ[_k] = _vals[_k]
        try:
            return str(mod._startup_dir())
        except RuntimeError as _e:
            return f"RAISED:{_e}"
        finally:
            for _k, _v in _saved.items():
                if _v is None:
                    _os.environ.pop(_k, None)
                else:
                    _os.environ[_k] = _v

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
