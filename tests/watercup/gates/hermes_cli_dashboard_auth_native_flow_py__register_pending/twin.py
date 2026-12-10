'''twin for native_flow:register_pending.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/dashboard_auth/native_flow.py'
    PY_FN = 'register_pending'
    C_FN = 'nf55_register_pending_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        from types import SimpleNamespace as _NS
        mod = self._mod
        _op, _oi = mod._pending, mod._issued
        mod._pending = {k: mod._Pending(code_challenge=v.get('code_challenge') or '', redirect_uri=v.get('redirect_uri') or '', client_state=v.get('client_state') or '', client_ip=v.get('client_ip') or '', expires_at=v.get('expires_at') or 0) for k, v in (fx.get('pending') or {}).items()}
        _iss = fx.get('issued') or {}
        mod._issued = {}
        for _k, _v in _iss.items():
            if isinstance(_v, dict):
                mod._issued[_k] = mod._IssuedCode(code_challenge=_v.get('code_challenge') or '', session=_NS(marker=_v.get('session_marker') or ''), expires_at=_v.get('expires_at') or 0)
            else:
                mod._issued[_k] = mod._IssuedCode(code_challenge='', session=_NS(marker=''), expires_at=_v or 0)
        try:
            _otok = mod.secrets.token_urlsafe
            mod.secrets.token_urlsafe = lambda n: fx.get('broker_state') or 'BS'
            try:
                bs = mod.register_pending(code_challenge=fx.get('code_challenge') or '', redirect_uri=fx.get('redirect_uri') or '', client_state=fx.get('client_state') or '', client_ip=fx.get('client_ip') or '', now=fx.get('now'))
            finally:
                mod.secrets.token_urlsafe = _otok
            return f"ok|{bs}|{mod._pending[bs].expires_at}|{','.join(sorted(mod._pending))}"
        finally:
            mod._pending, mod._issued = _op, _oi

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
