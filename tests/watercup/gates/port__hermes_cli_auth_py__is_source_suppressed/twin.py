'''twin for batch54:is_source_suppressed.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth.py'
    PY_FN = 'is_source_suppressed'
    C_FN = 'auth54_is_source_suppressed_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        def _load():
            if fx.get('load_raises'):
                raise RuntimeError('loadfail')
            import copy as _copy
            return _copy.deepcopy(fx.get('store') or {})
        _ol = mod._load_auth_store
        mod._load_auth_store = _load
        try:
            return mod.is_source_suppressed(fx.get('provider_id') or '', fx.get('source') or '')
        finally:
            mod._load_auth_store = _ol

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
