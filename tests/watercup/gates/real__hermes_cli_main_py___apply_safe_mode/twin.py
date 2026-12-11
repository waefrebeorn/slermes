'''twin for batch438:_apply_safe_mode.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/main.py'
    PY_FN = '_apply_safe_mode'
    C_FN = 'cc438_apply_safe_mode_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import os as _os, types as _types
        _o_environ = dict(_os.environ)
        for _k in ('HERMES_SAFE_MODE', 'HERMES_IGNORE_USER_CONFIG', 'HERMES_IGNORE_RULES'):
            _os.environ.pop(_k, None)
        _args = _types.SimpleNamespace(safe_mode=bool(fx.get('safe')))
        try:
            mod._apply_safe_mode(_args)
            return ','.join(_os.environ.get(_k, '') for _k in ('HERMES_SAFE_MODE', 'HERMES_IGNORE_RULES')) if not fx.get('safe') else ','.join(_os.environ.get(_k, '') for _k in ('HERMES_SAFE_MODE', 'HERMES_IGNORE_USER_CONFIG', 'HERMES_IGNORE_RULES'))
        finally:
            _os.environ.clear(); _os.environ.update(_o_environ)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
