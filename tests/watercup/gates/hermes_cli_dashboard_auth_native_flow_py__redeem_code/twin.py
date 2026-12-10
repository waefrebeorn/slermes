'''twin for native_flow:redeem_code.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/dashboard_auth/native_flow.py'
    PY_FN = 'redeem_code'
    C_FN = 'nf55_redeem_code_json'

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
            s = mod.redeem_code(code=fx.get('code') or '', code_verifier=fx.get('verifier') or '', now=fx.get('now'))
            return s.marker
        finally:
            mod._pending, mod._issued = _op, _oi

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
