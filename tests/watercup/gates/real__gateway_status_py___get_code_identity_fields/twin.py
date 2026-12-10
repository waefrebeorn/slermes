'''twin for batch313:_get_code_identity_fields.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/status.py'
    PY_FN = '_get_code_identity_fields'
    C_FN = 'cc313_code_identity_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, json as _j, copy as _copy
        _fake = _types.ModuleType('hermes_cli.version_info')
        def _identity():
            if fx.get('raises'):
                raise RuntimeError('boom')
            return _copy.deepcopy(fx.get('identity') or {})
        _fake.get_code_identity = _identity
        _saved = _sys.modules.get('hermes_cli.version_info')
        _sys.modules['hermes_cli.version_info'] = _fake
        try:
            return _j.dumps(mod._get_code_identity_fields(), sort_keys=True)
        finally:
            if _saved is None:
                _sys.modules.pop('hermes_cli.version_info', None)
            else:
                _sys.modules['hermes_cli.version_info'] = _saved

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
