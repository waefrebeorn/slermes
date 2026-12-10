'''twin for hermes_cli/auth.py:_is_same_auth_store.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth.py'
    PY_FN = '_is_same_auth_store'
    C_FN = 'auth51_is_same_auth_store_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        orig = mod._same_path
        mod._same_path = lambda a, b: bool(fx.get('same_path'))
        class _P:
            def samefile(self, other):
                v = fx.get('samefile')
                if v is None:
                    raise OSError('no file')
                return bool(v)
        try:
            return mod._is_same_auth_store(_P(), _P())
        finally:
            mod._same_path = orig

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
