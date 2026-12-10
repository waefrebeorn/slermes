'''twin for native_flow:_capacity_ok_locked.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/dashboard_auth/native_flow.py'
    PY_FN = '_capacity_ok_locked'
    C_FN = 'nf55_capacity_ok_locked_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        from types import SimpleNamespace as _NS
        mod = self._mod
        _op, _oi = mod._pending, mod._issued
        mod._pending = {f'p{i}': _NS(expires_at=0) for i in range(fx.get('pending_count') or 0)}
        mod._issued = {f'i{i}': _NS(expires_at=0) for i in range(fx.get('issued_count') or 0)}
        try:
            return mod._capacity_ok_locked()
        finally:
            mod._pending, mod._issued = _op, _oi

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
