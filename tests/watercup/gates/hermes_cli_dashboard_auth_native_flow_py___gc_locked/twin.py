'''twin for native_flow:_gc_locked.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/dashboard_auth/native_flow.py'
    PY_FN = '_gc_locked'
    C_FN = 'nf55_gc_locked_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        from types import SimpleNamespace as _NS
        mod = self._mod
        _op, _oi = mod._pending, mod._issued
        mod._pending = {k: _NS(expires_at=v) for k, v in (fx.get('pending') or {}).items()}
        mod._issued = {k: _NS(expires_at=v) for k, v in (fx.get('issued') or {}).items()}
        try:
            mod._gc_locked(fx.get('now') or 0)
            return f"p={','.join(sorted(mod._pending))}|i={','.join(sorted(mod._issued))}"
        finally:
            mod._pending, mod._issued = _op, _oi

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
