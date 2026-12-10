'''twin for batch309:_get_lock_dir.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/status.py'
    PY_FN = '_get_lock_dir'
    C_FN = 'cc309_lock_dir_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import os as _os, pathlib as _pl
        _saved_env = {}
        for _k in ('HERMES_GATEWAY_LOCK_DIR', 'XDG_STATE_HOME'):
            _saved_env[_k] = _os.environ.get(_k)
        if fx.get('override') is None:
            _os.environ.pop('HERMES_GATEWAY_LOCK_DIR', None)
        else:
            _os.environ['HERMES_GATEWAY_LOCK_DIR'] = fx.get('override')
        if fx.get('xdg_state') is None:
            _os.environ.pop('XDG_STATE_HOME', None)
        else:
            _os.environ['XDG_STATE_HOME'] = fx.get('xdg_state')
        _o1 = getattr(_pl.Path, 'home', None)
        _pl.Path.home = classmethod(lambda cls: _pl.Path(fx.get('home_dir') or ''))
        try:
            return str(mod._get_lock_dir())
        finally:
            if _o1 is not None:
                _pl.Path.home = _o1
            for _k, _v in _saved_env.items():
                if _v is None:
                    _os.environ.pop(_k, None)
                else:
                    _os.environ[_k] = _v

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
