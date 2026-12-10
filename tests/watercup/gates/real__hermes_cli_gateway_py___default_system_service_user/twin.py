'''twin for batch363:_default_system_service_user.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway.py'
    PY_FN = '_default_system_service_user'
    C_FN = 'cc363_default_user_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import os as _os
        _saved = {}
        for _k in ('SUDO_USER', 'USER', 'LOGNAME'):
            _saved[_k] = _os.environ.get(_k)
        _map = {'SUDO_USER': fx.get('sudo_user'), 'USER': fx.get('user'), 'LOGNAME': fx.get('logname')}
        for _k, _v in _map.items():
            if _v is None:
                _os.environ.pop(_k, None)
            else:
                _os.environ[_k] = _v
        try:
            _r = mod._default_system_service_user()
            return _r if _r is not None else 'None'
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
