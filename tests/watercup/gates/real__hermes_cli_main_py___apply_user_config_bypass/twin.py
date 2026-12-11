'''twin for batch438:_apply_user_config_bypass.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/main.py'
    PY_FN = '_apply_user_config_bypass'
    C_FN = 'cc438_apply_bypass_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import os as _os, types as _types
        _o_environ = dict(_os.environ)
        _os.environ.pop('HERMES_IGNORE_USER_CONFIG', None)
        _args = _types.SimpleNamespace(ignore_user_config=bool(fx.get('ignore')))
        try:
            mod._apply_user_config_bypass(_args)
            return _os.environ.get('HERMES_IGNORE_USER_CONFIG', '')
        finally:
            _os.environ.clear(); _os.environ.update(_o_environ)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
