'''twin for batch365:_hermes_home_for_target_user.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway.py'
    PY_FN = '_hermes_home_for_target_user'
    C_FN = 'cc365_home_for_user_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import os as _os
        from pathlib import Path as _Path
        _saved_env = _os.environ.get('HERMES_HOME')
        if fx.get('env_home') is None:
            _os.environ.pop('HERMES_HOME', None)
        else:
            _os.environ['HERMES_HOME'] = fx.get('env_home')
        _orig_home = _Path.home
        _Path.home = classmethod(lambda cls: _Path(fx.get('current_home') or ''))
        _o1 = getattr(mod, 'get_hermes_home', None)
        if _o1 is not None:
            mod.get_hermes_home = lambda: _Path(fx.get('fallback_home') or '')
        try:
            _r = mod._hermes_home_for_target_user(fx.get('target_home') or '')
            return str(_r).replace('/', chr(92))
        finally:
            _Path.home = _orig_home
            if _saved_env is None:
                _os.environ.pop('HERMES_HOME', None)
            else:
                _os.environ['HERMES_HOME'] = _saved_env
            if _o1 is not None:
                mod.get_hermes_home = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
